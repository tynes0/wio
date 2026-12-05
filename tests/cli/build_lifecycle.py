"""Bounded cancellation/tree ownership and wide deep-tree removal regression."""
import argparse
import errno
import hashlib
import os
from pathlib import Path
import signal
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
import unittest

parser = argparse.ArgumentParser()
parser.add_argument('--driver', type=Path, required=True)
parser.add_argument('--wio', type=Path)
parser.add_argument('--root', type=Path)
options, rest = parser.parse_known_args()


class Lifecycle(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='wio-lifecycle-')
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)

    def run_driver(self, *arguments):
        return subprocess.run([str(options.driver), *map(str, arguments)], capture_output=True,
                              encoding='utf-8', errors='replace', timeout=15)

    def test_deep_tree_and_outside_preservation(self):
        owned = self.root / 'owned'
        current = owned
        for index in range(22):
            current /= f'toolchain-{index:02}-nested'
        current /= 'Türkçe-🦀'
        native = Path('\\\\?\\' + str(current)) if os.name == 'nt' else current
        native.mkdir(parents=True)
        for index in range(100):
            (native / f'object-{index}.o').write_bytes(b'regenerated')
        outside = self.root / 'keep.txt'
        outside.write_text('manual source')
        result = self.run_driver('remove', owned)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(owned.exists())
        self.assertEqual(outside.read_text(), 'manual source')
        self.assertEqual(self.run_driver('remove', owned).returncode, 0)

    def test_link_not_followed(self):
        owned = self.root / 'owned'
        owned.mkdir()
        outside = self.root / 'outside'
        outside.mkdir()
        (outside / 'manual.txt').write_text('keep')
        if os.name == 'nt':
            result = subprocess.run(['cmd', '/c', 'mklink', '/J', str(owned / 'link'), str(outside)],
                                    capture_output=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        else:
            (owned / 'link').symlink_to(outside, target_is_directory=True)
        self.assertEqual(self.run_driver('remove', owned).returncode, 0)
        self.assertEqual((outside / 'manual.txt').read_text(), 'keep')

    def test_recursive_copy_keeps_nested_relative_paths(self):
        source = self.root / 'source'
        nested = source / 'nested/deeper'
        nested.mkdir(parents=True)
        (nested / 'value.txt').write_text('preserve contents')
        destination = self.root / 'copy'
        result = self.run_driver('copy', source, destination)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual((destination / 'nested/deeper/value.txt').read_text(), 'preserve contents')

    def test_capture_and_exit(self):
        result = self.run_driver('capture', sys.executable, '-c',
                                 'import sys; print("ready 🦀"); print("error",file=sys.stderr); sys.exit(7)')
        self.assertEqual(result.returncode, 7, result.stderr)
        self.assertIn('ready 🦀', result.stdout)
        self.assertIn('error', result.stdout)

    def test_alias_preserves_original_directory(self):
        directory = self.root / 'Türkçe-🦀'
        directory.mkdir()
        result = self.run_driver('alias', directory)
        self.assertEqual(result.returncode, 0, result.stderr)
        alias = Path(result.stdout)
        self.assertEqual(alias.resolve(), directory.resolve())
        (alias / 'keep.txt').write_text('same directory')
        self.assertEqual((directory / 'keep.txt').read_text(), 'same directory')
        self.assertEqual(self.run_driver('alias', directory).stdout, result.stdout)

    def test_package_abort_incomplete_and_commit(self):
        package = self.root / 'wio-fixture'
        package.mkdir()
        marker = package / 'WIO_PACKAGE_INFO.json'
        marker.write_text('last good')
        for operation, code in [('abort', 0), ('incomplete', 1), ('commit', 0)]:
            result = self.run_driver('package', self.root, operation)
            self.assertEqual(result.returncode, code, result.stderr)
            self.assertEqual(marker.read_text(), 'new package' if operation == 'commit' else 'last good')
            self.assertFalse(list(self.root.glob('.wio-package-*')), 'Transaction workspace leaked')

    def test_package_rejects_unowned_directory(self):
        package = self.root / 'wio-fixture'
        package.mkdir()
        manual = package / 'manual.txt'
        manual.write_text('preserve')
        self.assertEqual(self.run_driver('package', self.root, 'commit').returncode, 1)
        self.assertEqual(manual.read_text(), 'preserve')

    def test_cancel_owns_descendants(self):
        heartbeat = self.root / 'heartbeat'
        child = self.root / 'child.py'
        child.write_text('import sys,time\nfrom pathlib import Path\np=Path(sys.argv[1])\n'
                         'while True:\n p.write_text(str(time.monotonic()))\n time.sleep(.03)\n')
        parent = self.root / 'parent.py'
        parent.write_text('import subprocess,sys,time\n'
                          'subprocess.Popen([sys.executable,sys.argv[1],sys.argv[2]])\n'
                          'while True: time.sleep(.1)\n')
        flags = subprocess.CREATE_NEW_PROCESS_GROUP if os.name == 'nt' else 0
        process = subprocess.Popen([str(options.driver), 'capture', sys.executable,
                                    str(parent), str(child), str(heartbeat)],
                                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, creationflags=flags)
        try:
            deadline = time.monotonic() + 10
            while not heartbeat.exists() and time.monotonic() < deadline:
                time.sleep(.02)
            self.assertTrue(heartbeat.exists(), 'Descendant did not start')
            started = time.monotonic()
            process.send_signal(signal.CTRL_BREAK_EVENT if os.name == 'nt' else signal.SIGINT)
            output, errors = process.communicate(timeout=8)
            self.assertEqual(process.returncode, 130, (output, errors))
            self.assertLess(time.monotonic() - started, 6)
            last = heartbeat.read_bytes()
            time.sleep(.2)
            self.assertEqual(heartbeat.read_bytes(), last, 'Owned descendant survived cancellation')
        finally:
            if process.poll() is None:
                process.kill()
                process.communicate()

    def test_successful_handoff_is_not_cancelled(self):
        heartbeat = self.root / 'handoff'
        pid_file = self.root / 'handoff.pid'
        child = self.root / 'handoff.py'
        child.write_text('import sys,time\nfrom pathlib import Path\np=Path(sys.argv[1])\n'
                         'while True:\n p.write_text(str(time.monotonic()))\n time.sleep(.03)\n')
        parent = self.root / 'launcher.py'
        parent.write_text('import subprocess,sys\nfrom pathlib import Path\n'
            'p=subprocess.Popen([sys.executable,sys.argv[1],sys.argv[2]],stdin=subprocess.DEVNULL,'
            'stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,close_fds=True)\n'
            'Path(sys.argv[3]).write_text(str(p.pid))\n')
        try:
            result = self.run_driver('capture', sys.executable, parent, child, heartbeat, pid_file)
            self.assertEqual(result.returncode, 0, result.stderr)
            deadline = time.monotonic() + 5
            while not heartbeat.exists() and time.monotonic() < deadline:
                time.sleep(.02)
            self.assertTrue(heartbeat.exists(), 'Successful handoff was killed')
            before = heartbeat.read_bytes()
            deadline = time.monotonic() + 5
            current = before
            while time.monotonic() < deadline:
                current = heartbeat.read_bytes()
                if current and current != before:
                    break
                time.sleep(.02)
            self.assertTrue(current and current != before, 'Successful handoff stopped making progress')
        finally:
            if pid_file.exists():
                try:
                    os.kill(int(pid_file.read_text()), signal.SIGTERM)
                except OSError as error:
                    if error.errno not in (errno.ESRCH, errno.EINVAL):
                        raise
                time.sleep(.1)

    def test_compiler_cancel_preserves_image_and_releases_lock(self):
        if not options.wio:
            self.skipTest('Compiler integration requires --wio')
        source = self.root / 'main.wio'
        source.write_text('fn Entry() -> i32 { return 37; }\n')
        image = self.root / ('app.exe' if os.name == 'nt' else 'app')
        environment = os.environ.copy()
        environment['WIO_ROOT'] = str(options.root)
        command = [str(options.wio), str(source), '--no-builtin', '--output', str(image)]
        good = subprocess.run(command, env=environment, capture_output=True, timeout=90)
        self.assertEqual(good.returncode, 0, good.stdout + good.stderr)
        before = hashlib.sha256(image.read_bytes()).hexdigest()
        heartbeat = self.root / 'backend.ready'
        environment['WIO_TEST_BACKEND_HEARTBEAT'] = str(heartbeat)
        original_path = environment['PATH']
        flags = subprocess.CREATE_NEW_PROCESS_GROUP if os.name == 'nt' else 0
        wrapper_arguments = ['--backend-arg=-wrapper', '--backend-arg=' + str(options.driver)]
        if sys.platform == 'darwin':
            # Apple's g++ is Clang and does not implement GCC's -wrapper.
            # Keep real identity probes; replace only the actual compilation.
            real_compiler = shutil.which('g++')
            self.assertIsNotNone(real_compiler)
            shim = self.root / 'g++'
            shim.write_text('#!/bin/sh\ncase "$*" in\n'
                            '  *".wio.cpp"*) exec ' + shlex.quote(str(options.driver)) + ' "$@" ;;\n'
                            'esac\nexec ' + shlex.quote(real_compiler) + ' "$@"\n')
            shim.chmod(0o755)
            environment['PATH'] = str(self.root) + os.pathsep + environment['PATH']
            wrapper_arguments = []
        process = subprocess.Popen(command + wrapper_arguments, env=environment,
                                   cwd=self.root, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                   creationflags=flags)
        try:
            deadline = time.monotonic() + 30
            while not heartbeat.exists() and time.monotonic() < deadline and process.poll() is None:
                time.sleep(.02)
            self.assertTrue(heartbeat.exists(), 'Compiler wrapper did not start')
            process.send_signal(signal.CTRL_BREAK_EVENT if os.name == 'nt' else signal.SIGINT)
            output = process.communicate(timeout=8)
            self.assertEqual(process.returncode, 130, output)
        finally:
            if process.poll() is None:
                process.kill()
                process.communicate()
        self.assertEqual(hashlib.sha256(image.read_bytes()).hexdigest(), before)
        self.assertFalse(list(self.root.glob('.wio-backend-*')))
        environment.pop('WIO_TEST_BACKEND_HEARTBEAT')
        environment['PATH'] = original_path
        rebuilt = subprocess.run(command, env=environment, capture_output=True, timeout=90)
        self.assertEqual(rebuilt.returncode, 0, rebuilt.stdout + rebuilt.stderr)
        self.assertEqual(subprocess.run([str(image)]).returncode, 37)

    def test_embedded_vm_keeps_interrupt_policy(self):
        if not options.wio:
            self.skipTest('Compiler integration requires --wio')
        source = self.root / 'loop.wio'
        source.write_text('fn Entry() -> i32 { while (true) {} return 0; }\n')
        environment = os.environ.copy()
        environment['WIO_ROOT'] = str(options.root)
        output = self.root / 'loop.exe'
        encoded = subprocess.run([str(options.wio), str(source), '--no-builtin', '--emit-bytecode',
                                  '--output', str(output)], env=environment,
                                 capture_output=True, timeout=30)
        self.assertEqual(encoded.returncode, 0, encoded.stdout + encoded.stderr)
        flags = subprocess.CREATE_NEW_PROCESS_GROUP if os.name == 'nt' else 0
        process = subprocess.Popen([str(options.wio), '--vm-run-bytecode', str(output.with_suffix('.wiob')),
                                    '--instruction-limit', '0'], env=environment,
                                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, creationflags=flags)
        try:
            time.sleep(.3)
            self.assertIsNone(process.poll(), 'VM loop did not start')
            process.send_signal(signal.CTRL_BREAK_EVENT if os.name == 'nt' else signal.SIGINT)
            process.communicate(timeout=5)
            self.assertNotEqual(process.returncode, 0)
        finally:
            if process.poll() is None:
                process.kill()
                process.communicate()


if __name__ == '__main__':
    os.environ['PYTHONIOENCODING'] = 'utf-8'
    unittest.main(argv=[sys.argv[0], *rest])
