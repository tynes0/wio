"""Source-package contracts exercised by Wio programs; VM is the default."""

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
options.wio = options.wio.resolve()
options.root = options.root.resolve()
options.scratch = options.scratch.resolve()


class SourcePackages(unittest.TestCase):
    def setUp(self):
        options.scratch.mkdir(parents=True, exist_ok=True)
        self.root = Path(tempfile.mkdtemp(prefix=self._testMethodName + "-", dir=options.scratch))
        self.app = self.root / "caller space"
        self.alpha = self.root / "alpha=space"
        self.beta = self.root / "beta"
        self.make_package(self.alpha, "AlphaPkg", 17)
        self.make_package(self.beta, "BetaPkg", 25)
        self.put(self.app / "wio/Core.wio", "this must not be imported by a dependency;\n")
        self.put(self.app / "wio/main.wio", '''use AlphaPkg;
use BetaPkg;
use std::console as console;
fn Entry() -> i32
{
    console::PrintLine!($"package-core:${AlphaPkg::Value() + BetaPkg::Value()}");
    return 0;
}
''')
        self.put(self.app / "wio.makewio", '''name = "PackageConsumer"
[wio]
entry = "wio/main.wio"
target = "exe"
sourceRoots = ["wio"]
[build]
config = "Release"
[dependencies.AlphaPkg]
path = "../alpha=space"
[dependencies.BetaPkg]
path = "../beta/wio.makewio"
''')

    def tearDown(self):
        result = self._outcome.result
        failed = any(getattr(test, "test_case", test) is self for test, _ in result.failures + result.errors)
        if failed:
            print("Preserved source-package reproducer:", self.root)
        else:
            shutil.rmtree(self.root)

    @staticmethod
    def put(path, text):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        return path

    def make_package(self, root, name, value):
        self.put(root / "wio.makewio", f'''name = "{name}"
[package]
name = "{name}"
version = "0.1.0-alpha.1+local"
sourceRoot = "sources"
entry = "Facade.wio"
''')
        self.put(root / "sources/Facade.wio", "use Internal::Bridge;\n")
        self.put(root / "sources/Internal/Bridge.wio", f'''use Core;
realm {name}
{{
    fn Value() -> i32
    {{
        return {name}::CoreValue();
    }}
}}
''')
        self.put(root / "sources/Core.wio", f'''realm {name}
{{
    fn CoreValue() -> i32
    {{
        return {value};
    }}
}}
''')

    def run_cli(self, *args, cwd=None, success=True):
        environment = dict(os.environ, WIO_ROOT=str(options.root))
        result = subprocess.run([str(options.wio), *map(str, args)], cwd=cwd or self.app,
                                env=environment, capture_output=True, timeout=240)
        output = (result.stdout + result.stderr).decode("utf-8", errors="replace")
        self.assertEqual(result.returncode == 0, success, output)
        return result, output

    def snapshot(self):
        return {p.relative_to(self.root).as_posix(): (hashlib.sha256(p.read_bytes()).hexdigest(), p.stat().st_mtime_ns)
                for p in self.root.rglob("*") if p.is_file()}

    def check(self, *, success=True):
        before = self.snapshot()
        result = self.run_cli("project", "check", "--project", self.app, success=success)
        self.assertEqual(self.snapshot(), before, "Analysis-only check changed its inputs")
        self.assertFalse((self.app / ".wio-build").exists())
        return result

    def edit(self, path, old, new):
        text = path.read_text(encoding="utf-8")
        self.assertIn(old, text)
        path.write_text(text.replace(old, new), encoding="utf-8")

    def test_describe_exposes_package_identity_without_artifacts(self):
        result, _ = self.run_cli("project", "describe", "--project", self.app, cwd=self.root)
        info = json.loads(result.stdout)
        self.assertEqual([p["name"] for p in info["sourcePackages"]], ["AlphaPkg", "BetaPkg"])
        self.assertEqual(info["sourcePackages"][0]["version"], "0.1.0-alpha.1+local")
        self.assertEqual(Path(info["sourcePackages"][0]["facade"]), (self.alpha / "sources/Facade.wio").resolve())
        self.assertFalse((self.app / ".wio-build").exists())

    def test_check_resolves_identical_local_filenames_in_their_own_packages(self):
        self.check()

    def test_explicit_frontend_bindings_resolve_facades(self):
        arguments = [self.app / "wio/main.wio", "--dry-run", "--module-dir", self.app / "wio"]
        for name, root in [("AlphaPkg", self.alpha), ("BetaPkg", self.beta)]:
            arguments += ["--package-source", f"{name}={root / 'sources'}",
                          "--package-facade", f"{name}={root / 'sources/Facade.wio'}"]
        self.run_cli(*arguments, cwd=self.root)

    def test_file_check_inherits_consumer_package_context(self):
        self.run_cli("file", "check", self.app / "wio/main.wio", cwd=self.root)
        self.assertFalse((self.app / ".wio-build").exists())

    def test_nested_cwd_keeps_manifest_relative_dependencies(self):
        self.run_cli("project", "check", cwd=self.app / "wio")
        self.assertFalse((self.app / ".wio-build").exists())

    def test_package_name_does_not_create_a_realm(self):
        for source in (self.beta / "sources").rglob("*.wio"):
            if "BetaPkg" in source.read_text(encoding="utf-8"):
                self.edit(source, "BetaPkg", "LibraryMath")
        self.edit(self.app / "wio/main.wio", "BetaPkg::Value()", "LibraryMath::Value()")
        self.check()

    def test_unicode_dependency_directory(self):
        renamed = self.root / "beta Istanbul \u0130"
        self.beta.rename(renamed)
        self.edit(self.app / "wio.makewio", "../beta/wio.makewio", "../beta Istanbul \u0130/wio.makewio")
        self.check()

    def test_file_emit_paths_keep_package_context_without_native_builds(self):
        for mode, suffix, option in [("typed-wir", ".typed.wir", "--ir-output"),
                                     ("lowered-wir", ".lowered.wir", "--ir-output"),
                                     ("bytecode", ".wiob", "--bytecode-output")]:
            output = self.root / ("consumer" + suffix)
            _, log = self.run_cli("file", mode, self.app / "wio/main.wio", option, output, cwd=self.root)
            self.assertTrue(output.is_file())
            self.assertNotIn("Generated C++ output:", log)
            self.assertNotIn("Generated backend output:", log)

    def test_package_facade_defaults_to_library_check_entry(self):
        self.run_cli("project", "check", "--project", self.alpha, cwd=self.root)
        self.run_cli("file", "check", self.alpha / "sources/Internal/Bridge.wio", cwd=self.root)
        self.assertFalse((self.alpha / ".wio-build").exists())

    def test_project_run_and_warm_edit(self):
        args = ("project", "run", "--project", self.app, "--backend", options.backend)
        first, _ = self.run_cli(*args, cwd=self.root)
        self.assertEqual(first.stdout, b"package-core:42" + (b"\r\n" if os.name == "nt" else b"\n"))
        core = self.alpha / "sources/Core.wio"
        stamp = core.stat()
        self.edit(core, "return 17;", "return 19;")
        os.utime(core, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        second, _ = self.run_cli(*args, cwd=self.root)
        self.assertEqual(second.stdout, first.stdout.replace(b"42", b"44"))
        third, output = self.run_cli(*args, cwd=self.root)
        self.assertEqual(third.stdout, second.stdout)
        self.assertNotIn("Generated C++ output:", output)

    def test_manifest_edit_switches_facade(self):
        args = ("project", "run", "--project", self.app, "--backend", "vm")
        self.run_cli(*args)
        self.put(self.alpha / "sources/Other.wio", "realm AlphaPkg { fn Value() -> i32 { return 9; } }\n")
        self.edit(self.alpha / "wio.makewio", 'entry = "Facade.wio"', 'entry = "Other.wio"')
        result, _ = self.run_cli(*args)
        self.assertIn(b"package-core:34", result.stdout)

    def test_source_package_output_overlap_is_rejected(self):
        self.run_cli("project", "build", "--project", self.app, "--backend", "vm")
        before = self.snapshot()
        _, output = self.run_cli("project", "package", "--project", self.app, "--backend", "vm", "--no-build",
                                 "--clean", "--output-dir", self.alpha / "sources", success=False)
        self.assertIn("overlaps source package", output)
        self.assertEqual(self.snapshot(), before)

    def test_missing_owned_import_never_falls_through_to_consumer(self):
        (self.alpha / "sources/Core.wio").unlink()
        _, output = self.check(success=False)
        self.assertIn("owning package 'AlphaPkg'", output)
        self.assertIn("global module directories are not searched", output)

    def test_owned_import_never_uses_extra_global_module_directory(self):
        (self.alpha / "sources/Core.wio").unlink()
        _, output = self.run_cli(self.app / "wio/main.wio", "--dry-run",
                                 "--package-source", f"AlphaPkg={self.alpha / 'sources'}",
                                 "--package-facade", f"AlphaPkg={self.alpha / 'sources/Facade.wio'}",
                                 "--module-dir", self.beta / "sources", success=False)
        self.assertIn("owning package 'AlphaPkg'", output)

    def test_missing_dependency_directory_does_not_search_parents(self):
        self.edit(self.app / "wio.makewio", '"../alpha=space"', '"../absent"')
        _, output = self.check(success=False)
        self.assertIn("does not exist", output)

    def test_ambiguous_dependency_manifest_is_rejected(self):
        shutil.copy2(self.alpha / "wio.makewio", self.alpha / "makewio")
        _, output = self.check(success=False)
        self.assertIn("Ambiguous", output)

    def test_invalid_package_metadata_is_rejected(self):
        original = (self.alpha / "wio.makewio").read_text(encoding="utf-8")
        for old, new, expected in [('name = "AlphaPkg"', 'name = "std"', "package.name"),
                                   ('version = "0.1.0-alpha.1+local"', 'version = "not-semver"', "SemVer"),
                                   ('entry = "Facade.wio"', 'entry = "Missing.wio"', "facade"),
                                   ('sourceRoot = "sources"', 'sourceRoot = "absent"', "source root")]:
            with self.subTest(new=new):
                self.put(self.alpha / "wio.makewio", original.replace(old, new))
                _, output = self.check(success=False)
                self.assertIn(expected, output)

    def test_duplicate_manifest_key_is_rejected(self):
        with (self.app / "wio.makewio").open("a", encoding="utf-8") as stream:
            stream.write('path = "../beta"\n')
        _, output = self.check(success=False)
        self.assertIn("Duplicate makewio key", output)

    def test_partial_package_or_missing_dependency_path_is_rejected(self):
        original = (self.alpha / "wio.makewio").read_text(encoding="utf-8")
        for source, expected in [('name = "Partial"\n[package]\nversion = "0.1.0"\n', "package.name"),
                                 (original + '[dependencies.Other]\n', "Missing dependency path")]:
            with self.subTest(source=source):
                self.put(self.alpha / "wio.makewio", source)
                _, output = self.check(success=False)
                self.assertIn(expected, output)

    def test_existing_package_assets_and_files_are_not_source_identity(self):
        legacy = self.root / "legacy"
        self.put(legacy / "main.wio", "fn Entry() -> i32 { return 0; }\n")
        self.put(legacy / "extra.txt", "preserve deployment file\n")
        self.put(legacy / "assets/data.txt", "preserve deployment asset\n")
        self.put(legacy / "wio.makewio", '''name = "Legacy"
[wio]
entry = "main.wio"
target = "exe"
[package]
assets = ["assets"]
files = ["extra.txt"]
''')
        result, _ = self.run_cli("project", "describe", "--project", legacy)
        self.assertEqual(json.loads(result.stdout)["sourcePackages"], [])
        self.run_cli("project", "check", "--project", legacy)
        self.edit(legacy / "wio.makewio", 'assets = ["assets"]\nfiles = ["extra.txt"]\n', "")
        self.run_cli("project", "check", "--project", legacy)

    def test_source_identity_can_coexist_with_own_deployment_settings(self):
        with (self.alpha / "wio.makewio").open("a", encoding="utf-8") as stream:
            stream.write('assets = []\nfiles = []\n')
        self.run_cli("project", "check", "--project", self.alpha)
        self.check()

    def test_facade_escape_is_rejected(self):
        self.put(self.alpha / "outside.wio", "realm AlphaPkg {}\n")
        self.edit(self.alpha / "wio.makewio", 'entry = "Facade.wio"', 'entry = "../outside.wio"')
        _, output = self.check(success=False)
        self.assertIn("escapes", output)

    def test_undeclared_cross_package_import_is_rejected(self):
        self.put(self.alpha / "sources/Facade.wio", "use BetaPkg;\n")
        _, output = self.check(success=False)
        self.assertIn("has no declared dependency", output)

    def test_external_submodule_waits_for_public_boundary_patch(self):
        self.put(self.app / "wio/main.wio", "use AlphaPkg::Core; fn Entry() -> i32 { return 0; }\n")
        _, output = self.check(success=False)
        self.assertIn("Only facade imports", output)

    def test_transitive_and_native_inputs_are_explicitly_not_silently_inherited(self):
        original = (self.alpha / "wio.makewio").read_text(encoding="utf-8")
        for extension, expected in [('[dependencies.Other]\npath = "../beta"\n', "0.20.33"),
                                    ('[wio]\nincludeDirs = ["native/include"]\n', "0.20.34")]:
            with self.subTest(extension=extension):
                self.put(self.alpha / "wio.makewio", original + extension)
                _, output = self.check(success=False)
                self.assertIn(expected, output)

    def test_symlinked_module_cannot_escape_package(self):
        outside = self.put(self.root / "outside/Core.wio", "realm AlphaPkg {}\n")
        (self.alpha / "sources/Core.wio").unlink()
        try:
            (self.alpha / "sources/Core.wio").symlink_to(outside)
        except OSError as error:
            self.skipTest(f"Host does not permit file symlinks: {error}")
        _, output = self.check(success=False)
        self.assertIn("escapes source root", output)


if __name__ == "__main__":
    unittest.main(argv=[__file__, *test_args], verbosity=2)
