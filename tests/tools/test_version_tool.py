"""Run the real Wio version manager; Python owns only fixtures/assertions."""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TOOL: Path
SCRATCH: Path
REGISTRY = ROOT / "tools/wio-version/targets.json"


def render(template, version="0.20.14"):
    core, _, suffix = version.partition("-")
    core = core.split("+")[0]
    major, minor, patch = core.split(".")
    prerelease = suffix.split("+")[0]
    fields = {
        "version": version, "core": core, "major": major, "minor": minor,
        "patch": patch, "series": f"{major}.{minor}",
        "prereleaseCpp": json.dumps(prerelease) if prerelease else "{}",
        "channel": "prerelease" if prerelease else "stable",
    }
    for key, value in fields.items():
        template = template.replace("{" + key + "}", value)
    return template


class VersionToolTests(unittest.TestCase):
    def setUp(self):
        SCRATCH.mkdir(parents=True, exist_ok=True)
        self.temp = tempfile.TemporaryDirectory(prefix="wio-version-test-", dir=SCRATCH)
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name)
        self.core = self.base / "core"
        self.vscode = self.base / "vscode"
        self.web = self.base / "web"
        self.targets = json.loads(REGISTRY.read_text(encoding="utf-8"))
        for group, root in (("core", self.core), ("vscode", self.vscode), ("web", self.web)):
            for target in self.targets[group]:
                names = [target["path"]] if "path" in target else [
                    target["directory"] + "/index.json", target["directory"] + "/module.json"]
                for name in names:
                    path = root / name
                    path.parent.mkdir(parents=True, exist_ok=True)
                    content = "\n".join(
                        render(rule["template"]) for rule in target["rules"]
                        for _ in range(rule["count"]))
                    path.write_bytes((content + "\n").encode("utf-8"))
        # The authority must be valid JSON; other fixture files are literal
        # metadata snippets because the updater deliberately preserves bytes.
        manifest = {"schemaVersion": 1, "product": "wio", "version": "0.20.14",
                    "channel": "stable", "moduleAbiDescriptorVersion": 11,
                    "components": {name: "0.20.14" for name in
                                   ("compiler", "runtime", "standardLibrary", "cli",
                                    "sdk", "vscode", "documentation")}}
        (self.core / "release-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
        for root, fields in ((self.vscode, {"compatibleWio": "0.20.x"}),
                             (self.web, {"documentedWio": "0.20.14"})):
            manifest = {"schemaVersion": 1, "version": "0.20.14", "channel": "stable", **fields}
            (root / "release-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
        self.registry = self.base / "targets.json"
        self.save_registry()

    def save_registry(self):
        self.registry.write_text(json.dumps(self.targets), encoding="utf-8")

    def run_tool(self, *args, success=True):
        result = subprocess.run([str(TOOL), *args, "--root", str(self.core),
                                 "--targets", str(self.registry)], capture_output=True,
                                encoding="utf-8", errors="strict", timeout=30)
        if success:
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertEqual(result.stderr, "")
        else:
            self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
            self.assertIn("wio-version:", result.stderr)
        return result

    def version(self):
        return json.loads((self.core / "release-manifest.json").read_text())["version"]

    def snapshot(self):
        return {str(path.relative_to(self.base)): path.read_bytes()
                for path in self.base.rglob("*") if path.is_file()}

    def assert_clean(self):
        self.assertFalse(list(self.base.rglob("*.wio-version-backup")))
        self.assertFalse(list(self.base.rglob("*.wio-version-next")))
        self.assertFalse(list(self.base.rglob(".wio-version.lock")))

    def test_help_without_arguments(self):
        result = subprocess.run([str(TOOL)], capture_output=True, text=True, timeout=10)
        self.assertEqual(result.returncode, 0)
        self.assertIn("wio-version bump", result.stdout)

    def test_show_and_check_are_read_only(self):
        before = self.snapshot()
        for command in ("show", "check"):
            self.assertIn("0.20.14 -> 0.20.14", self.run_tool(command).stdout)
        self.assertEqual(before, self.snapshot())

    def test_default_dry_run(self):
        before = self.snapshot()
        result = self.run_tool("bump", "minor")
        self.assertIn("0.20.14 -> 0.21.0", result.stdout)
        self.assertIn("Dry run", result.stdout)
        self.assertEqual(before, self.snapshot())

    def test_explicit_dry_run(self):
        before = self.snapshot()
        self.run_tool("set", "1.2.3", "--dry-run")
        self.assertEqual(before, self.snapshot())

    def test_bump_patch(self):
        self.run_tool("bump", "patch", "--write")
        self.assertEqual(self.version(), "0.20.15")
        self.run_tool("check")
        self.assert_clean()

    def test_bump_minor_resets_patch(self):
        self.run_tool("bump", "minor", "--write")
        self.assertEqual(self.version(), "0.21.0")
        self.run_tool("check")

    def test_bump_major_resets_minor_and_patch(self):
        self.run_tool("bump", "major", "--write")
        self.assertEqual(self.version(), "1.0.0")
        self.run_tool("check")

    def test_increment_alias_and_by(self):
        self.run_tool("increment", "patch", "--by", "10", "--write")
        self.assertEqual(self.version(), "0.20.24")

    def test_set_full_version_and_v_prefix(self):
        self.run_tool("set", "v1.2.3", "--write")
        self.assertEqual(self.version(), "1.2.3")
        self.run_tool("check")

    def test_set_major(self):
        self.run_tool("set", "major", "2", "--write")
        self.assertEqual(self.version(), "2.0.0")

    def test_set_minor(self):
        self.run_tool("set", "minor", "21", "--write")
        self.assertEqual(self.version(), "0.21.0")

    def test_set_patch(self):
        self.run_tool("set", "patch", "100", "--write")
        self.assertEqual(self.version(), "0.20.100")

    def test_prerelease_build_sdk_and_channel(self):
        self.run_tool("set", "1.0.0-beta.1+build.42", "--write")
        self.assertEqual(self.version(), "1.0.0-beta.1+build.42")
        self.assertIn('"channel": "prerelease"', (self.core / "release-manifest.json").read_text())
        sdk = (self.core / "sdk/include/wio_version.h").read_text()
        self.assertIn('        "beta.1"', sdk)
        self.assertIn("    VERSION 1.0.0", (self.core / "CMakeLists.txt").read_text())
        self.run_tool("check")
        self.run_tool("bump", "minor", "--write")
        self.assertEqual(self.version(), "1.1.0")
        self.assertIn('"channel": "stable"', (self.core / "release-manifest.json").read_text())
        self.run_tool("check")

    def test_downgrade_requires_explicit_permission(self):
        before = self.snapshot()
        self.run_tool("set", "0.19.0", "--write", success=False)
        self.assertEqual(before, self.snapshot())
        self.run_tool("set", "0.19.0", "--allow-downgrade", "--write")
        self.assertEqual(self.version(), "0.19.0")

    def test_invalid_semver(self):
        before = self.snapshot()
        for version in ("1.2", "01.2.3", "1.2.3.4", "-1.2.3", "1.2.3-01", "1.2.3-", "4294967296.0.0"):
            with self.subTest(version=version):
                self.run_tool("set", version, "--write", success=False)
                self.assertEqual(before, self.snapshot())

    def test_overflow_does_not_wrap(self):
        self.run_tool("set", "patch", "4294967295", "--write")
        before = self.snapshot()
        self.run_tool("bump", "patch", "--write", success=False)
        self.assertEqual(before, self.snapshot())

    def test_invalid_options(self):
        before = self.snapshot()
        for arguments in (("check", "--write"), ("bump", "patch", "--by", "0"),
                          ("bump", "patch", "--by", "-1"), ("set", "1.0.0", "--by", "2"),
                          ("bump", "patch", "--write", "--dry-run"), ("check", "--wat"),
                          ("bump", "patch", "--write", "--write"), ("bump", "patch", "extra"),
                          ("set", "patch", "no"), ("check", "extra")):
            with self.subTest(args=arguments):
                self.run_tool(*arguments, success=False)
                self.assertEqual(before, self.snapshot())

    def test_noop_does_not_stage(self):
        before = self.snapshot()
        self.run_tool("set", "0.20.14", "--write")
        self.assertEqual(before, self.snapshot())
        self.assert_clean()

    def test_preflight_drift_aborts_all_writes(self):
        path = self.core / "sdk/include/wio_version.h"
        path.write_bytes(path.read_bytes().replace(b"PATCH 14", b"PATCH 13"))
        before = self.snapshot()
        result = self.run_tool("bump", "patch", "--write", success=False)
        self.assertIn("drift", result.stderr)
        self.assertEqual(before, self.snapshot())

    def test_missing_target_aborts_all_writes(self):
        (self.core / "docs/reference/std/module.json").unlink()
        (self.core / "README.md").unlink()
        before = self.snapshot()
        self.run_tool("bump", "patch", "--write", success=False)
        self.assertEqual(before, self.snapshot())

    def test_duplicate_target_rejected(self):
        self.targets["core"].append(self.targets["core"][0])
        self.save_registry()
        self.run_tool("check", success=False)

    def test_path_escape_and_git_rejected(self):
        for path in ("../outside.txt", "/etc/passwd", "C:/file", ".git/config", "docs/../README.md"):
            with self.subTest(path=path):
                self.targets["core"][0]["path"] = path
                self.save_registry()
                self.run_tool("bump", "patch", "--write", success=False)

    def test_symlink_target_rejected(self):
        path = self.core / "README.md"
        original = path.read_bytes()
        path.unlink()
        other = self.base / "external.md"
        other.write_bytes(original)
        try:
            path.symlink_to(other)
        except OSError:
            self.skipTest("Symlink creation not permitted by this host")
        self.run_tool("bump", "patch", "--write", success=False)
        self.assertEqual(other.read_bytes(), original)

    def test_duplicate_hardlinked_target_rejected(self):
        alias = self.core / "alias.txt"
        os.link(self.core / "README.md", alias)
        self.targets["core"].append({"path": "alias.txt", "rules": self.targets["core"][3]["rules"]})
        self.save_registry()
        self.run_tool("check", success=False)

    def test_unknown_placeholder_rejected(self):
        self.targets["core"][0]["rules"][0]["template"] = "VERSION {typo}"
        self.save_registry()
        self.run_tool("bump", "patch", "--write", success=False)

    def test_cmake_numeric_prefix_is_not_an_exact_match(self):
        path = self.core / "CMakeLists.txt"
        path.write_bytes(path.read_bytes().replace(b"0.20.14", b"0.20.140"))
        self.run_tool("bump", "patch", "--write", success=False)

    def test_unsupported_registry_schema_rejected(self):
        self.targets["schemaVersion"] = 2
        self.save_registry()
        self.run_tool("check", success=False)

    def test_ambiguous_target_and_missing_rules_rejected(self):
        self.targets["core"][0]["directory"] = "docs/reference/std"
        self.save_registry()
        self.run_tool("check", success=False)
        del self.targets["core"][0]["directory"]
        self.targets["core"][0]["rules"] = []
        self.save_registry()
        self.run_tool("check", success=False)

    def test_multiple_repositories_cannot_share_a_root(self):
        self.run_tool("check", "--web", str(self.core), success=False)

    def test_binary_target_rejected(self):
        path = self.core / "README.md"
        path.write_bytes(path.read_bytes() + b"\0binary")
        self.run_tool("bump", "patch", "--write", success=False)

    @unittest.skipUnless(shutil.which("cmake"), "CMake needed for build-metadata contract")
    def test_cmake_preserves_full_product_version_and_rejects_core_drift(self):
        self.run_tool("set", "1.0.0-rc.2+sha.123", "--write")
        helper = (ROOT / "cmake/WioProductVersion.cmake").as_posix()
        manifest = (self.core / "release-manifest.json").as_posix()
        script = self.base / "check-version.cmake"
        script.write_text(f'include("{helper}")\n'
                          f'wio_read_product_version("{manifest}" "1.0.0" actual)\n'
                          'if(NOT actual STREQUAL "1.0.0-rc.2+sha.123")\n'
                          '  message(FATAL_ERROR "Suffix was lost")\nendif()\n')
        result = subprocess.run(["cmake", "-P", str(script)], capture_output=True, text=True, timeout=15)
        self.assertEqual(result.returncode, 0, result.stderr)
        script.write_text(f'include("{helper}")\n'
                          f'wio_read_product_version("{manifest}" "1.0.1" actual)\n')
        result = subprocess.run(["cmake", "-P", str(script)], capture_output=True, text=True, timeout=15)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("differs from release manifest", result.stderr)

    @unittest.skipUnless(shutil.which("pwsh"), "PowerShell 7 needed for the existing installer boundary")
    def test_installer_numeric_file_version_keeps_semver_suffix_out(self):
        source = (ROOT / "tools/Build-WioVisualInstaller.ps1").read_text(encoding="utf-8")
        function = re.search(r"function Get-VersionInfo\(.*?\n}\n", source, re.S).group()
        for version, expected in (("0.20.15", "0.20.15.0"), ("1.0.0-beta.1+build.9", "1.0.0.0"),
                                  ("1.2.3+sha.4", "1.2.3.0"), ("1.2.3.4", "1.2.3.4")):
            result = subprocess.run(["pwsh", "-NoProfile", "-Command",
                                     function + f"\nGet-VersionInfo '{version}'"],
                                    capture_output=True, text=True, timeout=15)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout.strip(), expected)
        result = subprocess.run(["pwsh", "-NoProfile", "-Command",
                                 function + "\nGet-VersionInfo '65536.0.0'"],
                                capture_output=True, text=True, timeout=15)
        self.assertNotEqual(result.returncode, 0)

    def test_stale_lock_does_not_get_deleted(self):
        lock = self.core / ".wio-version.lock"
        lock.write_text("someone else's lock")
        before = self.snapshot()
        self.run_tool("bump", "patch", "--write", success=False)
        self.assertEqual(before, self.snapshot())

    def test_recovery_files_are_not_overwritten(self):
        for suffix in (".wio-version-backup", ".wio-version-next"):
            path = Path(str(self.core / "README.md") + suffix)
            path.write_text("keep me")
            before = self.snapshot()
            self.run_tool("bump", "patch", "--write", success=False)
            self.assertEqual(before, self.snapshot())
            path.unlink()

    def test_all_companions_and_compatibility_series(self):
        self.run_tool("bump", "minor", "--vscode", str(self.vscode), "--web", str(self.web), "--write")
        self.run_tool("check", "--vscode", str(self.vscode), "--web", str(self.web))
        self.assertIn('"compatibleWio": "0.21.x"', (self.vscode / "release-manifest.json").read_text())
        self.assertIn("for Wio 0.21.", (self.vscode / "package.json").read_text())
        self.assert_clean()

    def test_companion_drift_blocks_core_write(self):
        path = self.web / "package.json"
        path.write_bytes(path.read_bytes().replace(b"0.20.14", b"0.20.13"))
        before = self.snapshot()
        self.run_tool("bump", "patch", "--web", str(self.web), "--write", success=False)
        self.assertEqual(before, self.snapshot())

    def test_companions_are_opt_in(self):
        before = {str(p): p.read_bytes() for root in (self.web, self.vscode)
                  for p in root.rglob("*") if p.is_file()}
        self.run_tool("bump", "patch", "--write")
        self.assertEqual(before, {name: Path(name).read_bytes() for name in before})

    def test_sync_resumes_a_core_only_bump_without_rewriting_core(self):
        self.run_tool("bump", "patch", "--write")
        core = {str(p): p.read_bytes() for p in self.core.rglob("*") if p.is_file()}
        before = self.snapshot()
        self.run_tool("sync", "--vscode", str(self.vscode), "--web", str(self.web))
        self.assertEqual(before, self.snapshot())
        self.run_tool("sync", "--vscode", str(self.vscode), "--web", str(self.web), "--write")
        self.run_tool("check", "--vscode", str(self.vscode), "--web", str(self.web))
        self.assertEqual(core, {name: Path(name).read_bytes() for name in core})
        self.assert_clean()

    def test_sync_does_not_mask_internal_companion_drift(self):
        path = self.web / "package.json"
        path.write_bytes(path.read_bytes().replace(b"0.20.14", b"0.20.13"))
        self.run_tool("sync", "--web", str(self.web), "--write", success=False)

    def test_sync_core_downgrade_is_explicit(self):
        self.run_tool("bump", "minor", "--web", str(self.web), "--write")
        self.run_tool("set", "0.20.14", "--allow-downgrade", "--write")
        self.run_tool("sync", "--web", str(self.web), "--write", success=False)
        self.run_tool("sync", "--web", str(self.web), "--write", "--allow-downgrade")
        self.run_tool("check", "--web", str(self.web))

    def test_second_lock_failure_releases_only_owned_lock(self):
        lock = self.web / ".wio-version.lock"
        lock.write_text("external lock")
        self.run_tool("bump", "patch", "--web", str(self.web), "--write", success=False)
        self.assertFalse((self.core / ".wio-version.lock").exists())
        self.assertEqual(lock.read_text(), "external lock")
        self.assertEqual(self.version(), "0.20.14")

    def test_line_endings_unicode_history_and_abi_preserved(self):
        path = self.core / "README.md"
        original = path.read_bytes().replace(b"\n", b"\r\n") + "Türkçe 🦊\r\n".encode()
        path.write_bytes(original)
        sdk = self.core / "sdk/include/wio_version.h"
        sdk.write_bytes(sdk.read_bytes().replace(b"\n", b"\r\n"))
        history = self.core / "history.txt"
        history.write_text("release 0.20.14, dependencies 0.20.14", encoding="utf-8")
        self.run_tool("bump", "patch", "--write")
        self.assertEqual(path.read_bytes(), original.replace(b"0.20.14", b"0.20.15"))
        self.assertNotIn(b"\n", sdk.read_bytes().replace(b"\r\n", b""))
        self.assertIn("0.20.14", history.read_text())
        self.assertEqual(json.loads((self.core / "release-manifest.json").read_text())["moduleAbiDescriptorVersion"], 11)
        self.run_tool("check")

    @unittest.skipUnless(os.name == "nt", "Windows read-only replacement failure exercises commit rollback")
    def test_mid_commit_failure_rolls_back_earlier_files(self):
        paths = list((self.core / "docs/reference/std").glob("*.json"))
        for path in paths:
            path.chmod(stat.S_IREAD)
            self.addCleanup(path.chmod, stat.S_IWRITE | stat.S_IREAD)
        before = self.snapshot()
        result = self.run_tool("bump", "patch", "--write", success=False)
        self.assertIn("rolled back", result.stderr)
        self.assertEqual(before, self.snapshot())
        self.assert_clean()

    def test_actual_repository_registry_read_only(self):
        result = subprocess.run([str(TOOL), "check", "--root", str(ROOT)],
                                capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("0 changes", result.stdout)

    def test_actual_metadata_copies_can_be_updated_and_json_stays_valid(self):
        self.core = self.base / "actual-core"
        for target in self.targets["core"]:
            sources = [ROOT / target["path"]] if "path" in target else list(
                (ROOT / target["directory"]).rglob("*.json"))
            for source in sources:
                destination = self.core / source.relative_to(ROOT)
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(source, destination)
        old = self.version().split("-")[0].split("+")[0]
        major, minor, _ = map(int, old.split("."))
        self.run_tool("bump", "minor", "--write")
        self.assertEqual(self.version(), f"{major}.{minor + 1}.0")
        self.run_tool("check")
        for path in self.core.rglob("*.json"):
            json.loads(path.read_text(encoding="utf-8"))
        self.assert_clean()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, default=ROOT / "build/version-tool-tests")
    args, remaining = parser.parse_known_args()
    TOOL = args.tool.resolve(strict=True)
    SCRATCH = args.scratch.resolve()
    unittest.main(argv=[__file__, *remaining], verbosity=2)
