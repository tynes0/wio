"""Archive/citation safety checks using synthetic history, never user Git state."""

import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import archive_workspace_evidence as evidence


class EvidenceSafety(unittest.TestCase):
    def setUp(self):
        self.scratch = tempfile.TemporaryDirectory(prefix="wio-evidence-safety-")
        self.root = Path(self.scratch.name).resolve()
        self.snapshot = self.root / "docs/evidence/sample.json"
        self.snapshot.parent.mkdir(parents=True)
        self.snapshot.write_bytes(b'{"sample": 1}\r\n')
        self.doc = self.root / "docs/report.md"
        self.doc.write_bytes(b'[Raw](evidence/sample.json)\r\n')
        self.blobs = {"docs/evidence/sample.json": b'{"sample": 1}\n',
                      "docs/report.md": b'[Raw](evidence/sample.json)\n'}
        self.report = self.root / "report"

    def tearDown(self):
        self.scratch.cleanup()

    def fake_git(self, root, *args):
        if args[0] == "rev-parse":
            return b"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n"
        if args[0] == "ls-files":
            return ("\0".join(self.blobs) + "\0").encode()
        if args[0] == "show":
            return self.blobs[args[1].split(":", 1)[1]]
        raise AssertionError(args)

    def prepare(self):
        with patch.object(evidence, "git", side_effect=self.fake_git), contextlib.redirect_stdout(io.StringIO()):
            evidence.prepare(self.root, self.report)
        return json.loads((self.report / "evidence-plan.json").read_text())

    def test_archive_round_trip_and_immutable_citation(self):
        plan = self.prepare()
        self.assertTrue(self.snapshot.exists())  # Preparation is non-destructive.
        with patch.object(evidence, "git", side_effect=self.fake_git), contextlib.redirect_stdout(io.StringIO()):
            evidence.apply(self.root, self.report / "evidence-plan.json", plan["digest"])
        self.assertFalse(self.snapshot.exists())
        with zipfile.ZipFile(plan["archive"]) as archive:
            self.assertEqual(archive.read("docs/evidence/sample.json"), b'{"sample": 1}\r\n')
        doc = self.doc.read_bytes()
        self.assertIn(b"/blob/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/docs/evidence/sample.json", doc)
        self.assertTrue(doc.endswith(b"\r\n"))

    def test_source_consumer_keeps_required_json(self):
        code = self.root / "consumer.py"
        code.write_text('read("sample.json")')
        self.blobs["consumer.py"] = code.read_bytes()
        plan = self.prepare()
        self.assertEqual(plan["files"], [])
        self.assertIn("docs/evidence/sample.json", plan["skipped"])

    def test_later_user_edit_aborts_before_any_document_change(self):
        plan = self.prepare()
        self.snapshot.write_text('{"user": 2}')
        with patch.object(evidence, "git", side_effect=self.fake_git), self.assertRaises(ValueError):
            evidence.apply(self.root, self.report / "evidence-plan.json", plan["digest"])
        self.assertEqual(self.doc.read_bytes(), b'[Raw](evidence/sample.json)\r\n')

    def test_original_manual_json_edit_is_preserved(self):
        self.snapshot.write_text('{"manual": 3}')
        plan = self.prepare()
        self.assertEqual(plan["files"], [])
        self.assertTrue(self.snapshot.exists())


if __name__ == "__main__":
    unittest.main()
