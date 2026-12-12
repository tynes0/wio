"""Wio-written makewio parser: VM-first language tests and CLI acceptance."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--wio", type=Path, required=True)
parser.add_argument("--runner", type=Path, required=True)
parser.add_argument("--root", type=Path, required=True)
parser.add_argument("--source-root", type=Path, help="Contract fixtures; defaults to --root")
parser.add_argument("--scratch", type=Path, required=True)
parser.add_argument("--backend", choices=("vm", "native"), default="vm")
options, test_args = parser.parse_known_args()
for field in ("wio", "runner", "root", "scratch"):
    setattr(options, field, getattr(options, field).resolve())
options.source_root = (options.source_root or options.root).resolve()


class ManifestParser(unittest.TestCase):
    def setUp(self):
        options.scratch.mkdir(parents=True, exist_ok=True)
        self.root = Path(tempfile.mkdtemp(prefix=self._testMethodName + "-", dir=options.scratch))
        self.manifest = self.root / "wio.makewio"
        (self.root / "main.wio").write_text('''use std::console as console;
fn Entry(args: string[]) -> i32
{
    console::PrintLine!(args[1usize]);
    console::PrintLine!(args[2usize]);
    console::PrintLine!(args[3usize]);
    console::PrintLine!(args[4usize]);
    return 0;
}
''', encoding="utf-8")

    def tearDown(self):
        result = self._outcome.result
        if any(getattr(test, "test_case", test) is self for test, _ in result.failures + result.errors):
            print("Preserved manifest reproducer:", self.root)
        else:
            shutil.rmtree(self.root)

    def execute(self, *args, success=True, executable=None):
        result = subprocess.run([str(executable or options.wio), *map(str, args)], cwd=self.root,
                                env=dict(os.environ, WIO_ROOT=str(options.root)), capture_output=True,
                                encoding="utf-8", errors="replace", timeout=240)
        output = result.stdout + result.stderr
        self.assertEqual(result.returncode == 0, success, output)
        return result, output

    def write(self, source):
        self.manifest.write_text(source, encoding="utf-8")

    def snapshot(self):
        return {p.relative_to(self.root).as_posix(): (hashlib.sha256(p.read_bytes()).hexdigest(), p.stat().st_mtime_ns)
                for p in self.root.rglob("*") if p.is_file()}

    def test_wio_parser_contract(self):
        source = options.source_root / "tests/cli_makewio_parser_run.wio"
        if options.backend == "native":
            image = self.root / ("parser.exe" if os.name == "nt" else "parser")
            self.execute(source, "--target", "exe", "--output", image,
                         "--module-dir", options.source_root / "cli")
            _, output = self.execute(executable=image)
        else:
            image = self.root / "parser.wiob"
            self.execute(source, "--emit-bytecode", "--bytecode-output", image,
                         "--module-dir", options.source_root / "cli")
            library = options.wio.parent / ("wio-std-native.dll" if os.name == "nt" else
                                           "wio-std-native.dylib" if os.uname().sysname == "Darwin" else
                                           "wio-std-native.so")
            _, output = self.execute(image, "--native-library", library, executable=options.runner)
        self.assertIn("makewio-parser-ok", output)

    def test_multiline_quoted_args_reach_vm_unchanged(self):
        self.write('''name = "Punctuation, # // = [] ç🚀" # comment
[wio]
entry = 'main.wio'
target = "exe"
[run]
args = [
    "comma, # // = []", # trailing comment
    'C:\\Users\\wio',
    "\\u00e7\\U0001f680",
    "",
]
''')
        before = self.snapshot()
        result, _ = self.execute("project", "describe", "--project", self.manifest)
        self.assertEqual(json.loads(result.stdout)["name"], "Punctuation, # // = [] ç🚀")
        self.assertEqual(self.snapshot(), before)
        result, _ = self.execute("project", "run", "--project", self.manifest, "--backend", "vm")
        self.assertEqual(result.stdout.splitlines(), ["comma, # // = []", "C:\\Users\\wio", "ç🚀", ""])

    def test_invalid_manifests_stop_before_build(self):
        cases = [
            ('name = "X"\n[wio]\ntarget = []\n', "Expected a string"),
            ('name = "X"\n[wio]\nsourceRoots = "wio"\n', "array of strings"),
            ('name = "X"\n[host]\nenabled = flase\n', "Expected true/false"),
            ('name = "X"\n[build]\nconfg = "Release"\n', "Unknown or unsupported"),
            ('name = "X"\n[vm]\ninstructionLimit = 18446744073709551616\n', "outside the u64"),
            ('schemaVersion = 2\nname = "X"\n', "Unsupported schemaVersion"),
            ('name = "X"\n[package]\n[package]\n', "Duplicate section"),
            ('name = "X"\n[run]\nargs = ["x" "y"]\n', "Expected ','"),
            ('name = "X"\n[run]\nargs = ["x",\n', "Unterminated array"),
            ('name = "X"\n[dependencies.Pkg]\n', "Missing dependency path"),
        ]
        for source, expected in cases:
            with self.subTest(source=source):
                self.write(source)
                before = self.snapshot()
                _, output = self.execute("project", "build", "--project", self.manifest, success=False)
                self.assertIn(expected, output)
                self.assertRegex(output, r"wio\.makewio:\d+:\d+:")
                self.assertEqual(self.snapshot(), before, "Invalid manifest launched or wrote build artifacts")

    def test_repository_manifests_share_the_same_typed_model(self):
        roots = ("examples", "playground", "tools", "tests/projects", "docs/reference/projects")
        manifests = sorted(p for folder in roots for p in (options.source_root / folder).rglob("wio.makewio")
                           if not any(part in (".wio-build", "build", "node_modules") for part in p.parts))
        self.assertGreaterEqual(len(manifests), 15)
        for manifest in manifests:
            with self.subTest(manifest=manifest):
                self.execute("project", "describe", "--project", manifest)


unittest.main(argv=[__file__, *test_args])
