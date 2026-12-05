"""Standard-covered shared/static VM libraries separate adapter and wrapper work."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

parser = argparse.ArgumentParser()
parser.add_argument("--wio", type=Path, required=True)
parser.add_argument("--wio-root", type=Path, required=True)
parser.add_argument("--build", type=Path, required=True)
parser.add_argument("--scratch", type=Path, required=True)
parser.add_argument("--cxx", required=True)
parser.add_argument("--generator", required=True)
parser.add_argument("--platform", default="")
parser.add_argument("--config", default="Release")
parser.add_argument("--mingw", default="")
parser.add_argument("--path-stress", action="store_true")
parser.add_argument("--keep-scratch", action="store_true")
options, test_args = parser.parse_known_args()
WIO = options.wio.resolve()
ROOT = options.wio_root.resolve()
BUILD = options.build.resolve()
SUFFIX = ".exe" if os.name == "nt" else ""


class StandardLibraries(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        options.scratch.mkdir(parents=True, exist_ok=True)
        cls.base = Path(tempfile.mkdtemp(prefix="libs-", dir=options.scratch.resolve()))
        if not options.keep_scratch:
            cls.addClassCleanup(shutil.rmtree, cls.base)
        cls.runtime = cls.base / ("Runtime Türkçe 🦀" if options.path_stress else "runtime")
        result = subprocess.run(["cmake", "--install", str(BUILD), "--config", options.config,
                                 "--component", "WioVmRuntime", "--prefix", str(cls.runtime)],
                                capture_output=True, text=True, timeout=90)
        if result.returncode:
            raise RuntimeError(result.stdout + result.stderr)

    def write_module(self, offset=2):
        declarations = '''using cpp::header("fixture.h");
[Native, CppName(AddOffset)] fn NativeAdd(value: i32, offset: i32) -> i32;
''' if self.native else "use std::math as math;\n"
        answer = f"NativeAdd(value, {offset})" if self.native else f"math::Abs(-value) + {offset}"
        (self.project / "wio/module.wio").write_text(declarations + f'''[export]
fn Answer(value: i32) -> i32
{{
    return {answer};
}}

[export]
fn Echo(value: string) -> string
{{
    return value;
}}
''', encoding="utf-8")

    def command(self, command, *arguments, success=True):
        runner = ["--vm-runner", str(self.project / "absent-runner")] if self.missing_runner else []
        result = subprocess.run([str(WIO), "project", command, "--project", str(self.project),
                                 "--build-dir", str(self.build), "--config", options.config,
                                 *runner, *map(str, arguments)], env=self.environment, cwd=self.project,
                                capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=240)
        output = result.stdout + result.stderr
        if success:
            self.assertEqual(result.returncode, 0, output)
        else:
            self.assertNotEqual(result.returncode, 0, output)
        return output

    def module_compilations(self):
        if not self.trace.exists():
            return 0
        commands = [json.loads(line) for line in self.trace.read_text(encoding="utf-8").splitlines()]
        return sum(any(".vm-module.cpp" in arg for arg in command) for command in commands)

    def module_objects(self):
        return {str(path): path.stat().st_mtime_ns for path in self.build.rglob("*")
                if ".vm-module" in path.name and path.suffix.lower() in (".obj", ".o")}

    def project_environment(self):
        return os.environ.copy()

    def check_standard(self, output):
        if self.native:
            if not self.native_source:
                self.assertIn("building a project-specific adapter", output)
        elif self.missing_runner:
            self.assertNotIn("reusing the standard adapter", output)
        else:
            self.assertIn("no project C++ adapter build", output)
            self.assertNotIn("Generated C++ output:", output)
            for directory in (self.project, self.build):
                self.assertEqual(list(directory.rglob("*.wio.cpp")), [], "A project adapter was emitted")
        for directory in (self.project, self.build):
            self.assertEqual(list(directory.rglob(".wbc/*")), [], "Private bytecode staging leaked")

    def scenario(self, kind, host_enabled=True, native=False, missing_runner=False, native_source=False):
        self.native = native
        self.native_source = native_source
        self.missing_runner = missing_runner
        case = self.base / (kind + ("-no-runner" if missing_runner else
                                   "-bare" if not host_enabled else "-native" if native else ""))
        self.project = case / ("Library Türkçe 🦀" if options.path_stress else "Library Project")
        self.build = case / ("nested-build-" * 6) / "Build Türkçe 🦀" if options.path_stress else case / "build"
        (self.project / "wio").mkdir(parents=True)
        (self.project / "host").mkdir()
        (self.project / "native").mkdir()
        (self.project / "native/fixture.h").write_text(
            "#pragma once\n#define FIXTURE_OFFSET 0\nint AddOffset(int value, int offset);\n" if native_source else
            "#pragma once\ninline int AddOffset(int value, int offset) { return value + offset; }\n")
        if native_source:
            (self.project / "native/fixture.cpp").write_text(
                '#include "fixture.h"\nint AddOffset(int value, int offset) { return value + offset + FIXTURE_OFFSET; }\n')
        host = (ROOT / "tests/projects/vm_library_cli/host/main.cpp").read_text(encoding="utf-8")
        host = '#include <cstdlib>\n' + host.replace('!= 42)', '!= std::stoi(std::getenv("WIO_TEST_EXPECTED")))')
        (self.project / "host/main.cpp").write_text(host, encoding="utf-8")
        self.write_module()
        static = kind == "static"
        extension = ".lib" if os.name == "nt" and not options.mingw else ".a"
        if not static:
            extension = ".dll" if os.name == "nt" else ".dylib" if sys.platform == "darwin" else ".so"
        module_leaf = ("modül-🦀" if options.path_stress else "module") + extension
        host_leaf = ("host-🦀" if options.path_stress else "host") + SUFFIX
        manifest = f'''name = "StandardLibrary"
[wio]
entry = "wio/module.wio"
target = "{kind}"
sourceRoots = ["wio"]
includeDirs = ["native"]
nativeSources = {json.dumps(["native/fixture.cpp"] if native_source else [])}
[host]
enabled = {str(host_enabled).lower()}
sources = ["host/main.cpp"]
compilerArgs = {json.dumps(["-DWIO_TEST_STATIC"] if static else [])}
linkerArgs = {json.dumps(["-municode"] if options.mingw else [])}
[vm]
runtimePrefix = {json.dumps(str(self.runtime), ensure_ascii=False)}
generator = {json.dumps(options.generator)}
generatorPlatform = {json.dumps(options.platform)}
cxxCompiler = {json.dumps(options.cxx)}
getter = "WioCliStaticContract"
moduleOutput = "deploy/{kind}/{module_leaf}"
hostOutput = "deploy/{kind}/{host_leaf}"
[run]
args = ["manifest-arg"]
'''
        (self.project / "wio.makewio").write_text(manifest, encoding="utf-8")
        self.trace = case / "compiler.jsonl"
        self.environment = self.project_environment()
        self.environment["WIO_ROOT"] = str(ROOT)
        self.environment["WIO_TEST_EXPECTED"] = "42"
        self.environment["WIO_TEST_CXX_TRACE"] = str(self.trace)
        self.environment["CMAKE_CXX_COMPILER_LAUNCHER"] = ";".join(
            [sys.executable, str(ROOT / "tests/cli/compiler_trace.py")])
        trace_supported = "Ninja" in options.generator or "Makefiles" in options.generator
        operation = "run" if host_enabled else "build"
        run_arguments = ["--arg", "two words"] if host_enabled else []
        cold = self.command(operation, "--backend", "vm", *run_arguments)
        self.check_standard(cold)
        if native or missing_runner:
            self.assertIn("Generated C++ output:", cold)
        if trace_supported:
            self.assertEqual(self.module_compilations(), 1, "Cold library wrapper must compile once")
        initial_objects = self.module_objects()
        self.assertTrue(initial_objects, "No compiled embedding wrapper was found")
        info = json.loads(self.command("describe"))
        bytecode = Path(info["vm"]["bytecode"])
        image = self.project / f"deploy/{kind}/{module_leaf}"
        initial_stamp = bytecode.stat().st_mtime_ns
        initial_bytecode_hash = hashlib.sha256(bytecode.read_bytes()).hexdigest()
        initial_image = hashlib.sha256(image.read_bytes()).hexdigest()
        self.trace.write_text("", encoding="utf-8")
        self.check_standard(self.command(operation, "--backend", "vm", *run_arguments))
        if trace_supported:
            self.assertEqual(self.module_compilations(), 0, "Unchanged library must not recompile its wrapper")
        self.assertEqual(self.module_objects(), initial_objects)
        self.assertEqual(hashlib.sha256(bytecode.read_bytes()).hexdigest(), initial_bytecode_hash)
        if not native and not missing_runner:
            self.assertEqual(bytecode.stat().st_mtime_ns, initial_stamp)
        # A custom adapter request emits fresh public bytecode on every native
        # dependency validation. Its content-addressed retained input, rather
        # than that public sidecar's mtime, preserves the wrapper object above.
        self.write_module(3)
        self.environment["WIO_TEST_EXPECTED"] = "43"
        self.check_standard(self.command(operation, "--backend", "vm", *run_arguments))
        if trace_supported:
            self.assertEqual(self.module_compilations(), 1, "Changed bytecode must rebuild only the embedding wrapper")
        self.assertNotEqual(self.module_objects(), initial_objects)
        self.assertNotEqual(hashlib.sha256(image.read_bytes()).hexdigest(), initial_image)
        valid_image = hashlib.sha256(image.read_bytes()).hexdigest()
        (self.project / "wio/module.wio").write_text("[export] fn Answer() -> i32 { return missing; }\n")
        self.command("build", "--backend", "vm", success=False)
        self.assertEqual(hashlib.sha256(image.read_bytes()).hexdigest(), valid_image)
        self.command("run", "--backend", "vm", "--no-build", "--arg", "two words", success=host_enabled)
        if host_enabled:
            self.write_module(3)
            host_path = self.project / "host/main.cpp"
            good_host = host_path.read_text(encoding="utf-8")
            host_image = self.project / f"deploy/{kind}/{host_leaf}"
            previous_host = hashlib.sha256(host_image.read_bytes()).hexdigest()
            host_path.write_text("#error deliberate host compilation failure\n", encoding="utf-8")
            try:
                self.command("build", "--backend", "vm", success=False)
                self.assertEqual(hashlib.sha256(image.read_bytes()).hexdigest(), valid_image)
                self.assertEqual(hashlib.sha256(host_image.read_bytes()).hexdigest(), previous_host)
                self.command("run", "--backend", "vm", "--no-build", "--arg", "two words")
            finally:
                host_path.write_text(good_host, encoding="utf-8")
        self.command("package", "--backend", "vm", "--no-build", "--output-dir", case / "packages")
        package = case / "packages/standardlibrary"
        metadata = json.loads((package / "wio-package.json").read_text(encoding="utf-8"))
        relocated = case / "relocated"
        assert package.resolve().is_relative_to(self.base.resolve())
        shutil.move(str(package), relocated)
        if not host_enabled:
            self.assertIsNone(metadata["entrypoint"])
            self.assertTrue((relocated / f"lib/{module_leaf}").is_file())
            return
        args = [str(relocated / metadata["entrypoint"])]
        if not static:
            args.append(str(relocated / f"lib/{module_leaf}"))
        args.extend(["manifest-arg", "two words"])
        environment = self.environment.copy()
        environment.pop("WIO_ROOT", None)
        result = subprocess.run(args, env=environment, cwd=case, capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("vm-library-cli-ok", result.stdout)

    def test_shared(self):
        self.scenario("shared")

    def test_static(self):
        self.scenario("static")

    def test_shared_without_host(self):
        self.scenario("shared", host_enabled=False)

    def test_static_without_host(self):
        self.scenario("static", host_enabled=False)

    def test_custom_header_keeps_project_adapter(self):
        self.scenario("shared", native=True)

    def test_missing_runner_keeps_library_build_available(self):
        self.scenario("shared", host_enabled=False, missing_runner=True)


if __name__ == "__main__":
    unittest.main(argv=[__file__, *test_args])
