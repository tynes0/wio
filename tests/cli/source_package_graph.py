"""Transitive local source packages, exercised by real Wio programs (VM first)."""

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
parser.add_argument("--root", type=Path, required=True)
parser.add_argument("--scratch", type=Path, required=True)
parser.add_argument("--backend", choices=("vm", "native"), default="vm")
options, test_args = parser.parse_known_args()
for name in ("wio", "root", "scratch"):
    setattr(options, name, getattr(options, name).resolve())


class PackageGraph(unittest.TestCase):
    @staticmethod
    def put(file, text):
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(text, encoding="utf-8")
        return file

    @staticmethod
    def dependency_text(dependencies):
        text = ""
        for name, value in sorted(dependencies.items()):
            location, version = value if isinstance(value, tuple) else (value, None)
            text += f'\n[dependencies.{name}]\npath = "{location}"\n'
            if version is not None:
                text += f'version = "{version}"\n'
        return text

    def package(self, directory, name, dependencies=None, version="1.0.0"):
        self.put(directory / "wio.makewio", f'''[package]
name = "{name}"
version = "{version}"
sourceRoot = "src"
entry = "Facade.wio"
''' + self.dependency_text(dependencies or {}))
        if not (directory / "src/Facade.wio").exists():
            self.put(directory / "src/Facade.wio", f"realm {name} {{}}\n")

    def setUp(self):
        options.scratch.mkdir(parents=True, exist_ok=True)
        self.root = Path(tempfile.mkdtemp(prefix=self._testMethodName + "-", dir=options.scratch)).resolve()
        self.assertEqual(self.root.parent, options.scratch)
        self.workspace = self.root / "workspace"
        self.app = self.workspace / "app"
        self.left = self.workspace / "left"
        self.right = self.workspace / "right"
        self.shared = self.workspace / "shared"
        self.package(self.shared, "Shared")
        self.package(self.left, "Left", {"Shared": "../shared"})
        self.package(self.right, "Right", {"Shared": "../shared/wio.makewio"})
        self.put(self.shared / "src/Facade.wio", '''realm Shared
{
    mut counter: i32 = 0;
    fn Next() -> i32 { counter += 1; return counter; }
}
''')
        for directory, name in ((self.left, "Left"), (self.right, "Right")):
            self.put(directory / "src/Facade.wio", f'''use Shared;
realm {name} {{ fn Next() -> i32 {{ return Shared::Next(); }} }}
''')
        self.app_manifest()
        self.put(self.app / "src/main.wio", '''use Left;
use Right;
use std::console as console;
fn Entry() -> i32
{
    console::PrintLine!(Left::Next() * 10 + Right::Next());
    return 0;
}
''')

    def tearDown(self):
        result = self._outcome.result
        failed = any(getattr(test, "test_case", test) is self for test, _ in result.failures + result.errors)
        if failed:
            print("Preserved package graph reproducer:", self.root)
        else:
            self.assertEqual(self.root.parent, options.scratch)
            shutil.rmtree(self.root)

    def app_manifest(self, dependencies=None, own=False):
        source = '''name = "GraphApp"
[wio]
entry = "src/main.wio"
target = "exe"
'''
        if own:
            source += '''[package]
name = "Root"
version = "1.0.0"
sourceRoot = "src"
entry = "main.wio"
'''
        source += self.dependency_text(dependencies if dependencies is not None else
                                       {"Left": "../left", "Right": "../right"})
        self.put(self.app / "wio.makewio", source)

    def execute(self, *args, success=True, cwd=None):
        result = subprocess.run([str(options.wio), *map(str, args)], cwd=cwd or self.app,
                                env=dict(os.environ, WIO_ROOT=str(options.root)), capture_output=True,
                                encoding="utf-8", errors="replace", timeout=240)
        self.assertEqual(result.returncode == 0, success, result.stdout + result.stderr)
        return result

    def snapshot(self):
        return {p.relative_to(self.root).as_posix(): (hashlib.sha256(p.read_bytes()).hexdigest(), p.stat().st_mtime_ns)
                for p in self.root.rglob("*") if p.is_file()}

    def describe(self):
        before = self.snapshot()
        result = self.execute("project", "describe", "--project", self.app)
        self.assertEqual(self.snapshot(), before)
        return json.loads(result.stdout)

    def check(self, success=True, cwd=None, project=None):
        before = self.snapshot()
        result = self.execute("project", "check", "--project", project or self.app, success=success, cwd=cwd)
        self.assertEqual(self.snapshot(), before, "Graph analysis wrote or modified artifacts")
        return result

    def run_program(self, expected="12"):
        result = self.execute("project", "run", "--project", self.app, "--backend", options.backend)
        self.assertEqual(result.stdout.splitlines()[-1], expected, result.stdout + result.stderr)

    def test_diamond_has_one_instance_and_explicit_edges(self):
        graph = self.describe()["sourcePackages"]
        self.assertEqual([p["name"] for p in graph], ["Left", "Right", "Shared"])
        self.assertEqual([p["direct"] for p in graph], [True, True, False])
        self.assertEqual([p["dependencies"] for p in graph], [["Shared"], ["Shared"], []])
        self.check()
        self.run_program()

    def test_project_package_has_the_same_graph_and_visibility(self):
        self.app_manifest(own=True)
        graph = self.describe()["sourcePackages"]
        self.assertEqual([p["name"] for p in graph], ["Root", "Left", "Right", "Shared"])
        self.assertTrue(graph[0]["project"])
        self.check()
        self.run_program()

    def test_undeclared_transitive_import_is_not_a_root_dependency(self):
        source = (self.app / "src/main.wio").read_text(encoding="utf-8")
        self.put(self.app / "src/main.wio", "use Shared;\n" + source)
        result = self.check(success=False)
        self.assertIn("no declared dependency", result.stderr + result.stdout)

    def test_loaded_transitive_symbols_do_not_leak_to_root(self):
        self.put(self.app / "src/main.wio", '''use Left;
use Right;
fn Entry() -> i32 { return Shared::Next(); }
''')
        self.check(success=False)

    def test_explicit_root_dependency_opens_an_existing_diamond_node(self):
        self.app_manifest({"Left": "../left", "Right": "../right", "Shared": "../shared"})
        graph = self.describe()["sourcePackages"]
        self.assertEqual(len(graph), 3)
        self.assertTrue(graph[-1]["direct"])
        self.put(self.app / "src/main.wio", '''use Left;
use Right;
use Shared;
fn Entry() -> i32 { return Shared::Next() - 1; }
''')
        self.check()

    def test_transitive_private_module_stays_private_to_its_owner(self):
        self.put(self.shared / "src/Internal.wio", "realm Shared { fn Hidden() -> i32 { return 9; } }\n")
        source = (self.left / "src/Facade.wio").read_text(encoding="utf-8")
        self.put(self.left / "src/Facade.wio", "use Shared::Internal;\n" + source)
        result = self.check(success=False)
        self.assertIn("internal to package", result.stderr + result.stdout)

    def test_local_module_is_not_stolen_by_an_undeclared_global_package(self):
        self.package(self.left, "Left")
        self.put(self.left / "src/Facade.wio", "use Shared;\nrealm Left { fn Next() -> i32 { return Left::LocalNext(); } }\n")
        self.put(self.left / "src/Shared.wio", "realm Left { fn LocalNext() -> i32 { return 11; } }\n")
        self.check()
        self.run_program("111")

    def test_cycle_reports_the_dependency_chain_without_writing_outputs(self):
        self.package(self.shared, "Shared", {"Left": "../left"})
        result = self.check(success=False)
        output = result.stdout + result.stderr
        self.assertIn("<project> -> Left -> Shared -> Left", output)
        self.assertIn("cycle", output)

    def test_cycle_back_to_the_root_package(self):
        self.app_manifest(own=True)
        self.package(self.shared, "Shared", {"Root": "../app"})
        result = self.check(success=False)
        self.assertIn("Root -> Left -> Shared -> Root", result.stdout + result.stderr)

    def test_missing_transitive_manifest_does_not_walk_into_a_parent(self):
        self.package(self.shared, "Shared", {"Absent": "../missing"})
        result = self.check(success=False)
        self.assertIn("<project> -> Left -> Shared -> Absent", result.stdout + result.stderr)

    def test_ambiguous_transitive_directory_is_not_guessed(self):
        shutil.copyfile(self.shared / "wio.makewio", self.shared / "makewio")
        result = self.check(success=False)
        self.assertIn("Ambiguous project manifests", result.stdout + result.stderr)
        self.assertIn("<project> -> Left -> Shared", result.stdout + result.stderr)

    def test_distinct_names_cannot_own_the_same_canonical_source_root(self):
        twin = self.workspace / "twin"
        self.package(twin, "Twin")
        manifest = (twin / "wio.makewio").read_text(encoding="utf-8")
        self.put(twin / "wio.makewio", manifest.replace('sourceRoot = "src"', 'sourceRoot = "../shared/src"'))
        self.package(self.right, "Right", {"Twin": "../twin"})
        result = self.check(success=False)
        self.assertIn("Duplicate package source root", result.stdout + result.stderr)

    def test_shared_module_has_one_typed_and_lowered_identity(self):
        for mode in ("typed-wir", "lowered-wir"):
            with self.subTest(mode=mode):
                destination = self.root / (mode + ".txt")
                self.execute("file", mode, self.app / "src/main.wio", "--ir-output", destination)
                ir = destination.read_text(encoding="utf-8")
                self.assertEqual(ir.count('source-module "Shared:Facade"'), 1)
                self.assertIn('source-module "Shared:Facade" package="Shared" external=true', ir)

    def test_one_version_per_identity_rejects_conflicting_checkouts(self):
        other = self.workspace / "shared-v2"
        self.package(other, "Shared", version="2.0.0")
        self.package(self.right, "Right", {"Shared": "../shared-v2"})
        result = self.check(success=False)
        output = result.stdout + result.stderr
        self.assertIn("Version conflict", output)
        self.assertIn("1.0.0", output)
        self.assertIn("2.0.0", output)

    def test_same_version_different_checkout_is_still_an_identity_conflict(self):
        other = self.workspace / "shared-copy"
        self.package(other, "Shared")
        self.package(self.right, "Right", {"Shared": "../shared-copy"})
        result = self.check(success=False)
        self.assertIn("Source identity conflict", result.stdout + result.stderr)

    def test_exact_requirement_is_checked_on_a_reused_diamond_node(self):
        self.package(self.left, "Left", {"Shared": ("../shared", "1.0.0")})
        self.package(self.right, "Right", {"Shared": ("../shared", "2.0.0")})
        result = self.check(success=False)
        output = result.stdout + result.stderr
        self.assertIn("Version requirement mismatch", output)
        self.assertIn("<project> -> Right -> Shared", output)

    def test_exact_prerelease_and_build_requirement_is_accepted(self):
        version = "1.0.0-rc.1+build.7"
        self.package(self.shared, "Shared", version=version)
        self.package(self.left, "Left", {"Shared": ("../shared", version)})
        self.package(self.right, "Right", {"Shared": ("../shared", version)})
        self.assertEqual(self.describe()["sourcePackages"][-1]["version"], version)
        self.check()
        self.run_program()

    def test_invalid_requirement_is_not_silently_a_range_or_default(self):
        for version in ("", "^1.0.0", "~1.0", "*", "latest", "bad"):
            with self.subTest(version=version):
                self.package(self.right, "Right", {"Shared": ("../shared", version)})
                result = self.check(success=False)
                self.assertIn("exact SemVer", result.stdout + result.stderr)

    def test_manifest_relative_relocation_and_unrelated_cwd(self):
        moved = self.root / "moved workspace İstanbul"
        self.assertEqual(self.workspace.parent, self.root)
        self.assertEqual(moved.parent, self.root)
        self.workspace.rename(moved)
        self.workspace = moved
        self.app = moved / "app"
        unrelated = self.root / "elsewhere"
        unrelated.mkdir()
        self.check(cwd=unrelated, project="../moved workspace İstanbul/app")
        self.run_program()

    def test_symlink_aliases_deduplicate_the_same_manifest(self):
        alias = self.workspace / "shared-alias"
        try:
            alias.symlink_to(self.shared, target_is_directory=True)
        except OSError as error:
            self.skipTest(f"Directory symlink unavailable: {error}")
        self.package(self.right, "Right", {"Shared": "../shared-alias"})
        self.assertEqual(len(self.describe()["sourcePackages"]), 3)
        self.check()
        self.run_program()

    def test_transitive_edit_with_preserved_mtime_invalidates_warm_output(self):
        self.run_program()
        source = self.shared / "src/Facade.wio"
        stamp = source.stat()
        self.put(source, source.read_text(encoding="utf-8").replace("counter += 1;", "counter += 2;"))
        os.utime(source, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        self.run_program("24")
        self.run_program("24")

    def test_bad_graph_preserves_previous_working_outputs(self):
        self.run_program()
        self.package(self.shared, "Shared", {"Left": "../left"})
        before = self.snapshot()
        self.execute("project", "build", "--project", self.app, "--backend", options.backend, success=False)
        self.assertEqual(self.snapshot(), before)

    def test_deep_graph_is_bounded_without_recursive_host_calls(self):
        for index in range(1024):
            name = f"P{index:04}"
            dependencies = {f"P{index + 1:04}": f"../P{index + 1:04}"} if index < 1023 else {}
            self.package(self.workspace / name, name, dependencies)
        self.app_manifest({"P0000": "../P0000"})
        result = self.execute("project", "describe", "--project", self.app, success=False)
        self.assertIn("1024-node limit", result.stdout + result.stderr)
        self.assertFalse((self.app / ".wio-build").exists())


unittest.main(argv=[__file__, *test_args], verbosity=2)
