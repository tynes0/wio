"""Scoped CLI discovery, stream, argument and CMake adapter contracts."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


parser = argparse.ArgumentParser()
parser.add_argument("--wio", type=Path, required=True)
parser.add_argument("--root", type=Path, required=True)
parser.add_argument("--scratch", type=Path, required=True)
parser.add_argument("--cmake", default="cmake")
parser.add_argument("--generator", default="")
parser.add_argument("--make-program", default="")
options, remaining = parser.parse_known_args()
WIO = options.wio.resolve()
ROOT = options.root.resolve()


class DailyContracts(unittest.TestCase):
    def setUp(self):
        options.scratch.mkdir(parents=True, exist_ok=True)
        self.temporary = tempfile.TemporaryDirectory(prefix="daily-", dir=options.scratch)
        self.addCleanup(self.temporary.cleanup)
        self.work = Path(self.temporary.name)
        self.project = self.work / "Project space İstanbul"
        self.project.mkdir()
        self.other = self.work / "unrelated"
        self.other.mkdir()
        self.put("wio/Start.wio", "fn Entry() -> i32 { return 0; }\n")
        self.manifest()
        self.environment = os.environ.copy()
        self.environment["WIO_ROOT"] = str(ROOT)
        self.environment.pop("NO_COLOR", None)

    def put(self, relative, text):
        file = self.project / relative
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(text, encoding="utf-8")
        return file

    def manifest(self, extra="", target="exe"):
        self.put("wio.makewio", f'''schemaVersion = 1
name = "DailyContracts"
[wio]
entry = "wio/Start.wio"
target = "{target}"
sourceRoots = ["wio", "modules"]
includeDirs = ["native/include"]
{extra}
''')
        (self.project / "modules").mkdir(exist_ok=True)
        (self.project / "native/include").mkdir(parents=True, exist_ok=True)

    def invoke(self, *arguments, cwd=None, expected=0):
        result = subprocess.run([str(WIO), *map(str, arguments)],
                                cwd=cwd or self.project, env=self.environment,
                                capture_output=True, text=True, encoding="utf-8",
                                errors="replace", timeout=120)
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)
        return result

    def describe(self, *arguments, cwd=None):
        result = self.invoke("project", "describe", *arguments, cwd=cwd)
        return json.loads(result.stdout)

    def test_help_remains_stdout_data(self):
        for arguments in ((), ("--help",), ("project", "--help")):
            result = self.invoke(*arguments)
            self.assertIn("Usage:", result.stdout)
            self.assertEqual(result.stderr, "")

    def test_unknown_command_is_usage_error_on_stderr(self):
        result = self.invoke("projcet", expected=2)
        self.assertEqual(result.stdout, "")
        self.assertIn("Unknown Wio command", result.stderr)

    def test_unknown_project_command_is_usage_error(self):
        result = self.invoke("project", "chek", expected=2)
        self.assertEqual(result.stdout, "")
        self.assertIn("Unknown project subcommand", result.stderr)

    def test_unknown_file_command_is_usage_error(self):
        result = self.invoke("file", "chek", expected=2)
        self.assertEqual(result.stdout, "")
        self.assertIn("Unknown file subcommand", result.stderr)

    def test_other_command_families_share_usage_error_status(self):
        for family in ("dev", "env", "bind", "perf", "migrate"):
            result = self.invoke(family, "unknown-command", expected=2)
            self.assertEqual(result.stdout, "")
            self.assertIn("Unknown", result.stderr)

    def test_explicit_empty_project_path_is_rejected(self):
        for arguments in (("--project", ""), ("",)):
            self.invoke("project", "describe", *arguments, expected=2)

    def test_invalid_build_modes_fail_before_creating_outputs(self):
        for arguments in (("--backend", "bad"), ("--cpp-backend", "bad"),
                          ("--emit-cpp", "--emit-bytecode"),
                          ("--backend", "vm", "--emit-cpp"),
                          ("--backend", "vm", "--cpp-backend", "legacy"),
                          ("--vm-instruction-limit", "1"),
                          ("--ir-output", "unexpected.wir"),
                          ("--bytecode-output", "unexpected.wiob"),
                          ("--backend", "vm", "--vm-instruction-limit", "-1")):
            result = self.invoke("project", "build", *arguments, expected=2)
            self.assertEqual(result.stdout, "")
            self.assertFalse((self.project / ".wio-build").exists())

    def test_missing_project_is_operational_error(self):
        result = self.invoke("project", "describe", "--project", self.other, expected=1)
        self.assertEqual(result.stdout, "")
        self.assertIn("manifest", result.stderr.lower())

    def test_nested_cwd_discovers_exact_manifest(self):
        nested = self.project / "wio/nested"
        nested.mkdir()
        info = self.describe(cwd=nested)
        self.assertEqual(Path(info["manifest"]), self.project / "wio.makewio")

    def test_ambiguous_manifests_require_explicit_file(self):
        self.put("makewio", (self.project / "wio.makewio").read_text(encoding="utf-8"))
        result = self.invoke("project", "describe", expected=1)
        self.assertIn("Ambiguous", result.stderr)
        info = self.describe("--project", self.project / "wio.makewio", cwd=self.other)
        self.assertEqual(Path(info["projectRoot"]), self.project)

    def test_explicit_directory_does_not_borrow_parent_manifest(self):
        nested = self.project / "wio/nested"
        nested.mkdir()
        result = self.invoke("project", "describe", "--project", nested, expected=1)
        self.assertIn("explicitly selected directory", result.stderr)

    def test_legacy_json_is_not_silently_skipped(self):
        nested = self.project / "child"
        nested.mkdir()
        (nested / "wio.project.json").write_text('{}\n', encoding="utf-8")
        result = self.invoke("project", "describe", cwd=nested, expected=1)
        self.assertIn("Legacy JSON", result.stderr)

    def test_positional_and_named_project_paths_conflict(self):
        result = self.invoke("project", "describe", self.project, "--project", self.project, expected=2)
        self.assertEqual(result.stdout, "")
        self.assertIn("not both", result.stderr)

    def test_configuration_precedence_and_relative_project_paths(self):
        self.manifest('[toolchain]\nconfig = "Release"\n[build]\nbuildDir = "generated"\n')
        self.assertEqual(self.describe()["config"], "Release")
        self.manifest('[toolchain]\nconfig = "Release"\n[build]\nconfig = "Debug"\n')
        self.assertEqual(self.describe()["config"], "Debug")
        info = self.describe("--project", self.project, "--config", "Release", "--build-dir", "custom", cwd=self.other)
        self.assertEqual(info["config"], "Release")
        self.assertEqual(Path(info["buildDirectory"]), self.project / "custom")
        self.assertIn("staticLibrary", info["runtime"])
        self.assertEqual(Path(info["sdk"]["includeDirectory"]), ROOT / "sdk/include")

    def test_file_default_uses_manifest_entry_not_conventional_decoy(self):
        self.put("wio/main.wio", "fn Bad() -> i32 { return MissingDecoySymbol; }\n")
        self.invoke("file", "check")
        self.assertFalse((self.project / ".wio-build").exists())

    def test_standalone_library_check_does_not_require_entry(self):
        file = self.other / "Library.wio"
        file.write_text("fn Answer() -> i32 { return 42; }\n", encoding="utf-8")
        self.invoke("file", "check", file, cwd=self.other)
        result = self.invoke("file", "check", file, "--target", "exe", cwd=self.other, expected=1)
        self.assertEqual(result.stdout, "")
        self.assertIn("Entry", result.stderr)

    def test_direct_compiler_diagnostics_leave_stdout_clean(self):
        file = self.other / "Broken.wio"
        file.write_text("fn Entry() -> i32 { return Unknown; }\n", encoding="utf-8")
        result = self.invoke(file, "--dry-run", cwd=self.other, expected=1)
        self.assertEqual(result.stdout, "")
        self.assertIn("Unknown", result.stderr)

    def test_direct_compiler_help_tokens_and_backend_info_are_stdout_data(self):
        source = self.project / "wio/Start.wio"
        for flags, marker in ((("--help",), "--target"),
                              (("--show-tokens", "--dry-run"), "Entry"),
                              (("--show-backend-info", "--dry-run"), "Resolved backend configuration")):
            result = self.invoke(source, *flags)
            self.assertIn(marker, result.stdout)
            self.assertNotIn(marker, result.stderr)

    def test_direct_compiler_bad_option_is_usage_error(self):
        result = self.invoke(self.project / "wio/Start.wio", "--not-a-compiler-option", expected=2)
        self.assertEqual(result.stdout, "")
        self.assertIn("Argument parsing", result.stderr)

    def test_file_check_inherits_only_owning_frontend_context(self):
        self.put("modules/Helper.wio", "realm Helper { fn Value() -> i32 { return 3; } }\n")
        self.put("native/include/fixture.h", "#error analysis must not compile this header\n")
        file = self.put("wio/Utility.wio", '''use Helper;
using cpp::header("fixture.h");
[Native, CppName(fixture::Read)] fn Read() -> i32;
fn Value() -> i32 { return Read() + Helper::Value(); }
''')
        self.invoke("file", "check", file, cwd=self.other)
        outside = self.put("scratch/Outside.wio", "use Helper; fn Value() -> i32 { return Helper::Value(); }\n")
        self.invoke("file", "check", outside, cwd=self.other, expected=1)
        self.assertFalse((self.project / ".wio-build").exists())

    def test_omitted_file_never_checks_repository_playground(self):
        result = self.invoke("file", "check", cwd=self.other, expected=1)
        self.assertIn("Specify FILE", result.stderr)

    def test_color_and_option_conflict_contract(self):
        colored = self.invoke("--color=always", "projcet", expected=2)
        self.assertIn("\x1b[31m", colored.stderr)
        plain = self.invoke("--color=never", "projcet", expected=2)
        self.assertNotIn("\x1b", plain.stderr)
        for arguments in (("--quiet", "--verbose", "project", "describe"),
                          ("project", "describe", "--color", "bad")):
            result = self.invoke(*arguments, expected=2)
            self.assertEqual(result.stdout, "")

    def test_machine_description_remains_clean_with_policy_flags(self):
        info = self.describe("--quiet", "--color", "always")
        self.assertEqual(info["name"], "DailyContracts")

    def test_run_preserves_flag_values_separator_empty_args_and_exit_code(self):
        self.manifest('[run]\nargs = ["manifest"]\n')
        self.put("wio/Start.wio", '''use std::console as console;
fn Entry(args: string[]) -> i32 {
    for (mut index = 1usize; index < args.Count(); index += 1usize) {
        let value = args[index];
        console::Print!($"${value.Count()}:${value}|");
    }
    return 17;
}
''')
        values = ["manifest", "--no-build", "--", "--project", "", "two words"]
        for backend in ("native", "vm"):
            with self.subTest(backend=backend):
                result = self.invoke("project", "run", "--backend", backend, "--quiet",
                                     "--arg", "--no-build", "--arg", "--",
                                     "--", "--project", "", "two words", expected=17)
                # Compare exact payload, not normalized/filtered application lines.
                self.assertEqual(result.stdout, "".join(f"{len(value)}:{value}|" for value in values))
                self.assertNotIn("Generated ", result.stderr)
                reused = self.invoke("project", "run", "--backend", backend, "--quiet",
                                     "--no-build", "--no-manifest-args", "--", "", expected=17)
                self.assertEqual(reused.stdout, "0:|")

    def test_cmake_configure_and_check_never_bootstrap_toolchain(self):
        consumer = self.work / "consumer"
        consumer.mkdir()
        (consumer / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.24)
project(DailyConsumer LANGUAGES NONE)
set(WIO_EXECUTABLE "{WIO.as_posix()}")
include("{ROOT.as_posix()}/cmake/WioProject.cmake")
wio_add_project_targets(Daily MANIFEST "{(self.project / 'wio.makewio').as_posix()}" WIO_ROOT "{ROOT.as_posix()}")
''', encoding="utf-8")
        build = self.work / "cmake-build"
        command = [options.cmake, "-S", str(consumer), "-B", str(build), "-DCMAKE_BUILD_TYPE=Release"]
        if options.generator:
            command += ["-G", options.generator]
        if options.make_program:
            command += [f"-DCMAKE_MAKE_PROGRAM={options.make_program}"]
        for arguments in (command, [options.cmake, "--build", str(build), "--target", "Daily_check"]):
            result = subprocess.run(arguments, env=self.environment, capture_output=True,
                                    text=True, encoding="utf-8", errors="replace", timeout=45)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertFalse((self.project / ".wio-build").exists())

    @unittest.skipUnless(os.name == "nt", "Windows compatibility adapter")
    def test_powershell_wrapper_delegates_without_bootstrap(self):
        command = ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                   str(ROOT / "scripts/Invoke-WioProject.ps1"), "-Project", str(self.project),
                   "-WioExecutable", str(WIO), "-Describe"]
        result = subprocess.run(command, env=self.environment, cwd=self.other, capture_output=True,
                                text=True, encoding="utf-8", errors="replace", timeout=30)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(Path(json.loads(result.stdout)["projectRoot"]), self.project)
        conflict = subprocess.run([*command, "-Configure"], env=self.environment,
                                  capture_output=True, text=True, timeout=30)
        self.assertEqual(conflict.returncode, 2, conflict.stdout + conflict.stderr)
        self.assertEqual(conflict.stdout, "")
        self.assertFalse((self.project / ".wio-build").exists())


if __name__ == "__main__":
    unittest.main(argv=[__file__, *remaining])
