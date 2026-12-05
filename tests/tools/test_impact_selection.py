"""Selection, provenance and real CTest execution regressions; no Wio build."""

import copy
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools/testing/impact.py"
SPEC = importlib.util.spec_from_file_location("wio_impact", TOOL)
IMPACT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(IMPACT)
POLICY = json.loads(IMPACT.POLICY.read_text(encoding="utf-8"))


def test_record(name, *labels, arguments=None):
    return {"index": 1, "name": name, "labels": list(labels), "command": arguments or []}


class SelectionTests(unittest.TestCase):
    def setUp(self):
        self.tests = [
            test_record("front", "scope:language"),
            test_record("cpp", "native"),
            test_record("vm", "vm"),
            test_record("self", "test-selection"),
            test_record("docs", "reference"),
            test_record("wio_sdk_version_contract", "scope:sdk"),
        ]

    def select(self, path, **options):
        return IMPACT.select(POLICY, self.tests, [{"path": path, **options}], "patch")

    def test_policy_is_valid(self):
        IMPACT.validate_policy(POLICY)

    def test_product_version_metadata_is_coherent(self):
        version = json.loads((ROOT / "release-manifest.json").read_text(encoding="utf-8"))
        self.assertTrue(all(value == version["version"] for value in version["components"].values()))
        self.assertIn("VERSION " + version["version"], (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"))
        self.assertIn(
            'WIO_SDK_VERSION_STRING "' + version["version"] + '"',
            (ROOT / "sdk/include/wio_version.h").read_text(encoding="utf-8"),
        )

    def test_major_minor_transition_cannot_use_patch_policy(self):
        for old, new, expected in (
            ("0.20.10", "0.20.11", "patch"),
            ("0.20.11", "0.21.0", "minor"),
            ("0.26.4", "1.0.0", "minor"),
        ):
            with patch.object(
                IMPACT, "revision_text", side_effect=[json.dumps({"version": old}), json.dumps({"version": new})]
            ):
                self.assertEqual(IMPACT.effective_policy(ROOT, "before", "after", "patch"), expected)

    def test_transitive_frontend_consumers_include_both_backends(self):
        plan = self.select("compiler/src/wio_compiler/lexer/lexer.cpp")
        self.assertEqual(plan["directAreas"], ["frontend"])
        self.assertTrue({"typed", "lowered", "cpp", "bytecode", "vm", "cli"} <= set(plan["affectedAreas"]))
        self.assertTrue({"front", "cpp", "vm"} <= {item["name"] for item in plan["selected"]})

    def test_reusable_frontend_files_and_registration_keep_impact_coverage(self):
        tests = [*self.tests, test_record("frontend-api", "frontend")]
        for path in ("compiler/Frontend.cmake", "compiler/src/wio_compiler/sema/type.cpp",
                     "compiler/include/wio/frontend/session.h", "tests/frontend_api_test.cpp",
                     "tests/projects/frontend_consumer/CMakeLists.txt"):
            with self.subTest(path=path):
                plan = IMPACT.select(POLICY, tests, [{"path": path}], "patch")
                self.assertEqual(plan["directAreas"], ["frontend"])
                self.assertTrue({"frontend-api", "cpp", "vm"} <= {row["name"] for row in plan["selected"]})
        self.assertIn("scope:compiler", POLICY["registrationLabels"]["compiler/Frontend.cmake"])

    def test_pipeline_stage_and_driver_files_keep_transitive_coverage(self):
        for path in ("compiler/Pipeline.cmake", "compiler/Driver.cmake",
                     "compiler/include/wio/pipeline/compiler_pipeline.h",
                     "compiler/src/wio_compiler/driver/native_compiler.cpp",
                     "tests/cli/pipeline_boundaries.py"):
            with self.subTest(path=path):
                plan = self.select(path)
                self.assertEqual(plan["directAreas"], ["pipeline"])
                self.assertTrue({"typed", "lowered", "cpp", "bytecode", "vm", "cli"} <= set(plan["affectedAreas"]))

    def test_shared_sdk_runtime_and_std_reach_native_vm_and_cli(self):
        for path in ("runtime/src/std_string.cpp", "sdk/include/wio_module_api.h", "std/filesystem.wio"):
            with self.subTest(path=path):
                self.assertTrue({"cpp", "vm", "cli"} <= set(self.select(path)["affectedAreas"]))

    def test_tooling_change_does_not_select_unrelated_compiler_tests(self):
        self.assertEqual([item["name"] for item in self.select("tools/testing/impact.py")["selected"]], ["self"])

    def test_docs_select_only_reference(self):
        self.assertEqual([item["name"] for item in self.select("docs/en/types.md")["selected"]], ["docs"])

    def test_hash_rule_precedes_generic_runtime(self):
        self.assertEqual(IMPACT.classify(POLICY, "runtime/src/std_hash.cpp"), "hash")
        self.assertEqual(IMPACT.classify(POLICY, "runtime/include/detail/sha256_state.h"), "hash")

    def test_native_cache_rule_precedes_generic_codegen(self):
        self.assertEqual(
            IMPACT.classify(POLICY, "compiler/src/wio_compiler/codegen/native_dependency_snapshot.cpp"), "native-cache"
        )

    def test_nonversion_abi_changes_are_not_metadata(self):
        self.assertEqual(IMPACT.classify(POLICY, "release-manifest.json"), "sdk")
        self.assertEqual(IMPACT.classify(POLICY, "sdk/include/wio_version.h"), "sdk")
        before = '{"version":"0.20.10","components":{"sdk":"0.20.10"},"moduleAbiDescriptorVersion":11}'
        after = before.replace("11", "12")
        self.assertFalse(IMPACT.metadata_only("release-manifest.json", before, after))

    def test_version_bump_is_narrow_content_aware_exception(self):
        self.assertTrue(
            IMPACT.metadata_only(
                "CMakeLists.txt", "project(x\n    VERSION 0.20.10\n)", "project(x\n    VERSION 0.20.11\n)"
            )
        )
        self.assertFalse(IMPACT.metadata_only("CMakeLists.txt", "VERSION 0.20.10\n", "VERSION 0.20.11\nadd_x()\n"))

    def test_registration_only_exception_cannot_hide_other_changes(self):
        before = "find_package(Python3 COMPONENTS Interpreter QUIET)\n"
        after = before + 'include("${CMAKE_SOURCE_DIR}/tests/cmake/ImpactTests.cmake")\n'
        self.assertTrue(IMPACT.selection_registration_only("tests/cmake/CliTests.cmake", before, after))
        self.assertFalse(IMPACT.selection_registration_only("tests/cmake/CliTests.cmake", before, after + "add_x()\n"))

    def test_unknown_path_is_full_selection_needing_review(self):
        plan = self.select("unmapped/behavior.cpp")
        self.assertTrue(plan["requiresReview"])
        self.assertEqual(len(plan["selected"]), len(self.tests))
        self.assertEqual(plan["unknownPaths"], ["unmapped/behavior.cpp"])

    def test_budget_never_truncates_required_tests(self):
        policy = copy.deepcopy(POLICY)
        policy["broadPatchBudget"] = 1
        plan = IMPACT.select(policy, self.tests, [{"path": "compiler/src/wio_compiler/lexer/lexer.cpp"}], "patch")
        self.assertGreater(len(plan["selected"]), 1)
        self.assertTrue(plan["requiresReview"])

    def test_minor_is_always_full_suite(self):
        plan = IMPACT.select(POLICY, self.tests, [{"path": "docs/en/types.md"}], "minor")
        self.assertEqual(len(plan["selected"]), len(self.tests))
        self.assertFalse(plan["requiresReview"])

    def test_uncovered_area_needs_review(self):
        plan = IMPACT.select(POLICY, [], [{"path": "tools/testing/impact.py"}], "patch")
        self.assertTrue(plan["requiresReview"])
        self.assertEqual(plan["uncoveredAreas"], ["selection"])

    def test_changed_fixture_uses_configured_command(self):
        fixture = test_record("fixture", arguments=["wio", "F:/repo/tests/one.wio"])
        plan = IMPACT.select(POLICY, [fixture], [{"path": "tests/one.wio"}], "patch")
        self.assertEqual(plan["selected"][0]["reasons"], ["changed-test-input:tests/one.wio"])
        self.assertEqual(plan["unknownPaths"], [])

    def test_cycle_is_rejected(self):
        policy = copy.deepcopy(POLICY)
        policy["areas"]["vm"]["consumers"] = ["frontend"]
        with self.assertRaisesRegex(ValueError, "cycle"):
            IMPACT.validate_policy(policy)

    def test_unknown_consumer_is_rejected(self):
        policy = copy.deepcopy(POLICY)
        policy["areas"]["vm"]["consumers"] = ["missing"]
        with self.assertRaisesRegex(ValueError, "Unknown consumer"):
            IMPACT.validate_policy(policy)

    def test_malformed_selector_is_rejected(self):
        policy = copy.deepcopy(POLICY)
        policy["areas"]["vm"]["selectors"] = [{"any": "vm"}]
        with self.assertRaises(ValueError):
            IMPACT.validate_policy(policy)

    def test_unsafe_paths_are_rejected(self):
        for path in ("../file", "F:/repo/file", "/file", "x/../../file", ""):
            with self.subTest(path=path), self.assertRaises(ValueError):
                IMPACT.safe_path(path)

    def test_mapping_priority_is_part_of_its_fingerprint(self):
        reordered = copy.deepcopy(POLICY)
        reordered["areas"] = dict(reversed(list(reordered["areas"].items())))
        self.assertNotEqual(IMPACT.mapping_digest(POLICY), IMPACT.mapping_digest(reordered))

    def test_arbitrary_sdk_macro_body_is_not_version_metadata(self):
        self.assertFalse(
            IMPACT.metadata_only(
                "sdk/include/wio_version.h",
                '#define WIO_SDK_VERSION_STRING "0.20.10"',
                "#define WIO_SDK_VERSION_STRING Evil()",
            )
        )

    def test_fixture_setup_cleanup_and_order_dependencies_are_explicit(self):
        tests = [test_record("use", "test-selection"), test_record("setup"), test_record("cleanup"), test_record("dep")]
        tests[0]["properties"] = {"FIXTURES_REQUIRED": ["db"], "DEPENDS": ["dep"]}
        tests[1]["properties"] = {"FIXTURES_SETUP": ["db"]}
        tests[2]["properties"] = {"FIXTURES_CLEANUP": ["db"]}
        plan = IMPACT.select(POLICY, tests, [{"path": "tools/testing/impact.py"}], "patch")
        self.assertEqual({item["name"] for item in plan["selected"]}, {"use", "setup", "cleanup", "dep"})

    def test_missing_order_dependency_requires_review(self):
        test = test_record("use", "test-selection")
        test["properties"] = {"DEPENDS": ["missing"]}
        plan = IMPACT.select(POLICY, [test], [{"path": "tools/testing/impact.py"}], "patch")
        self.assertTrue(plan["requiresReview"])
        self.assertEqual(plan["missingDependencies"], ["missing"])

    def test_configured_environment_values_are_not_published(self):
        inventory = {"tests": [{"name": "test", "properties": [{"name": "ENVIRONMENT", "value": ["SECRET=hidden"]}]}]}
        output = IMPACT.catalog(inventory, ROOT, POLICY)
        self.assertNotIn("hidden", json.dumps(output))
        self.assertEqual(output[0]["properties"]["ENVIRONMENT"]["keys"], ["SECRET"])

    def test_rename_paths_and_unicode_remain_explicit(self):
        self.assertEqual(IMPACT.safe_path("tests\\Türkçe file.wio"), "tests/Türkçe file.wio")
        with patch.object(IMPACT, "git", return_value=b"R100\0old.wio\0new.wio\0"):
            self.assertEqual(
                IMPACT.changes(ROOT, "before", "after"),
                [{"status": "R", "path": "old.wio"}, {"status": "R", "path": "new.wio"}],
            )

    def test_label_derivation_retains_actual_ctest_labels(self):
        inventory = {
            "tests": [{"name": "typed", "backtrace": 0, "properties": [{"name": "LABELS", "value": ["freeze"]}]}],
            "backtraceGraph": {"nodes": [{"file": 0}], "files": [str(ROOT / "compiler/CMakeLists.txt")]},
        }
        test = IMPACT.catalog(inventory, ROOT, POLICY)[0]
        self.assertEqual(test["ctestLabels"], ["freeze"])
        self.assertIn("scope:compiler", test["labels"])


class EvidenceTests(unittest.TestCase):
    def setUp(self):
        self.context = {"platform": "test-platform", "config": "Release"}
        self.fingerprints = {"test": {"sha256": "digest", "reusable": True}}
        self.evidence = {
            "schemaVersion": 1,
            "kind": "wio-test-evidence",
            "executionInputsStable": True,
            "testedCommit": "a" * 40,
            "context": self.context,
            "results": [{"name": "test", "status": "passed", "fingerprint": "digest"}],
        }

    def reuse(self, evidence=None, ancestor=True):
        return IMPACT.reusable_tests(
            [evidence or self.evidence], [test_record("test")], self.fingerprints, self.context, lambda commit: ancestor
        )[0]

    def test_passed_ancestor_identical_inputs_are_separately_reused(self):
        reused = self.reuse()["test"]
        self.assertEqual(reused["status"], "reused")
        self.assertEqual(reused["testedCommit"], "a" * 40)

    def test_failed_skipped_and_not_observed_are_never_reused(self):
        for status in ("failed", "skipped", "not-observed", "reused"):
            evidence = copy.deepcopy(self.evidence)
            evidence["results"][0]["status"] = status
            self.assertEqual(self.reuse(evidence), {})

    def test_nonancestor_evidence_is_rejected(self):
        self.assertEqual(self.reuse(ancestor=False), {})

    def test_platform_and_config_mismatch_are_rejected(self):
        for key, value in (("platform", "other"), ("config", "Debug")):
            evidence = copy.deepcopy(self.evidence)
            evidence["context"][key] = value
            self.assertEqual(self.reuse(evidence), {})

    def test_changed_fingerprint_and_missing_binary_are_rejected(self):
        self.fingerprints["test"]["sha256"] = "new"
        self.assertEqual(self.reuse(), {})
        self.fingerprints["test"] = {"sha256": "digest", "reusable": False}
        self.assertEqual(self.reuse(), {})

    def test_execution_context_survives_json_round_trip_with_toolchain_inputs(self):
        with tempfile.TemporaryDirectory(prefix="impact-context-") as directory:
            build = Path(directory)
            tool = build / "compiler.bin"
            tool.write_bytes(b"fixture compiler identity")
            (build / "CMakeCache.txt").write_text("CMAKE_MAKE_PROGRAM:FILEPATH=" + str(tool) + "\n", encoding="utf-8")
            context = IMPACT.execution_context(build, "Release")
            self.assertTrue(context["tools"])
            self.assertEqual(context, json.loads(json.dumps(context)))


@unittest.skipUnless(
    shutil.which("cmake") and shutil.which("ctest") and shutil.which("git"), "CMake/CTest/Git required"
)
class CTestIntegrationTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="wio-impact-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name).resolve()
        self.build = self.root / "build"
        self.invoke(["git", "init", "-q"])
        self.invoke(["git", "config", "user.name", "Impact Fixture"])
        self.invoke(["git", "config", "user.email", "fixture@example.invalid"])
        (self.root / ".gitignore").write_text("build/\n", encoding="utf-8")
        (self.root / "CMakeLists.txt").write_text(
            """cmake_minimum_required(VERSION 3.21)
project(ImpactFixture NONE)
enable_testing()
add_test(NAME fresh COMMAND "${CMAKE_COMMAND}" -E echo fresh)
set_tests_properties(fresh PROPERTIES LABELS affected)
add_test(NAME other COMMAND "${CMAKE_COMMAND}" -E false)
set_tests_properties(other PROPERTIES LABELS unrelated)
""",
            encoding="utf-8",
        )
        self.mapping = self.root / "policy.json"
        self.mapping.write_text(
            json.dumps(
                {
                    "schemaVersion": 1,
                    "broadPatchBudget": 100,
                    "areas": {
                        "selection": {
                            "paths": ["change.txt", "CMakeLists.txt"],
                            "consumers": [],
                            "selectors": [{"any": ["affected"]}],
                        },
                        "reference": {"paths": ["docs/**"], "consumers": [], "selectors": [{"any": ["unrelated"]}]},
                    },
                }
            ),
            encoding="utf-8",
        )
        (self.root / "change.txt").write_text("before", encoding="utf-8")
        self.commit("before")
        self.base = self.invoke(["git", "rev-parse", "HEAD"]).stdout.strip()
        (self.root / "change.txt").write_text("after", encoding="utf-8")
        self.commit("after")
        self.invoke(["cmake", "-S", ".", "-B", "build"])

    def invoke(self, args, expected=0, environment=None):
        result = subprocess.run(
            list(map(str, args)),
            cwd=self.root,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            env=environment,
            timeout=45,
        )
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)
        return result

    def commit(self, message):
        self.invoke(["git", "add", "."])
        self.invoke(["git", "commit", "-qm", message])

    def plan(self, *extra, base=None, expected=0):
        return self.invoke(
            [
                sys.executable,
                TOOL,
                "plan",
                "--root",
                self.root,
                "--build",
                self.build,
                "--mapping",
                self.mapping,
                "--base",
                base or self.base,
                "--output",
                self.build / "plan.json",
                *extra,
            ],
            expected=expected,
        )

    def run_plan(self, expected=0, environment=None, output="evidence.json"):
        return self.invoke(
            [
                sys.executable,
                TOOL,
                "run",
                "--plan",
                self.build / "plan.json",
                "--mapping",
                self.mapping,
                "--output",
                self.build / output,
            ],
            expected=expected,
            environment=environment,
        )

    def test_real_ctest_executes_exact_numeric_selection_and_emits_fresh_evidence(self):
        self.plan()
        self.run_plan()
        evidence = json.loads((self.build / "evidence.json").read_text())
        self.assertEqual([(item["name"], item["status"]) for item in evidence["results"]], [("fresh", "passed")])
        self.assertEqual(evidence["notRun"], ["other"])

    def test_unchanged_ancestor_evidence_is_reused_not_freshly_passed(self):
        self.plan()
        self.run_plan()
        previous = self.invoke(["git", "rev-parse", "HEAD"]).stdout.strip()
        self.invoke(["git", "commit", "--allow-empty", "-qm", "no execution-input change"])
        self.plan("--evidence", self.build / "evidence.json", base=previous)
        self.run_plan(output="reused.json")
        evidence = json.loads((self.build / "reused.json").read_text())
        self.assertEqual(evidence["results"], [])
        self.assertEqual(evidence["reused"][0]["status"], "reused")
        self.assertEqual(evidence["reused"][0]["testedCommit"], previous)

    def test_stale_inventory_is_rejected_before_running(self):
        self.plan()
        (self.build / "CTestTestfile.cmake").write_text("", encoding="utf-8")
        result = self.run_plan(expected=1)
        self.assertIn("inventory changed", result.stderr)

    def test_changed_environment_is_rejected(self):
        self.plan()
        environment = os.environ.copy()
        environment["WIO_IMPACT_CHANGED_INPUT"] = "changed"
        result = self.run_plan(expected=1, environment=environment)
        self.assertIn("context/environment changed", result.stderr)

    def test_tracked_report_destination_is_protected(self):
        result = self.invoke(
            [
                sys.executable,
                TOOL,
                "plan",
                "--root",
                self.root,
                "--build",
                self.build,
                "--mapping",
                self.mapping,
                "--base",
                self.base,
                "--output",
                self.root / "CMakeLists.txt",
            ],
            expected=1,
        )
        self.assertIn("overwrite a tracked file", result.stderr)

    def test_modified_selection_plan_is_rejected(self):
        self.plan()
        path = self.build / "plan.json"
        plan = json.loads(path.read_text())
        plan["selected"] = []
        path.write_text(json.dumps(plan), encoding="utf-8")
        self.assertIn("plan was modified", self.run_plan(expected=1).stderr)

    def test_rename_selection_includes_old_and_new_paths(self):
        self.invoke(["git", "mv", "change.txt", "renamed.txt"])
        self.commit("rename")
        current = self.invoke(["git", "rev-parse", "HEAD"]).stdout.strip()
        changed = IMPACT.changes(self.root, self.base, current)
        self.assertEqual({item["path"] for item in changed}, {"change.txt", "renamed.txt"})

    def test_dirty_source_is_not_silently_ignored(self):
        (self.root / "untracked-source.cpp").write_text("int changed;", encoding="utf-8")
        self.assertIn("clean source worktree", self.plan(expected=1).stderr)

    def change_fresh_command(self, command):
        path = self.root / "CMakeLists.txt"
        path.write_text(path.read_text().replace('"${CMAKE_COMMAND}" -E echo fresh', command), encoding="utf-8")
        self.commit("change test command")
        self.invoke(["cmake", "-S", ".", "-B", "build"])

    def test_failed_ctest_result_is_not_a_pass(self):
        self.change_fresh_command('"${CMAKE_COMMAND}" -E false')
        self.plan()
        self.run_plan(expected=8)
        evidence = json.loads((self.build / "evidence.json").read_text())
        self.assertEqual(evidence["results"][0]["status"], "failed")

    def test_test_that_changes_source_cannot_produce_reusable_pass(self):
        self.change_fresh_command('"${CMAKE_COMMAND}" -E touch "${CMAKE_SOURCE_DIR}/changed-by-test"')
        self.plan()
        self.run_plan(expected=1)
        evidence = json.loads((self.build / "evidence.json").read_text())
        self.assertFalse(evidence["executionInputsStable"])
        self.assertEqual(evidence["results"][0]["status"], "invalidated-inputs-changed-during-run")


if __name__ == "__main__":
    unittest.main()
