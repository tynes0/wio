"""Windows-only visual-installer staging contracts, without Inno installation."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
import zipfile


@unittest.skipUnless(os.name == "nt", "Windows PowerShell/junction packaging gate")
class InstallerStaging(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="wio-inno-contract-")
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name).resolve() / "repo with spaces"
        (self.root / "tools").mkdir(parents=True)
        (self.root / "installer").mkdir()
        self.script = self.root / "tools/Build-WioVisualInstaller.ps1"
        source = Path(__file__).resolve().parents[2]
        shutil.copy2(source / "tools/Build-WioVisualInstaller.ps1", self.script)
        (self.root / "installer/WioInstaller.iss").write_text("; fixture\n")
        self.output = self.root / "output"
        self.output.mkdir()
        self.sentinel = self.root / ".build/package/manual-source.txt"
        self.sentinel.parent.mkdir(parents=True)
        self.sentinel.write_text("preserve me")
        self.archive = self.root / "package.zip"
        with zipfile.ZipFile(self.archive, "w") as archive:
            for name in ("bin/wio.exe", "std/file.wio", "sdk/include/file.h", "runtime/include/file.h",
                         "cmake/WioProject.cmake", "QUICKSTART.md", "README.md", "LICENSE"):
                archive.writestr("package/" + name, "fixture")
            archive.writestr("package/WIO_PACKAGE_INFO.json", json.dumps({"version": "0.20.30"}))
        self.compiler = self.root / "fake-inno.ps1"
        self.compiler.write_text('''
$values = @{}
foreach ($arg in $args) {
    if ($arg -match '^/D([^=]+)=(.*)$') { $values[$Matches[1]] = $Matches[2] }
}
if ($env:WIO_TEST_INNO_FAIL -eq '1') { $global:LASTEXITCODE = 7; return }
[IO.File]::WriteAllText((Join-Path $values.OutputDir ('WioSetup-' + $values.AppVersion + '-windows-x64.exe')), 'fixture')
$global:LASTEXITCODE = 0
''', encoding="utf-8")

    def invoke(self, fail=False, invalid_archive=False):
        if invalid_archive:
            self.archive.write_bytes(b"not a zip")
        environment = {**os.environ, "WIO_TEST_INNO_FAIL": "1" if fail else "0"}
        result = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(self.script),
                                 "-Version", "0.20.30", "-PackageZip", str(self.archive), "-OutputDir", str(self.output),
                                 "-InnoCompiler", str(self.compiler)], env=environment, capture_output=True, timeout=60)
        self.assertEqual(self.sentinel.read_text(), "preserve me")
        self.assertEqual(list(self.output.glob(".wio-inno-*")), [])
        return result

    def test_success_preserves_manual_build_and_cleans_private_stages(self):
        result = self.invoke()
        self.assertEqual(result.returncode, 0, (result.stdout, result.stderr))
        self.assertTrue((self.output / "WioSetup-0.20.30-windows-x64.exe").is_file())

    def test_success_replaces_an_existing_installer(self):
        previous = self.output / "WioSetup-0.20.30-windows-x64.exe"
        previous.write_bytes(b"last-good")
        result = self.invoke()
        self.assertEqual(result.returncode, 0, (result.stdout, result.stderr))
        self.assertEqual(previous.read_bytes(), b"fixture")

    def test_compile_failure_preserves_last_good_installer(self):
        previous = self.output / "WioSetup-0.20.30-windows-x64.exe"
        previous.write_bytes(b"last-good")
        result = self.invoke(fail=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(previous.read_bytes(), b"last-good")

    def test_bad_archive_is_cleaned_without_touching_manual_files(self):
        result = self.invoke(invalid_archive=True)
        self.assertNotEqual(result.returncode, 0)

    def test_archive_traversal_cannot_escape_the_private_stage(self):
        with zipfile.ZipFile(self.archive, "a") as archive:
            archive.writestr("../../outside-inno-contract.txt", "must not escape")
        result = self.invoke()
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse((self.root / "outside-inno-contract.txt").exists())


if __name__ == "__main__":
    unittest.main()
