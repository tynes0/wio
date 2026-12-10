"""Focused safety tests; no Wio compiler/runtime build is required."""

import contextlib
import hashlib
import importlib.util
import io
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile


ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location("cleanup", ROOT / "tools/workspace_cleanup.py")
cleanup = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(cleanup)


class CleanupSafety(unittest.TestCase):
    def setUp(self):
        self.scratch = tempfile.TemporaryDirectory(prefix="wio-cleanup-safety-")
        self.root = Path(self.scratch.name).resolve()
        self.output = self.root / "build/test.obj"
        self.output.parent.mkdir()
        self.output.write_bytes(b"disposable object")
        self.producer = self.root / "build/test.vcxproj"
        self.producer.write_text("generated build declaration", encoding="utf-8")
        self.source = self.root / "manual.wio"
        self.source.write_text("user code", encoding="utf-8")

    def tearDown(self):
        self.scratch.cleanup()

    def make_plan(self, relative="build/test.obj"):
        path = self.root / relative
        info = path.stat()
        plan = {
            "root": str(self.root), "repositories": [], "policy": {},
            "protected_sha256": {"manual.wio": cleanup.sha256(self.source)},
            "totals": {"files": 1, "bytes": info.st_size},
            "entries": [{"path": relative, "bytes": info.st_size, "allocated": info.st_size,
                         "inode": info.st_ino, "mtime_ns": info.st_mtime_ns,
                         "sha256": cleanup.sha256(path),
                         "proof": {"kind": "cmake-product", "producer": "build/test.vcxproj",
                                   "producer_sha256": cleanup.sha256(self.producer)}}],
        }
        plan["digest"] = cleanup.digest_plan(plan)
        target = self.root / "plan.json"
        cleanup.write_json(target, plan)
        return target, plan

    def run_apply(self, path, digest=None, yes=False, tracked=None):
        with patch.object(cleanup, "tracked_paths", return_value=tracked or set()), contextlib.redirect_stdout(io.StringIO()):
            return cleanup.apply_plan(self.root, path, digest, yes)

    def test_dry_run_never_deletes(self):
        target, plan = self.make_plan()
        self.assertTrue(self.run_apply(target)["dry_run"])
        self.assertTrue(self.output.exists())

    def test_explicit_apply_deletes_only_exact_reviewed_output(self):
        target, plan = self.make_plan()
        result = self.run_apply(target, plan["digest"], True)
        self.assertEqual(result["deleted_files"], 1)
        self.assertFalse(self.output.exists())
        self.assertEqual(self.source.read_text(), "user code")

    def test_wrong_confirmation_rejected(self):
        target, _ = self.make_plan()
        with self.assertRaises(ValueError):
            self.run_apply(target, "wrong", True)
        self.assertTrue(self.output.exists())

    def test_tampered_plan_is_rejected(self):
        target, plan = self.make_plan()
        plan["entries"][0]["bytes"] += 1
        cleanup.write_json(target, plan)
        with self.assertRaises(ValueError):
            self.run_apply(target, plan["digest"], True)

    def test_changed_build_recipe_aborts(self):
        target, plan = self.make_plan()
        self.producer.write_text("new recipe")
        with self.assertRaises(ValueError):
            self.run_apply(target, plan["digest"], True)
        self.assertTrue(self.output.exists())

    def test_new_hardlink_is_not_deleted(self):
        target, plan = self.make_plan()
        try:
            os.link(self.output, self.root / "manual-copy.obj")
        except OSError:
            self.skipTest("Hardlinks unavailable")
        result = self.run_apply(target, plan["digest"], True)
        self.assertEqual(result["deleted_files"], 0)
        self.assertTrue(self.output.exists())

    def test_archive_backed_source_copy_requires_approval_and_retains_archive(self):
        package = self.root / "build/dist"
        (package / "std").mkdir(parents=True)
        (package / "bin").mkdir()
        (package / "bin/wio.exe").write_bytes(b"staged marker")
        source = package / "std/test.wio"
        source.write_bytes(b"archived source copy")
        archive_path = self.root / "retained.zip"
        with zipfile.ZipFile(archive_path, "w") as archive:
            archive.write(source, "wio-test/std/test.wio")
        target, plan = self.make_plan("build/dist/std/test.wio")
        plan["entries"][0]["proof"] = {
            "kind": "archive-copy", "archive": "retained.zip", "member": "wio-test/std/test.wio",
            "archive_sha256": cleanup.sha256(archive_path), "package_root": "build/dist",
        }
        plan["policy"] = {"archive_copies_approved": False}
        plan["digest"] = cleanup.digest_plan(plan)
        cleanup.write_json(target, plan)
        with self.assertRaises(ValueError):
            self.run_apply(target, plan["digest"], True)
        plan["policy"]["archive_copies_approved"] = True
        plan["digest"] = cleanup.digest_plan(plan)
        cleanup.write_json(target, plan)
        self.assertEqual(self.run_apply(target, plan["digest"], True)["deleted_files"], 1)
        self.assertTrue(archive_path.exists())
        with zipfile.ZipFile(archive_path) as archive:
            self.assertEqual(archive.read("wio-test/std/test.wio"), b"archived source copy")

    def test_tracked_binary_is_never_deleted(self):
        target, plan = self.make_plan()
        with self.assertRaises(ValueError):
            self.run_apply(target, plan["digest"], True, {cleanup.key(self.output)})
        self.assertTrue(self.output.exists())

    def test_source_extension_cannot_be_forged_as_build_output(self):
        target, plan = self.make_plan("manual.wio")
        with self.assertRaises(ValueError):
            self.run_apply(target, plan["digest"], True)
        self.assertTrue(self.source.exists())

    def test_changed_file_is_skipped(self):
        target, plan = self.make_plan()
        self.output.write_bytes(b"new user data")
        result = self.run_apply(target, plan["digest"], True)
        self.assertEqual(result["deleted_files"], 0)
        self.assertEqual(len(result["skipped"]), 1)
        self.assertEqual(self.output.read_bytes(), b"new user data")

    def test_changed_protected_source_aborts_before_delete(self):
        target, plan = self.make_plan()
        self.source.write_text("new manual edit")
        with self.assertRaises(ValueError):
            self.run_apply(target, plan["digest"], True)
        self.assertTrue(self.output.exists())

    def test_parent_escape_and_git_metadata_are_rejected(self):
        with self.assertRaises(ValueError):
            cleanup.checked_path(self.root, "../outside")
        with self.assertRaises(ValueError):
            cleanup.checked_path(self.root, ".git/objects/anything")

    def test_directory_symlink_is_not_followed(self):
        link = self.root / "build/redirect"
        try:
            link.symlink_to(self.root, target_is_directory=True)
        except OSError:
            self.skipTest("Symlink privilege unavailable")
        with self.assertRaises(ValueError):
            cleanup.checked_path(self.root, "build/redirect/manual.wio")

    def test_history_and_primary_dependencies_are_protected(self):
        for path in ("build/n03-before/program.exe", "build/mandelbrot-audit/run.exe",
                     "libs/vendor/tool.exe", "docs/evidence/data.json", "playground/mandelbrot.ppm",
                     "build/release/artifacts/packages-019-final/bin/wio.exe"):
            self.assertTrue(cleanup.fixed_keep(path), path)

    def test_empty_pruning_only_removes_deleted_output_parents(self):
        nested = self.root / "build/generated-cache/result.obj"
        nested.parent.mkdir()
        nested.write_bytes(b"generated")
        manual = self.root / "build/manual-empty"
        manual.mkdir()
        target, plan = self.make_plan("build/generated-cache/result.obj")
        self.run_apply(target, plan["digest"], True)
        with contextlib.redirect_stdout(io.StringIO()):
            cleanup.prune_empty(self.root, target, plan["digest"], False)
        self.assertTrue(nested.parent.exists())
        with contextlib.redirect_stdout(io.StringIO()):
            cleanup.prune_empty(self.root, target, plan["digest"], True)
        self.assertFalse(nested.parent.exists())
        self.assertTrue(manual.exists())
        self.assertTrue(self.root.exists())

    def test_benchmark_manifest_protects_nonstandard_session_name(self):
        session = self.root / "build/custom-session"
        session.mkdir()
        (session / "manifest.json").write_text('{"repetitions": 1000, "cases": []}')
        inventory = [{"path": "build/custom-session/manifest.json"}]
        self.assertIn("build/custom-session", cleanup.benchmark_bundles(self.root, inventory))

    def test_retired_core_outputs_have_provenance_but_active_nested_build_stays_protected(self):
        (self.root / "CMakeLists.txt").write_text("# retained source\n")
        (self.root / "build/CMakeCache.txt").write_text(f"CMAKE_HOME_DIRECTORY:INTERNAL={self.root}\n")
        inventory, caches = [], []
        for name in ("build", "build/current"):
            build = self.root / name
            build.mkdir(exist_ok=True)
            (build / "CMakeCache.txt").write_text(f"CMAKE_HOME_DIRECTORY:INTERNAL={self.root}\n")
            project = build / "wio_compiler.vcxproj"
            project.write_text("<Project><PropertyGroup>"
                               f"<OutDir>{build}</OutDir><IntDir>objects</IntDir>"
                               "<TargetName>wio_compiler</TargetName><TargetExt>.lib</TargetExt>"
                               "</PropertyGroup></Project>")
            inventory.append({"path": project.relative_to(self.root).as_posix()})
            caches.append({"path": f"{name}/CMakeCache.txt", "CMAKE_HOME_DIRECTORY": str(self.root)})
        retired = cleanup.retired_builds(self.root, ["build"])
        products, _, core, core_dirs = cleanup.cmake_products(self.root, inventory, {"cmake_caches": caches}, retired)
        self.assertIn(cleanup.key(self.root / "build/wio_compiler.lib"), products)
        self.assertNotIn(cleanup.key(self.root / "build/wio_compiler.lib"), core)
        self.assertIn(cleanup.key(self.root / "build/current/wio_compiler.lib"), core)
        self.assertEqual(core_dirs, [self.root / "build/current/objects"])

    def test_retiring_unknown_directory_or_repository_is_rejected(self):
        for name in (".", "build", "../outside"):
            with self.subTest(name=name), self.assertRaises((ValueError, FileNotFoundError)):
                cleanup.retired_builds(self.root, [name])

    def test_makefile_manifest_owns_only_literal_compiled_outputs(self):
        (self.root / "CMakeLists.txt").write_text("# retained source\n")
        build = self.root / "build/current"
        producer = build / "compiler/CMakeFiles/wio_sema.dir/cmake_clean.cmake"
        producer.parent.mkdir(parents=True)
        producer.write_text('file(REMOVE_RECURSE\n'
                            '  "CMakeFiles/wio_sema.dir/sema.cpp.obj"\n'
                            '  "libwio_sema.a"\n'
                            '  "manual.wio"\n'
                            '  "../../../manual.exe"\n'
                            '  "${UNTRUSTED}.dll"\n)\n')
        (build / "CMakeCache.txt").write_text(f"CMAKE_HOME_DIRECTORY:INTERNAL={self.root}\n")
        inventory = [{"path": producer.relative_to(self.root).as_posix()}]
        summary = {"cmake_caches": [{"path": "build/current/CMakeCache.txt",
                                    "CMAKE_HOME_DIRECTORY": str(self.root)}]}
        products, _, active, _ = cleanup.cmake_products(self.root, inventory, summary)
        expected = {cleanup.key(producer.parent / "sema.cpp.obj"),
                    cleanup.key(build / "compiler/libwio_sema.a")}
        self.assertEqual(set(products), expected)
        self.assertEqual(active, expected)
        retired = cleanup.retired_builds(self.root, ["build/current"])
        products, _, active, _ = cleanup.cmake_products(self.root, inventory, summary, retired)
        self.assertEqual(set(products), expected)
        self.assertFalse(active)

    def test_review_prefix_only_narrows_candidates(self):
        target, plan = self.make_plan()
        inventory_dir = self.root / "inventory"
        inventory_dir.mkdir()
        (self.root / "artifacts").mkdir()
        cleanup.write_json(inventory_dir / "inventory.json", [{"path": "build/test.obj"}])
        cleanup.write_json(inventory_dir / "summary.json", {"cmake_caches": []})
        with contextlib.redirect_stdout(io.StringIO()):
            cleanup.review_plan(self.root, target, inventory_dir, ["artifacts"])
        reviewed = json.loads(target.with_name("plan.reviewed.json").read_text())
        self.assertFalse(reviewed["entries"])
        self.assertEqual(reviewed["review_only_prefixes"], ["artifacts/"])
        self.assertTrue(self.output.exists())
        with self.assertRaises(ValueError):
            cleanup.review_plan(self.root, target, inventory_dir, ["../outside"])


if __name__ == "__main__":
    unittest.main()
