"""Fast CMake snapshot safety checks; no C++ toolchain/runtime is required."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

parser = argparse.ArgumentParser()
parser.add_argument("--source", type=Path, required=True)
options, test_args = parser.parse_known_args()


class FrozenInputs(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="wio-inputs-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.cohort = self.root / "private cohort"
        self.cohort.mkdir()
        self.binary = self.root / "build"
        self.binary.mkdir()
        self.producer = self.cohort / "adapter.so"
        self.bytecode = self.cohort / "module.wiob"
        self.producer.write_bytes(b"native-one")
        self.bytecode.write_bytes(b"bytecode-one")
        self.plan = {"nativeCohort": self.cohort.as_posix(), "bytecode": self.bytecode.as_posix(),
                     "producers": [self.producer.as_posix(), "unrelated-native.so"]}
        self.write_receipt()
        self.script = self.root / "freeze.cmake"
        helper = (options.source.resolve() / "cmake/FreezeWioVmProjectInputs.cmake").as_posix()
        self.script.write_text(f'''cmake_minimum_required(VERSION 3.20)
set(CMAKE_BINARY_DIR "{self.binary.as_posix()}")
file(READ "${{INPUT_PLAN}}" plan)
string(JSON bytecode GET "${{plan}}" bytecode)
string(JSON producer GET "${{plan}}" producers 0)
set(producers "${{producer}};unrelated-native.so")
include("{helper}")
wio_vm_freeze_project_inputs()
''', encoding="utf-8")

    def write_receipt(self):
        (self.cohort / "receipt-v1").write_text("wio-native-cohort-v1\n" +
            json.dumps(self.producer.as_posix()) + "\n" + json.dumps(self.bytecode.as_posix()) + "\n",
            encoding="utf-8")

    def run_freeze(self, success=True, retained=False):
        plan_file = self.binary / "retained-plan.json" if retained else self.root / "request.json"
        if not retained:
            plan_file.write_text(json.dumps(self.plan), encoding="utf-8")
        result = subprocess.run(["cmake", "-DINPUT_PLAN=" + str(plan_file), "-P", str(self.script)],
                                capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode == 0, success, result.stdout + result.stderr)
        return result.stdout + result.stderr

    def test_stable_pair_and_retained_plan(self):
        self.run_freeze()
        retained = self.binary / "retained-plan.json"
        plan = json.loads(retained.read_text())
        self.assertEqual(plan["producers"][1], "unrelated-native.so")
        stamp = retained.stat().st_mtime_ns
        self.run_freeze()
        self.assertEqual(retained.stat().st_mtime_ns, stamp)
        for path in self.cohort.iterdir():
            path.unlink()
        self.cohort.rmdir()
        self.run_freeze(retained=True)
        for role in ("bytecode", "producer"):
            record = plan["frozenInputs"][role]
            self.assertEqual(hashlib.sha256(Path(record["path"]).read_bytes()).hexdigest(), record["sha256"])

    def test_changed_bytecode_has_new_pair(self):
        self.run_freeze()
        before = json.loads((self.binary / "retained-plan.json").read_text())
        self.bytecode.write_bytes(b"bytecode-two")
        self.run_freeze()
        after = json.loads((self.binary / "retained-plan.json").read_text())
        self.assertNotEqual(before["bytecode"], after["bytecode"])
        self.assertEqual(before["producers"], after["producers"], "Native image must not be duplicated")
        self.assertEqual(Path(before["bytecode"]).read_bytes(), b"bytecode-one")
        self.assertEqual(Path(after["bytecode"]).read_bytes(), b"bytecode-two")

    def test_mismatched_receipt_rejected(self):
        (self.cohort / "receipt-v1").write_text("wio-native-cohort-v1\n\"elsewhere\"\n\"elsewhere\"\n")
        self.assertIn("does not match", self.run_freeze(success=False))
        self.assertFalse((self.binary / "retained-plan.json").exists())

    def test_retained_plan_cannot_substitute_bytecode(self):
        self.run_freeze()
        retained = self.binary / "retained-plan.json"
        plan = json.loads(retained.read_text())
        plan["bytecode"] = self.bytecode.as_posix()
        retained.write_text(json.dumps(plan))
        self.assertIn("do not match", self.run_freeze(success=False, retained=True))

    def test_incomplete_pair_rejected(self):
        self.bytecode.unlink()
        self.assertIn("Incomplete", self.run_freeze(success=False))

    @unittest.skipUnless(os.name == "nt", "Windows native path spelling")
    def test_native_separators_match_portable_receipt(self):
        self.plan["nativeCohort"] = str(self.cohort)
        self.plan["bytecode"] = str(self.bytecode)
        self.plan["producers"][0] = str(self.producer)
        self.run_freeze()

    def test_corrupt_snapshot_never_overwritten(self):
        self.run_freeze()
        plan = json.loads((self.binary / "retained-plan.json").read_text())
        frozen = Path(plan["bytecode"])
        frozen.write_bytes(b"corrupt")
        self.assertIn("hash mismatch", self.run_freeze(success=False))
        self.assertEqual(frozen.read_bytes(), b"corrupt")
        self.assertIn("hash mismatch", self.run_freeze(success=False, retained=True))

    def test_symlink_escape_rejected(self):
        outside = self.root / "outside"
        outside.mkdir()
        try:
            (self.binary / "inputs-v1").symlink_to(outside, target_is_directory=True)
        except OSError:
            self.skipTest("Creating directory symlinks requires OS permission")
        self.assertIn("escapes", self.run_freeze(success=False))
        self.assertEqual(list(outside.iterdir()), [])


if __name__ == "__main__":
    unittest.main(argv=[__file__, *test_args])
