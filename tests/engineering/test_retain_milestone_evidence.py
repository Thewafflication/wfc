"""Test the retention of milestone evidence without GitHub or Windows."""

import hashlib
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

SCRIPT = (
    Path(__file__).resolve().parents[2]
    / "scripts/retain_milestone_evidence.py"
)
SPEC = importlib.util.spec_from_file_location("retain_evidence", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
RETAIN = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(RETAIN)

REVISION = "d" * 40


class TestRetainEvidence(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        # A bundle laid out as upload-artifact stores it.
        self.bundle = self.root / "bundle"
        self.evidence = self.bundle / "test-results" / "arm64"
        self.binaries = self.bundle / "build" / "windows-arm64-debug" / "Debug"
        self.evidence.mkdir(parents=True)
        self.binaries.mkdir(parents=True)
        binary = self.binaries / "wfc.exe"
        binary.write_bytes(b"MZ-retained")
        shared = {
            "schemaVersion": 1, "sourceRevision": REVISION,
            "targetArchitecture": "arm64", "configuration": "Debug",
        }
        context = dict.fromkeys(RETAIN.CHECK.CONTEXT_STRINGS, "value")
        context.update(shared, configurePreset="windows-arm64-debug",
                       wspRevision="b" * 40, wcrtRevision="c" * 40)
        manifest = dict(
            shared, jobStatusAtCollection="success",
            artifacts=[{
                "name": binary.name,
                "size": binary.stat().st_size,
                "sha256": hashlib.sha256(binary.read_bytes()).hexdigest(),
            }],
        )
        for name, record in (("context.json", context),
                             ("artifacts.json", manifest)):
            (self.evidence / name).write_text(json.dumps(record),
                                              encoding="utf-8")
        self.results = self.evidence / "ctest.xml"
        self.results.write_text(
            '<testsuite><testcase name="smoke"/></testsuite>',
            encoding="utf-8")
        self.target = self.root / "kept" / "arm64"

    def test_keeps_the_identifying_files(self):
        RETAIN.retain(self.bundle, "arm64", REVISION, self.target)
        kept = sorted(path.name for path in self.target.iterdir())
        self.assertEqual(kept, sorted(RETAIN.KEPT))
        self.assertEqual((self.target / "ctest.xml").read_text("utf-8"),
                         self.results.read_text("utf-8"))

    def test_refuses_a_red_run(self):
        self.results.write_text(
            '<testsuite><testcase name="smoke"><failure/></testcase>'
            '</testsuite>', encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "not green"):
            RETAIN.retain(self.bundle, "arm64", REVISION, self.target)
        self.assertFalse(self.target.exists())

    def test_refuses_binaries_that_changed(self):
        (self.binaries / "wfc.exe").write_bytes(b"MZ-replaced")
        with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
            RETAIN.retain(self.bundle, "arm64", REVISION, self.target)

    def test_record(self):
        folder = self.root / "kept"
        folder.mkdir()
        RETAIN.write_record(folder, "MP-0010", REVISION, "123", "https://x",
                            RETAIN.ARCHITECTURES)
        record = json.loads((folder / "record.json").read_text("utf-8"))
        self.assertEqual(record["sourceRevision"], REVISION)
        self.assertEqual(record["architectures"], ["x86", "x64", "arm64"])
        self.assertRegex(record["retainedAt"], r"^\d{4}-\d\d-\d\dT")


if __name__ == "__main__":
    unittest.main()
