"""Native adapter reuse, content validation, and per-request cohort isolation."""

import argparse
import concurrent.futures
import hashlib
import json
import os
import shutil
from pathlib import Path
import subprocess
import tempfile
import unittest
import uuid

PARSER = argparse.ArgumentParser()
PARSER.add_argument("--wio", type=Path, required=True)
PARSER.add_argument("--runner", type=Path, required=True)
PARSER.add_argument("--scratch", type=Path, required=True)
PARSER.add_argument("--wio-root", type=Path)
OPTIONS, TEST_ARGS = PARSER.parse_known_args()
WIO = OPTIONS.wio.resolve()
RUNNER = OPTIONS.runner.resolve()
APPLE_TOOLCHAIN = os.name != "nt" and os.uname().sysname == "Darwin"
requires_reuse = unittest.skipIf(APPLE_TOOLCHAIN, "Apple adapter reuse is deferred; safe fallback is tested separately")


class NativeFixture:
    def setUp(self):
        OPTIONS.scratch.mkdir(parents=True, exist_ok=True)
        self.temporary = tempfile.TemporaryDirectory(prefix="adapter-", dir=OPTIONS.scratch)
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name).resolve() / "Project İstanbul"
        self.root.mkdir()
        (self.root / "cohorts").mkdir()
        self.environment = os.environ.copy()
        # Test a classified baseline rather than inheriting CI's Python loader
        # overrides. Their conservative production bypass is tested separately.
        for name in ("LD_PRELOAD", "LD_LIBRARY_PATH", "DYLD_INSERT_LIBRARIES", "DYLD_LIBRARY_PATH",
                     "CCC_OVERRIDE_OPTIONS", "RC_DEBUG_OPTIONS"):
            self.environment.pop(name, None)
        if OPTIONS.wio_root:
            self.environment["WIO_ROOT"] = str(OPTIONS.wio_root.resolve())
            bundled = OPTIONS.wio_root.resolve() / "toolchains/windows-x64-mingw/bin"
            if bundled.is_dir():
                self.environment["PATH"] = str(bundled) + os.pathsep + self.environment.get("PATH", "")
        self.write("native/inner.h", "#pragma once\n#ifndef ANSWER_OFFSET\n#define ANSWER_OFFSET 1\n#endif\n")
        self.write("native/fixture.h", '#pragma once\n#include "inner.h"\nint Answer(int value);\n')
        self.write("native/fixture.cpp", '#include "fixture.h"\nint Answer(int value) { return value + ANSWER_OFFSET; }\n')
        self.write("main.wio", '''using cpp::header("fixture.h");
[Native, CppName(Answer)] fn Answer(value: i32) -> i32;
fn Entry() -> i32 { return Answer(41) == 42 ? 0 : 9; }
''')
        self.native = self.root / ("bridge.dll" if os.name == "nt" else "bridge.dylib" if os.uname().sysname == "Darwin" else "bridge.so")

    def write(self, name, content):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")

    def arguments(self, cohort, extra=()):
        return [str(WIO), "main.wio", "--target", "shared", "--output", str(self.native),
                "--native-bridge-only", "--bytecode-sidecar", "program.wiob", "--include-dir", "native",
                "--backend-arg", "native/fixture.cpp", "--native-requirements-output", "requirements.json",
                "--native-dependencies-output", "dependencies.json", "--native-adapter-cache", "cache",
                "--native-cohort-output", str(cohort), *extra]

    def compile(self, *extra, success=True):
        cohort = self.root / "cohorts" / uuid.uuid4().hex
        result = subprocess.run(self.arguments(cohort, extra), cwd=self.root, env=self.environment,
                                capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=180)
        output = result.stdout + result.stderr
        if success:
            self.assertEqual(result.returncode, 0, output)
            report = json.loads((self.root / "dependencies.json").read_text(encoding="utf-8"))
            return output, report, cohort
        self.assertNotEqual(result.returncode, 0, output)
        self.assertFalse((cohort / "receipt-v1").exists())
        return output

    def run_cohort(self, cohort, expected=0):
        receipt = (cohort / "receipt-v1").read_text(encoding="utf-8").splitlines()
        self.assertEqual(receipt[0], "wio-native-cohort-v1")
        producer, bytecode = map(json.loads, receipt[1:])
        self.assertEqual(Path(producer).parent, cohort)
        self.assertEqual(Path(bytecode).parent, cohort)
        result = subprocess.run([str(RUNNER), bytecode, "--native-library", producer], cwd=self.root,
                                env=self.environment, capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)

    def warm(self, *arguments):
        output, report, cohort = self.compile(*arguments)
        self.assertEqual(report["cacheStatus"], "miss", report["incompleteReasons"])
        self.assertRegex(report["cacheKey"], "^[0-9a-f]{64}$", report["incompleteReasons"])
        self.assertTrue((self.root / "cache/entry-v1").exists(), report["incompleteReasons"])
        self.run_cohort(cohort)
        return report

    def compiler(self):
        found = shutil.which("g++", path=self.environment.get("PATH"))
        self.assertTrue(found, "fixture compiler is required")
        return found

    def archive(self, directory, value):
        self.write("archive.cpp", f"int External() {{ return {value}; }}\n")
        result = subprocess.run([self.compiler(), "-std=c++20", "-fPIC", "-c", "archive.cpp", "-o", "archive.o"],
                                cwd=self.root, env=self.environment, capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        result = subprocess.run([self.compiler(), "-print-prog-name=ar"], env=self.environment,
                                capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode, 0, result.stderr)
        archiver = result.stdout.strip()
        (self.root / directory).mkdir(parents=True, exist_ok=True)
        result = subprocess.run([archiver, "rcs", directory + "/libshadow.a", "archive.o"],
                                cwd=self.root, env=self.environment, capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


class NativeAdapterCache(NativeFixture, unittest.TestCase):
    @requires_reuse
    def test_vm_helper_insertion_preserves_native_producer(self):
        self.write("bindings.wio", '''using cpp::header("fixture.h");
[Native, CppName(Answer)] fn Answer(value: i32) -> i32;
''')
        self.write("main.wio", '''use bindings;
use std::console as console;
fn Entry() -> i32 { console::PrintLine!("cache-probe"); return Answer(41) == 42 ? 0 : 9; }
''')
        before = self.warm()
        self.write("main.wio", '''use bindings;
use std::console as console;
fn Increment(value: i32) -> i32 { return value + 1; }
fn Entry() -> i32 { console::PrintLine!("cache-probe"); return Answer(41) == 42 and Increment(41) == 42 ? 5 : 9; }
''')
        _, after, cohort = self.compile()
        self.assertEqual(before["requirementsSha256"], after["requirementsSha256"])
        self.assertEqual(after["cacheStatus"], "hit", after["incompleteReasons"])
        self.assertEqual(before["artifactSha256"], after["artifactSha256"])
        self.assert_no_native_work(after)
        self.run_cohort(cohort, expected=5)

    def assert_no_native_work(self, report):
        work = report["buildWork"]
        self.assertEqual(work["sourceCacheStatus"], "hit")
        for operation in ("cppGenerationInvocations", "objectCompilationInvocations",
                          "linkInvocations", "compileLinkInvocations"):
            self.assertEqual(work[operation], 0, operation)
        self.assertGreater(work["preprocessingInvocations"], 0)
        self.assertGreater(work["toolchainQueryInvocations"], 0)

    @requires_reuse
    def test_any_codec_keeps_identity_after_vm_helper_insertion(self):
        self.write("native/fixture.h", '''#pragma once
#include <any.h>
#include "inner.h"
inline wio::runtime::Any Echo(wio::runtime::Any value) { return value; }
int Answer(int value);
''')
        self.write("bindings.wio", '''using cpp::header("fixture.h");
[Native, CppName(Echo)] fn Echo(value: any) -> any;
''')
        self.write("main.wio", '''use bindings;
fn Entry() -> i32 { let value: any = 41; return (Echo(value) fit i32) == 41 ? 0 : 9; }
''')
        before = self.warm()
        self.write("main.wio", '''use bindings;
fn Increment(value: i32) -> i32 { return value + 1; }
fn Entry() -> i32 {
    let value: any = 41;
    return (Echo(value) fit i32) == 41 and Increment(41) == 42 ? 7 : 9;
}
''')
        _, after, cohort = self.compile()
        self.assertEqual(before["requirementsSha256"], after["requirementsSha256"])
        self.assertEqual(after["cacheStatus"], "hit")
        self.assert_no_native_work(after)
        self.run_cohort(cohort, expected=7)

    @requires_reuse
    def test_native_task_sidecar_survives_vm_helper_insertion(self):
        self.write("native/fixture.h", '''#pragma once
#include <std_async.h>
#include "inner.h"
inline wio::runtime::AsyncTask<std::int32_t> ForwardTask(wio::runtime::AsyncTask<std::int32_t> task) { return task; }
int Answer(int value);
''')
        self.write("bindings.wio", '''using cpp::header("fixture.h");
[Native, CppName(ForwardTask)] fn ForwardTask(task: coroutine<i32>) -> coroutine<i32>;
''')
        self.write("main.wio", '''use bindings;
async fn Value() -> i32 { return 42; }
async fn Entry() -> i32 { let value = await ForwardTask(Value()); return value == 42 ? 0 : 9; }
''')
        before = self.warm()
        self.write("main.wio", '''use bindings;
fn Increment(value: i32) -> i32 { return value + 1; }
async fn Value() -> i32 { return 42; }
async fn Entry() -> i32 {
    let value = await ForwardTask(Value());
    return value == 42 and Increment(41) == 42 ? 8 : 9;
}
''')
        _, after, cohort = self.compile()
        self.assertEqual(before["requirementsSha256"], after["requirementsSha256"])
        self.assertEqual(after["cacheStatus"], "hit")
        self.assert_no_native_work(after)
        self.run_cohort(cohort, expected=8)

    @requires_reuse
    def test_vm_body_edit_reuses_native_producer(self):
        before = self.warm()
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace(
            "return Answer(41)", "let vmOnly = 123; return Answer(41)"))
        output, after, cohort = self.compile()
        self.assertIn("cache: hit (no native compilation or link)", output)
        self.assertEqual(after["cacheStatus"], "hit")
        self.assert_no_native_work(after)
        self.assertEqual(before["cacheKey"], after["cacheKey"])
        self.assertEqual(before["artifactSha256"], after["artifactSha256"])
        self.run_cohort(cohort)

    @requires_reuse
    def test_transitive_header_change_invalidates_native(self):
        before = self.warm()
        self.write("native/inner.h", "#pragma once\n#define ANSWER_OFFSET 2\n")
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("== 42", "== 43"))
        _, after, cohort = self.compile()
        self.assertEqual(after["cacheStatus"], "miss")
        self.assertNotEqual(before["cacheKey"], after["cacheKey"])
        self.run_cohort(cohort)

    @requires_reuse
    def test_new_optional_header_invalidates_native(self):
        self.write("native/inner.h", '''#pragma once
#if __has_include("optional.h")
#include "optional.h"
#else
#define ANSWER_OFFSET 1
#endif
''')
        before = self.warm()
        self.write("native/optional.h", "#define ANSWER_OFFSET 2\n")
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("== 42", "== 43"))
        _, after, cohort = self.compile()
        self.assertEqual(after["cacheStatus"], "miss")
        self.assertNotEqual(before["cacheKey"], after["cacheKey"])
        self.run_cohort(cohort)

    @requires_reuse
    def test_higher_priority_library_and_contents_are_revalidated(self):
        self.write("native/fixture.cpp", '#include "fixture.h"\nint External();\nint Answer(int value) { return value + External(); }\n')
        (self.root / "native/high").mkdir()
        self.archive("native/low", 1)
        arguments = ("--link-dir", "native/high", "--link-dir", "native/low", "--link-lib", "shadow")
        before = self.warm(*arguments)
        # A foreign-format file cannot shadow GNU ELF/PE resolution. Keep a
        # real-driver regression in addition to the snapshot's policy matrix.
        self.assertIn(before["librarySearch"]["policy"], ("gnu-elf", "gnu-pe"))
        self.assertGreater(before["librarySearch"]["candidateChecks"], 0)
        self.write("native/high/libshadow.dylib", "not a GNU ELF/PE library")
        _, unchanged, cohort = self.compile(*arguments)
        self.assertEqual(unchanged["cacheStatus"], "hit", unchanged["incompleteReasons"])
        self.assertEqual(before["cacheKey"], unchanged["cacheKey"])
        self.assert_no_native_work(unchanged)
        self.run_cohort(cohort)
        self.archive("native/high", 2)
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("== 42", "== 43"))
        _, after, cohort = self.compile(*arguments)
        self.assertEqual(after["cacheStatus"], "miss")
        self.assertNotEqual(before["cacheKey"], after["cacheKey"])
        self.run_cohort(cohort)
        self.archive("native/high", 3)
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("== 43", "== 44"))
        _, changed, cohort = self.compile(*arguments)
        self.assertEqual(changed["cacheStatus"], "miss")
        self.assertNotEqual(after["cacheKey"], changed["cacheKey"])
        self.run_cohort(cohort)

    def test_unowned_cache_falls_back_without_modifying_user_files(self):
        (self.root / "cache").mkdir()
        self.write("cache/hand-written.txt", "preserve this")
        _, report, cohort = self.compile()
        self.assertEqual(report["cacheStatus"], "unavailable")
        self.assertEqual((self.root / "cache/hand-written.txt").read_text(), "preserve this")
        self.run_cohort(cohort)

    @requires_reuse
    def test_explicit_library_in_unicode_project(self):
        self.write("native/fixture.cpp", '#include "fixture.h"\nint External();\nint Answer(int value) { return value + External(); }\n')
        self.archive("native/low", 1)
        self.warm("--link-lib", "native/low/libshadow.a")
        _, report, cohort = self.compile("--link-lib", "native/low/libshadow.a")
        self.assertEqual(report["cacheStatus"], "hit", report["incompleteReasons"])
        self.run_cohort(cohort)

    @requires_reuse
    def test_project_root_library_search_ignores_unrelated_files(self):
        self.write("native/fixture.cpp", '#include "fixture.h"\nint External();\nint Answer(int value) { return value + External(); }\n')
        self.archive(".", 1)
        before = self.warm("--link-dir", ".", "--link-lib", "shadow")
        self.write("unrelated-build-output.tmp", "not a linker input")
        _, after, cohort = self.compile("--link-dir", ".", "--link-lib", "shadow")
        self.assertEqual(after["cacheStatus"], "hit", after["incompleteReasons"])
        self.assertEqual(before["cacheKey"], after["cacheKey"])
        self.assert_no_native_work(after)
        self.run_cohort(cohort)

    @unittest.skipIf(os.name != "nt" and os.uname().sysname == "Darwin", "GNU assembler fixture")
    def test_external_assembler_input_bypasses_reuse(self):
        (self.root / "native/payload.bin").write_bytes(b"\x90")
        self.write("native/fixture.cpp", r'''#include "fixture.h"
asm(".inc" "bin \"native/payload.bin\"\n");
int Answer(int value) { return value + 1; }
''')
        _, report, cohort = self.compile()
        self.assertEqual(report["cacheStatus"], "bypass")
        self.assertTrue(any("assembler-external-inputs" in reason for reason in report["incompleteReasons"]))
        self.assertFalse((self.root / "cache/entry-v1").exists())
        self.run_cohort(cohort)

    @requires_reuse
    def test_corrupt_native_cache_is_a_miss(self):
        self.warm()
        (self.root / "cache/producer-v1").write_bytes(b"corrupt cached native library")
        _, report, cohort = self.compile()
        self.assertEqual(report["cacheStatus"], "miss")
        self.run_cohort(cohort)

    @requires_reuse
    def test_corrupt_source_cache_regenerates_without_stale_code(self):
        self.warm()
        self.write("cache/source-v1", "corrupt generated source")
        _, report, cohort = self.compile()
        self.assertEqual(report["buildWork"]["sourceCacheStatus"], "miss")
        self.assertEqual(report["buildWork"]["cppGenerationInvocations"], 1)
        self.assertNotEqual((self.root / "cache/source-v1").read_text(encoding="utf-8"), "corrupt generated source")
        self.run_cohort(cohort)

    @requires_reuse
    def test_explicit_rebuild_does_not_hit(self):
        self.warm()
        output, report, cohort = self.compile("--native-adapter-rebuild")
        self.assertNotIn("cache: hit", output)
        self.assertEqual(report["cacheStatus"], "miss")
        self.run_cohort(cohort)

    @requires_reuse
    def test_failed_native_build_preserves_last_success(self):
        self.warm()
        before = {name: (self.root / name).read_bytes() for name in
                  (self.native.name, "program.wiob", "requirements.json", "dependencies.json", "cache/entry-v1")}
        self.write("native/inner.h", "#error deliberate native compile failure\n")
        self.compile(success=False)
        for name, content in before.items():
            self.assertEqual((self.root / name).read_bytes(), content, name)

    def test_unclassified_options_bypass_reuse(self):
        if not APPLE_TOOLCHAIN:
            self.warm()
        _, report, cohort = self.compile("--backend-arg=-fno-omit-frame-pointer")
        self.assertEqual(report["cacheStatus"], "bypass")
        self.run_cohort(cohort)

    def test_volatile_time_macros_keep_one_shot_builds_working(self):
        self.write("native/fixture.cpp", '''#include "fixture.h"
const char* BuildTimestamp() { return __TIME__; }
int Answer(int value) { return value + ANSWER_OFFSET; }
''')
        _, report, cohort = self.compile()
        self.assertEqual(report["cacheStatus"], "bypass")
        self.assertTrue(any("preprocessor-dependency-capture-failed" in reason
                            for reason in report["incompleteReasons"]))
        self.assertFalse((self.root / "cache/entry-v1").exists())
        self.run_cohort(cohort)

    def test_loader_environment_conservatively_bypasses_reuse(self):
        self.environment["LD_LIBRARY_PATH"] = str(self.root / "native")
        _, report, cohort = self.compile()
        self.assertEqual(report["cacheStatus"], "bypass")
        self.assertIn("tool-loader-environment-unclassified: LD_LIBRARY_PATH", report["incompleteReasons"])
        self.run_cohort(cohort)

    def test_link_only_compile_flag_preserves_one_shot_semantics(self):
        if not APPLE_TOOLCHAIN:
            self.warm()
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("== 42", "== 43"))
        _, report, cohort = self.compile("--link-lib=-DANSWER_OFFSET=2")
        self.assertEqual(report["cacheStatus"], "bypass")
        self.assertTrue(any("unclassified-link-option" in reason for reason in report["incompleteReasons"]))
        self.run_cohort(cohort)

    def test_host_cpu_flags_bypass_reuse(self):
        supported = subprocess.run([self.compiler(), "-march=native", "-fsyntax-only", "-x", "c++", "-"],
                                   input="int fixture;", env=self.environment, capture_output=True, text=True, timeout=30)
        if supported.returncode:
            self.skipTest("backend does not support -march=native")
        if not APPLE_TOOLCHAIN:
            self.warm()
        _, report, cohort = self.compile("--backend-arg=-march=native")
        self.assertEqual(report["cacheStatus"], "bypass")
        self.assertTrue(any("host-cpu-option-unclassified" in reason for reason in report["incompleteReasons"]))
        self.run_cohort(cohort)

    @requires_reuse
    def test_cache_storage_cannot_overwrite_a_native_input(self):
        self.warm()
        self.write("cache/producer-v1", "#define ANSWER_OFFSET 1\n")
        self.write("native/inner.h", '#pragma once\n#include "../cache/producer-v1"\n')
        before = {name: (self.root / "cache" / name).read_bytes()
                  for name in ("owner-v1", "entry-v1", "producer-v1")}
        output = self.compile(success=False)
        self.assertIn("Native reports/cache must not overwrite", output)
        for name, content in before.items():
            self.assertEqual((self.root / "cache" / name).read_bytes(), content)

    @requires_reuse
    def test_source_cache_storage_cannot_overwrite_a_native_input(self):
        self.warm()
        self.write("cache/source-v1", "#define ANSWER_OFFSET 1\n")
        self.write("native/inner.h", '#pragma once\n#include "../cache/source-v1"\n')
        before = {name: (self.root / "cache" / name).read_bytes()
                  for name in ("owner-v1", "source-entry-v1", "source-v1")}
        self.assertIn("Native reports/cache must not overwrite", self.compile(success=False))
        for name, content in before.items():
            self.assertEqual((self.root / "cache" / name).read_bytes(), content)

    def test_private_cohorts_survive_later_builds(self):
        _, _, first = self.compile()
        initial = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in first.iterdir()}
        _, _, second = self.compile("--native-adapter-rebuild")
        self.assertEqual(initial, {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in first.iterdir()})
        self.run_cohort(first)
        self.run_cohort(second)

    def test_concurrent_builds_keep_their_own_native_flavor(self):
        self.write("main.wio", '''using cpp::header("fixture.h");
[Native, CppName(Answer)] fn Answer(value: i32) -> i32;
fn Entry() -> i32 { return Answer(0); }
''')
        cohorts = [self.root / "cohorts" / uuid.uuid4().hex for _ in range(2)]
        def launch(index):
            result = subprocess.run(self.arguments(cohorts[index], [f"--backend-arg=-DANSWER_OFFSET={index + 1}"]),
                                    cwd=self.root, env=self.environment, capture_output=True, text=True,
                                    encoding="utf-8", errors="replace", timeout=180)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
            list(pool.map(launch, range(2)))
        for index, cohort in enumerate(cohorts):
            self.run_cohort(cohort, expected=index + 1)


