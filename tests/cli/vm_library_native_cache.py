"""Custom-native shared/static libraries reuse adapters, not stale bytecode."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import unittest

import vm_library_bytecode_first as common


class CustomLibraries(common.StandardLibraries):
    def project_environment(self):
        environment = super().project_environment()
        # Qualify a classified baseline, just like the executable cache gate.
        # setup-python injects LD_LIBRARY_PATH on Linux; production correctly
        # bypasses that unclassified loader override instead of trusting it.
        for name in ("LD_PRELOAD", "LD_LIBRARY_PATH", "DYLD_INSERT_LIBRARIES", "DYLD_LIBRARY_PATH",
                     "CCC_OVERRIDE_OPTIONS", "RC_DEBUG_OPTIONS"):
            environment.pop(name, None)
        return environment

    def check_standard(self, output):
        super().check_standard(output)
        info = json.loads(self.command("describe"))
        report = json.loads(Path(info["vm"]["nativeDependencies"]).read_text(encoding="utf-8"))
        reason = report.get("incompleteReasons", [])
        if sys.platform == "darwin":
            self.assertEqual(report["cacheStatus"], "bypass", reason)
        elif self.phase in (1, 2):
            self.assertEqual(report["cacheStatus"], "hit", reason)
            self.assertEqual(report["artifactSha256"], self.cold_report["artifactSha256"])
            self.assertEqual(report["cacheKey"], self.cold_report["cacheKey"])
            work = report["buildWork"]
            self.assertEqual(work["sourceCacheStatus"], "hit")
            for key in ("cppGenerationInvocations", "objectCompilationInvocations",
                        "linkInvocations", "compileLinkInvocations"):
                self.assertEqual(work[key], 0, key)
        else:
            self.assertEqual(report["cacheStatus"], "miss", reason)
            self.assertGreater(report["buildWork"]["objectCompilationInvocations"], 0)
            self.assertGreater(report["buildWork"]["linkInvocations"], 0)
            if self.phase == 0:
                self.assertGreater(report["buildWork"]["cppGenerationInvocations"], 0)
        if self.phase == 0:
            self.cold_report = report

        self.assertEqual(list(self.build.rglob(".vnc/*")), [], "Private native cohort leaked")
        retained = self.build / "vm-module-project/build/retained-plan.json"
        plan = json.loads(retained.read_text(encoding="utf-8"))
        self.assertEqual(plan["nativeCohort"], "")
        stamps = {}
        for role in ("bytecode", "producer"):
            entry = plan["frozenInputs"][role]
            path = Path(entry["path"])
            self.assertTrue(path.resolve().is_relative_to((retained.parent / "inputs-v1").resolve()))
            self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), entry["sha256"])
            stamps[role] = (str(path), path.stat().st_mtime_ns)
        if self.phase == 0:
            self.cold_stamps = stamps
        elif self.phase == 1 and sys.platform != "darwin":
            self.assertEqual(stamps, self.cold_stamps, "Unchanged retained inputs must preserve mtimes")
        # Prove the persisted CMake plan no longer needs a deleted cohort.
        cache = dict(line.split("=", 1) for line in (retained.parent / "CMakeCache.txt").read_text(
            encoding="utf-8").splitlines() if line and not line.startswith(("#", "//")) and "=" in line)
        # Re-enter the configured view. Reconfiguring via a different physical
        # spelling would deliberately replace GNU's short ASCII build paths.
        configured_source = cache["CMAKE_HOME_DIRECTORY:INTERNAL"]
        configured_build = cache["CMAKE_CACHEFILE_DIR:INTERNAL"]
        result = subprocess.run(["cmake", "-S", configured_source,
                                 "-B", configured_build], env=self.environment,
                                capture_output=True, text=True, timeout=90)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        command = ["cmake", "--build", configured_build, "--config", common.options.config,
                   "--target", "wio_vm_project_ready", "--parallel", "1"]
        result = subprocess.run(command, env=self.environment, capture_output=True, text=True, timeout=90)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        phase = ("cold", "unchanged", "wio-body", "native-header", "native-source")[self.phase]
        print(json.dumps({"kind": self.kind, "phase": phase,
                          "adapterCache": report["cacheStatus"], "work": report["buildWork"]}), flush=True)
        self.phase += 1

    def cache_scenario(self, kind, host_enabled=True):
        self.kind = kind + ("-host" if host_enabled else "-bare")
        self.phase = 0
        # Reuse the existing host/relocation assertions, not another fixture
        # whose SDK and CLI assumptions can drift from the standard path.
        self.scenario(kind, host_enabled=host_enabled, native=True, native_source=True)
        self.assertEqual(self.phase, 3)
        self.write_module(3)
        (self.project / "native/fixture.h").write_text(
            "#pragma once\n#define FIXTURE_OFFSET 1\nint AddOffset(int value, int offset);\n",
            encoding="utf-8")
        self.environment["WIO_TEST_EXPECTED"] = "44"
        self.trace.write_text("", encoding="utf-8")
        operation = "run" if host_enabled else "build"
        arguments = ["--arg", "two words"] if host_enabled else []
        self.check_standard(self.command(operation, "--backend", "vm", *arguments))
        if sys.platform != "darwin":
            info = json.loads(self.command("describe"))
            changed = json.loads(Path(info["vm"]["nativeDependencies"]).read_text(encoding="utf-8"))
            self.assertNotEqual(changed["cacheKey"], self.cold_report["cacheKey"])
        (self.project / "native/fixture.cpp").write_text(
            '#include "fixture.h"\nint AddOffset(int value, int offset) { return value + offset + FIXTURE_OFFSET + 1; }\n',
            encoding="utf-8")
        self.environment["WIO_TEST_EXPECTED"] = "45"
        self.check_standard(self.command(operation, "--backend", "vm", *arguments))
        if kind == "shared" and host_enabled:
            retained = json.loads((self.build / "vm-module-project/build/retained-plan.json").read_text())
            image = Path(retained["module"])
            expected_image = hashlib.sha256(image.read_bytes()).hexdigest()
            helper = self.runtime / "lib/cmake/WioVmRuntime/FreezeWioVmProjectInputs.cmake"
            hidden = helper.with_suffix(".unavailable")
            helper.rename(hidden)
            try:
                output = self.command("build", "--backend", "vm", success=False)
                self.assertIn("Reinstall the matching runtime package", output)
                self.assertEqual(hashlib.sha256(image.read_bytes()).hexdigest(), expected_image)
            finally:
                hidden.rename(helper)

    def test_shared_cache(self):
        self.cache_scenario("shared")

    def test_static_cache(self):
        self.cache_scenario("static")

    def test_shared_without_host_cache(self):
        self.cache_scenario("shared", host_enabled=False)

    def test_static_without_host_cache(self):
        self.cache_scenario("static", host_enabled=False)


if __name__ == "__main__":
    unittest.main(argv=[__file__, *common.test_args],
                  defaultTest=["CustomLibraries.test_shared_cache", "CustomLibraries.test_static_cache",
                               "CustomLibraries.test_shared_without_host_cache",
                               "CustomLibraries.test_static_without_host_cache"])
