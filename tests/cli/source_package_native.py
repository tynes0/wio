"""Package-owned native inputs through the real Wio CLI (VM-first)."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time
import unittest


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--wio", type=Path, required=True)
parser.add_argument("--root", type=Path, required=True)
parser.add_argument("--scratch", type=Path, required=True)
parser.add_argument("--backend", choices=("vm", "native"), default="vm")
options, tests = parser.parse_known_args()
for name in ("wio", "root", "scratch"):
    setattr(options, name, getattr(options, name).resolve())


class NativePackages(unittest.TestCase):
    @staticmethod
    def put(path, content):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")

    def setUp(self):
        options.scratch.mkdir(parents=True, exist_ok=True)
        self.root = Path(tempfile.mkdtemp(prefix=self._testMethodName + "-", dir=options.scratch)).resolve()
        self.workspace = self.root / "Workspace İstanbul"
        self.shared = self.workspace / "shared"
        self.left = self.workspace / "left"
        self.right = self.workspace / "right"
        self.app = self.workspace / "app"
        self.environment = dict(os.environ, WIO_ROOT=str(options.root))
        for name in ("LD_PRELOAD", "LD_LIBRARY_PATH", "DYLD_INSERT_LIBRARIES", "DYLD_LIBRARY_PATH",
                     "CCC_OVERRIDE_OPTIONS", "RC_DEBUG_OPTIONS"):
            self.environment.pop(name, None)
        bundled = options.root / "toolchains/windows-x64-mingw/bin"
        if bundled.is_dir():
            self.environment["PATH"] = str(bundled) + os.pathsep + self.environment.get("PATH", "")
        self.package(self.shared, "Shared")
        self.package(self.left, "Left", {"Shared": "../shared"})
        self.package(self.right, "Right", {"Shared": "../shared"})
        self.put(self.shared / "src/Facade.wio", '''using cpp::header("package_api.h");
[Native, CppName(PackageAnswer)]
fn NativeAnswer(value: i32) -> i32;
realm Shared { fn Answer() -> i32 { return NativeAnswer(40); } }
''')
        self.put(self.shared / "native/include/package_api.h", '#pragma once\n#include "offset.inc"\nint PackageAnswer(int);\n')
        self.put(self.shared / "native/include/offset.inc", '#pragma once\n#define PACKAGE_OFFSET 1\n')
        self.put(self.shared / "native/source.cpp", '''#include "package_api.h"
int PackageAnswer(int value) { static int count = 0; return value + PACKAGE_OFFSET + PACKAGE_FACTOR + count++; }
''')
        self.native_manifest()
        for directory, name in ((self.left, "Left"), (self.right, "Right")):
            self.put(directory / "src/Facade.wio", f"use Shared; realm {name} {{ fn Answer() -> i32 {{ return Shared::Answer(); }} }}\n")
        self.put(self.app / "wio.makewio", '''name = "NativeGraphApp"
[wio]
entry = "src/main.wio"
target = "exe"
[build]
config = "Release"
[dependencies.Left]
path = "../left"
[dependencies.Right]
path = "../right"
''')
        self.app_source()

    def tearDown(self):
        result = self._outcome.result
        if any(getattr(test, "test_case", test) is self for test, _ in result.failures + result.errors):
            print("Preserved native-package reproducer:", self.root)
        else:
            self.assertEqual(self.root.parent, options.scratch)
            shutil.rmtree(self.root)

    def package(self, directory, name, dependencies=None):
        content = f'''[package]
name = "{name}"
version = "1.0.0"
sourceRoot = "src"
entry = "Facade.wio"
'''
        for dependency, location in (dependencies or {}).items():
            content += f'\n[dependencies.{dependency}]\npath = "{location}"\n'
        self.put(directory / "wio.makewio", content)

    def native_manifest(self, extra="", factor=1):
        self.package(self.shared, "Shared")
        with (self.shared / "wio.makewio").open("a", encoding="utf-8") as stream:
            stream.write(f'''[wio]
includeDirs = ["native/include"]
nativeSources = ["native/source.cpp"]
backendArgs = ["-DPACKAGE_FACTOR={factor}"]
''' + extra)

    def app_source(self, prefix=""):
        self.put(self.app / "src/main.wio", f'''use Left;
use Right;
use Std::Console as Console;
fn Entry() -> i32
{{
    Console::PrintLine!($"{prefix}${{Left::Answer() + Right::Answer()}}");
    return 0;
}}
''')

    def execute(self, *arguments, success=True, cwd=None):
        result = subprocess.run([str(options.wio), *map(str, arguments)], cwd=cwd or self.app,
                                env=self.environment, capture_output=True, encoding="utf-8",
                                errors="replace", timeout=240)
        self.assertEqual(result.returncode == 0, success, result.stdout + result.stderr)
        return result

    def describe(self, success=True, *extra):
        result = self.execute("project", "describe", "--project", self.app, *extra, success=success)
        return json.loads(result.stdout) if success else result.stdout + result.stderr

    def run_program(self, expected="85", cwd=None):
        result = self.execute("project", "run", "--project", self.app, "--backend", options.backend, cwd=cwd)
        self.assertEqual(result.stdout.splitlines()[-1], expected, result.stdout + result.stderr)
        return result

    def receipt(self):
        info = self.describe()
        return json.loads(Path(info["vm"]["nativeDependencies"]).read_text(encoding="utf-8"))

    def snapshot(self):
        return {file.relative_to(self.root).as_posix(): (hashlib.sha256(file.read_bytes()).hexdigest(), file.stat().st_mtime_ns)
                for file in self.root.rglob("*") if file.is_file()}

    def test_describe_owns_paths_and_deduplicates_diamond_sources(self):
        before = self.snapshot()
        info = self.describe()
        self.assertEqual(len(info["sourcePackages"]), 3)
        self.assertEqual([Path(file).resolve() for file in info["nativeInputs"]["sources"]], [(self.shared / "native/source.cpp").resolve()])
        self.assertEqual(info["nativeInputs"]["arguments"], ["-DPACKAGE_FACTOR=1"])
        self.execute("project", "check", "--project", self.app)
        self.assertEqual(self.snapshot(), before, "Describe/check must not write build artifacts")

    def test_one_native_producer_for_the_diamond(self):
        self.run_program()

    def test_wio_only_body_edit_reuses_native_adapter(self):
        if options.backend != "vm":
            self.skipTest("Adapter reuse is a VM contract")
        self.run_program()
        before = self.receipt()
        self.app_source("warm:")
        self.run_program("warm:85")
        after = self.receipt()
        if sys.platform == "darwin":
            self.assertNotEqual(after["cacheStatus"], "hit", "macOS keeps its documented safe bypass")
        else:
            self.assertEqual(after["cacheStatus"], "hit", after.get("incompleteReasons"))
            self.assertEqual(before["cacheKey"], after["cacheKey"])
            self.assertEqual(after["buildWork"]["sourceCacheStatus"], "hit")
            for phase in ("cppGenerationInvocations", "objectCompilationInvocations", "linkInvocations", "compileLinkInvocations"):
                self.assertEqual(after["buildWork"][phase], 0, phase)

    def test_preserved_mtime_header_edit_invalidates_native_code(self):
        self.run_program()
        file = self.shared / "native/include/offset.inc"
        stamp = file.stat()
        self.put(file, '#pragma once\n#define PACKAGE_OFFSET 2\n')
        os.utime(file, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        self.run_program("87")

    def test_preserved_mtime_native_source_edit_invalidates_native_code(self):
        self.run_program()
        file = self.shared / "native/source.cpp"
        stamp = file.stat()
        self.put(file, file.read_text(encoding="utf-8").replace("+ count++", "+ 3 + count++"))
        os.utime(file, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        self.run_program("91")

    def test_manifest_flags_invalidate_and_do_not_silently_conflict(self):
        self.run_program()
        self.native_manifest(factor=2)
        self.run_program("87")
        file = self.left / "wio.makewio"
        self.put(file, file.read_text(encoding="utf-8") + '[wio]\nbackendArgs = ["-DPACKAGE_FACTOR=3"]\n')
        before = self.snapshot()
        self.assertIn("Conflicting native macro", self.describe(False))
        self.assertEqual(self.snapshot(), before)

    def test_non_macro_producer_requirements_do_not_pick_a_last_winner(self):
        left = self.left / "wio.makewio"
        original = left.read_text(encoding="utf-8")
        for first, second, label in (("-std=c++20", "-std=c++23", "C++ standard"),
                                     ("-O2", "-O3", "optimization level"),
                                     ("-fexceptions", "-fno-exceptions", "feature:exceptions")):
            with self.subTest(label=label):
                self.native_manifest()
                shared = self.shared / "wio.makewio"
                self.put(shared, shared.read_text(encoding="utf-8").replace('"-DPACKAGE_FACTOR=1"', json.dumps(first)))
                self.put(left, original + f'[wio]\nbackendArgs = [{json.dumps(second)}]\n')
                self.assertIn(f"Conflicting native {label}", self.describe(False))
                self.assertFalse((self.app / ".wio-build").exists())

    def test_project_auto_discovered_native_sources_use_content_hashes(self):
        manifest = self.app / "wio.makewio"
        self.put(manifest, manifest.read_text(encoding="utf-8") + '''[package]
name = "AppRoot"
version = "1.0.0"
sourceRoot = "src"
entry = "main.wio"
''')
        source = self.shared / "native/source.cpp"
        self.put(source, "int RootOffset();\n" + source.read_text(encoding="utf-8").replace("+ count++", "+ RootOffset() + count++"))
        root_source = self.app / "native/src/offset.cpp"
        self.put(root_source, "int RootOffset() { return 0; }\n")
        self.run_program()
        stamp = root_source.stat()
        self.put(root_source, "int RootOffset() { return 3; }\n")
        os.utime(root_source, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        self.run_program("91")

    def test_requirements_reject_mismatch_before_outputs(self):
        for field in ("platforms", "architectures", "toolchains", "targets", "configurations", "backends"):
            with self.subTest(field=field):
                self.native_manifest(f'[native]\n{field} = ["not-a-supported-target"]\n')
                self.assertIn("Native requirement mismatch", self.describe(False))
                self.assertFalse((self.app / ".wio-build").exists())

    def test_manifest_relative_relocation_and_unrelated_cwd(self):
        moved = self.root / "Moved workspace İstanbul"
        # Windows file watchers may transiently hold a newly written fixture.
        # Retry only this test-owned move, never a failed Wio build/check.
        for attempt in range(10):
            try:
                self.workspace.rename(moved)
                break
            except PermissionError as error:
                if os.name != "nt" or error.winerror not in (5, 32, 33) or attempt == 9:
                    raise
                time.sleep(0.05)
        self.workspace = moved
        self.app, self.shared = moved / "app", moved / "shared"
        elsewhere = self.root / "elsewhere"
        elsewhere.mkdir()
        self.run_program(cwd=elsewhere)

    def test_dependency_entry_host_run_and_config_are_not_inherited(self):
        self.native_manifest('entry = "missing.wio"\ntarget = "static"\n[host]\nenabled = true\nsources = ["missing.cpp"]\n[run]\nargs = ["bad"]\n[build]\nconfig = "DependencyOnly"\n')
        self.run_program()
        self.assertEqual(self.describe()["config"], "Release")

    def test_missing_input_and_relative_backend_argument_are_rejected(self):
        (self.shared / "native/source.cpp").unlink()
        self.assertIn("Native input", self.describe(False))
        self.put(self.shared / "native/source.cpp", "int PackageAnswer(int value) { return value; }\n")
        manifest = self.shared / "wio.makewio"
        self.put(manifest, manifest.read_text(encoding="utf-8").replace('"-DPACKAGE_FACTOR=1"', '"-Irelative/path"'))
        self.assertIn("Unsupported package backend argument", self.describe(False))

    def test_output_cannot_replace_a_package_native_input(self):
        manifest = self.app / "wio.makewio"
        self.put(manifest, manifest.read_text(encoding="utf-8") + '[outputs]\ndirectory = "../shared/native/include"\n')
        before = self.snapshot()
        self.assertIn("overlaps native inputs", self.describe(False))
        self.assertEqual(self.snapshot(), before)

    def test_failed_native_compile_preserves_previous_program(self):
        self.run_program()
        info = self.describe()
        output = Path(info["vm"]["executable"] if options.backend == "vm" else info["wio"]["output"])
        before = hashlib.sha256(output.read_bytes()).hexdigest()
        self.put(self.shared / "native/source.cpp", "This is not valid C++.\n")
        self.execute("project", "check", "--project", self.app)
        self.execute("project", "build", "--project", self.app, "--backend", options.backend, success=False)
        self.assertEqual(hashlib.sha256(output.read_bytes()).hexdigest(), before)

    def test_vm_only_libraries_are_checked_only_for_vm(self):
        self.native_manifest('[vm]\nnativeLibraries = ["missing-provider.dll"]\nruntimeLibraries = ["missing-runtime.dll"]\n')
        self.describe()
        result = self.execute("project", "check", "--project", self.app, "--backend", "vm", success=False)
        self.assertIn("Missing VM native/runtime library", result.stdout + result.stderr)
        self.assertFalse((self.app / ".wio-build").exists())

    def test_ir_emission_stops_before_the_native_compiler(self):
        self.put(self.shared / "native/source.cpp", "This is not valid C++.\n")
        for mode in ("typed-wir", "lowered-wir", "bytecode"):
            output = self.root / f"emitted-{mode}.out"
            output_option = "--bytecode-output" if mode == "bytecode" else "--ir-output"
            self.execute("project", "build", "--project", self.app, f"--emit-{mode}", output_option, output)
            self.assertTrue(output.is_file())
        self.assertFalse(any(file.suffix in (".exe", ".dll", ".so", ".dylib") for file in self.app.rglob("*")))
        self.assertFalse(any(self.app.rglob("*.cpp")))

    def native_toolchain(self):
        core = options.wio.parent / ("wio.exe" if os.name == "nt" else "wio")
        result = subprocess.run([str(core), "--native-toolchain-info"], env=self.environment,
                                capture_output=True, text=True, encoding="utf-8", timeout=30)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        info = json.loads(result.stdout)
        self.assertEqual(info["schemaVersion"], 1)
        return info

    def test_matching_toolchain_requirements_pass_without_build_outputs(self):
        before = self.snapshot()
        target = self.native_toolchain()
        self.assertEqual(self.snapshot(), before)
        constraints = "[native]\n" + "".join(f'{field} = [{json.dumps(target[key])}]\n' for field, key in (
            ("platforms", "platform"), ("architectures", "architecture"),
            ("toolchains", "toolchain"), ("targets", "target")))
        self.native_manifest(constraints + 'configurations = ["Release"]\nbackends = ["vm", "native"]\n')
        self.describe()
        self.execute("project", "check", "--project", self.app, "--backend", options.backend)
        self.assertFalse((self.app / ".wio-build").exists())

    def test_native_static_sdk_host_keeps_package_native_inputs(self):
        if options.backend != "native":
            self.skipTest("Final native static/SDK host acceptance")
        manifest = self.app / "wio.makewio"
        self.put(manifest, manifest.read_text(encoding="utf-8").replace('target = "exe"', 'target = "static"') +
                 '[host]\nenabled = true\nsources = ["host/main.cpp"]\n')
        self.put(self.app / "src/main.wio", '''use Left; use Right;
[Export] fn Answer() -> i32 { return Left::Answer() + Right::Answer(); }
''')
        self.put(self.app / "host/main.cpp", '''#include <cstdint>
#include <iostream>
#include <wio_sdk.h>
extern "C" const WioModuleApi* WioModuleGetApi();
int main()
{
    auto answer = wio_load_function<std::function<std::int32_t()>>(WioModuleGetApi(), "Answer");
    std::cout << answer() << std::endl;
    return 0;
}
''')
        self.run_program()
        output = Path(self.describe()["host"]["output"])
        before = hashlib.sha256(output.read_bytes()).hexdigest()
        warm = self.run_program()
        self.assertIn("Project host compile: up to date", warm.stdout + warm.stderr)
        host_source = self.app / "host/main.cpp"
        stamp = host_source.stat()
        self.put(self.app / "host/main.cpp", "extern int MissingHostSymbol();\nint main() { return MissingHostSymbol(); }\n")
        os.utime(host_source, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        self.execute("project", "build", "--project", self.app, "--backend", "native", success=False)
        self.assertEqual(hashlib.sha256(output.read_bytes()).hexdigest(), before)
        self.assertEqual(list(output.parent.glob("*.wio-host-*")), [])

    def test_prebuilt_archives_use_dependency_link_order_and_content_hashes(self):
        compiler = self.native_toolchain()["compiler"]
        archiver = shutil.which("ar", path=self.environment.get("PATH"))
        self.assertIsNotNone(archiver, "The qualified native toolchain must include ar")
        self.package(self.shared, "ZBase")
        self.package(self.left, "AUser", {"ZBase": "../shared"})
        self.put(self.shared / "src/Facade.wio", "realm ZBase {}\n")
        self.put(self.left / "native/include/user_api.h", "#pragma once\nint UserAnswer();\n")
        self.put(self.left / "src/Facade.wio", '''using cpp::header("user_api.h");
[Native, CppName(UserAnswer)] fn NativeUserAnswer() -> i32;
realm AUser { fn Answer() -> i32 { return NativeUserAnswer(); } }
''')
        self.put(self.shared / "wio.makewio", (self.shared / "wio.makewio").read_text(encoding="utf-8") +
                 '[wio]\nlinkLibraries = ["native/libBase.a"]\n')
        self.put(self.left / "wio.makewio", (self.left / "wio.makewio").read_text(encoding="utf-8") +
                 '[wio]\nincludeDirs = ["native/include"]\nlinkLibraries = ["native/libUser.a"]\n')
        self.put(self.app / "wio.makewio", '''name = "ArchiveConsumer"
[wio]
entry = "src/main.wio"
target = "exe"
[dependencies.AUser]
path = "../left"
''')
        self.put(self.app / "src/main.wio", '''use AUser; use Std::Console as Console;
fn Entry() -> i32 { Console::PrintLine!(AUser::Answer()); return 0; }
''')

        def archive(name, source, destination):
            # Build helper objects in the owned ASCII scratch directory; the
            # actual consumer still links archives from Unicode package paths.
            self.put(self.root / f"{name}.cpp", source)
            for command in ([compiler, "-c", f"{name}.cpp", "-o", f"{name}.o"],
                            [archiver, "rcs", f"lib{name}.a", f"{name}.o"]):
                result = subprocess.run(command, cwd=self.root, env=self.environment, capture_output=True,
                                        encoding="utf-8", errors="replace", timeout=30)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(self.root / f"lib{name}.a", destination)

        base = self.shared / "native/libBase.a"
        archive("Base", "int BaseAnswer() { return 2; }\n", base)
        archive("User", "int BaseAnswer(); int UserAnswer() { return 40 + BaseAnswer(); }\n",
                self.left / "native/libUser.a")
        libraries = self.describe()["nativeInputs"]["libraries"]
        self.assertEqual([Path(item).name for item in libraries], ["libUser.a", "libBase.a"])
        self.run_program("42")
        stamp = base.stat()
        archive("Base", "int BaseAnswer() { return 3; }\n", base)
        os.utime(base, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        self.run_program("43")


unittest.main(argv=[__file__, *tests], verbosity=2)