class NativeProjectCache(NativeFixture, unittest.TestCase):
    def setUp(self):
        super().setUp()
        self.write("wio.makewio", '''name = "NativeAdapterCache"
[wio]
entry = "main.wio"
target = "exe"
includeDirs = ["native"]
nativeSources = ["native/fixture.cpp"]
[host]
enabled = false
''')

    def execute(self, *arguments, expected=0):
        result = subprocess.run([str(WIO), *map(str, arguments)], cwd=self.root,
                                env=self.environment, capture_output=True, text=True,
                                encoding="utf-8", errors="replace", timeout=180)
        output = result.stdout + result.stderr
        self.assertEqual(result.returncode, expected, output)
        return output

    def report(self):
        info = json.loads(self.execute("project", "describe", "--project", self.root))
        self.cache = Path(info["vm"]["nativeAdapterCache"])
        self.report_path = Path(info["vm"]["nativeDependencies"])
        return json.loads(self.report_path.read_text(encoding="utf-8"))

    def assert_cohorts_cleaned(self):
        for staging in self.root.rglob(".vnc"):
            self.assertEqual(list(staging.iterdir()), [], "project packaging must release its private cohort")

    @requires_reuse
    def test_project_run_repackages_fresh_bytecode_on_native_hit(self):
        self.execute("project", "run", "--backend", "vm")
        before = self.report()
        self.assertEqual(before["cacheStatus"], "miss", before["incompleteReasons"])
        self.assertTrue((self.cache / "entry-v1").is_file())
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("? 0 : 9", "? 7 : 9"))
        output = self.execute("project", "run", "--backend", "vm", expected=7)
        after = self.report()
        self.assertIn("cache: hit", output)
        self.assertEqual(after["cacheStatus"], "hit")
        self.assertEqual(after["artifactSha256"], before["artifactSha256"])
        self.assert_cohorts_cleaned()

    @requires_reuse
    def test_project_rebuild_and_failure_preserve_owned_cache(self):
        self.execute("project", "build", "--backend", "vm")
        self.report()
        self.execute("project", "build", "--backend", "vm", "--rebuild")
        self.assertEqual(self.report()["cacheStatus"], "miss")
        previous = self.report_path.read_bytes()
        entry = (self.cache / "entry-v1").read_bytes()
        self.write("native/inner.h", "#error deliberate native build failure\n")
        self.execute("project", "build", "--backend", "vm", expected=1)
        self.assertEqual(self.report_path.read_bytes(), previous)
        self.assertEqual((self.cache / "entry-v1").read_bytes(), entry)
        self.assert_cohorts_cleaned()

    def test_project_link_only_compile_option_keeps_one_shot_semantics(self):
        manifest = (self.root / "wio.makewio").read_text(encoding="utf-8")
        self.write("wio.makewio", manifest.replace("[host]", 'linkLibraries = ["-DANSWER_OFFSET=2"]\n[host]'))
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("== 42", "== 43"))
        self.execute("project", "run", "--backend", "vm")
        self.assertEqual(self.report()["cacheStatus"], "bypass")
        self.assert_cohorts_cleaned()

    @unittest.skipUnless(APPLE_TOOLCHAIN, "Apple toolchain policy")
    def test_apple_toolchain_uses_safe_project_fallback(self):
        self.execute("project", "run", "--backend", "vm")
        before = self.report()
        self.assertEqual(before["cacheStatus"], "bypass")
        self.assertIn("apple-toolchain-cache-reuse-pending", before["incompleteReasons"])
        self.assertFalse((self.cache / "entry-v1").exists())
        self.write("main.wio", (self.root / "main.wio").read_text(encoding="utf-8").replace("? 0 : 9", "? 7 : 9"))
        self.execute("project", "run", "--backend", "vm", expected=7)
        self.assertEqual(self.report()["cacheStatus"], "bypass")
        self.assert_cohorts_cleaned()


if __name__ == "__main__":
    unittest.main(argv=[__file__, *TEST_ARGS])
