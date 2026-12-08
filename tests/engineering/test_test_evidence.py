"""Test the controlled evidence checker without Windows or CI."""

import hashlib
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

SCRIPT = (
    Path(__file__).resolve().parents[2] / "scripts/check_test_evidence.py"
)
SPEC = importlib.util.spec_from_file_location("test_evidence", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
EVIDENCE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(EVIDENCE)

REVISION = "a" * 40


class TestEvidence(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.binaries = self.root / "binaries"
        self.binaries.mkdir()
        self.binary = self.binaries / "wfc.exe"
        self.binary.write_bytes(b"MZ-fixture")
        self.context = dict.fromkeys(EVIDENCE.CONTEXT_STRINGS, "value")
        shared = {
            "schemaVersion": 1, "sourceRevision": REVISION,
            "targetArchitecture": "x64", "configuration": "Debug",
        }
        self.context.update(shared, configurePreset="windows-x64-debug",
                            wspRevision="b" * 40, wcrtRevision="c" * 40)
        self.manifest = dict(
            shared, jobStatusAtCollection="success",
            artifacts=[{
                "name": self.binary.name,
                "size": self.binary.stat().st_size,
                "sha256": hashlib.sha256(self.binary.read_bytes()).hexdigest(),
            }],
        )
        self.results = '<testsuite><testcase name="smoke"/></testsuite>'

    def check(self):
        for name, record in (("context.json", self.context),
                             ("artifacts.json", self.manifest)):
            (self.root / name).write_text(json.dumps(record), encoding="utf-8")
        (self.root / "ctest.xml").write_text(self.results, encoding="utf-8")
        EVIDENCE.verify(self.root, self.binaries, REVISION, "x64")

    def test_valid_bundle(self):
        self.check()

    def test_cross_commit_manifest(self):
        self.manifest["sourceRevision"] = "1" * 40
        with self.assertRaisesRegex(ValueError, "invalid sourceRevision"):
            self.check()

    def test_missing_toolchain_identity(self):
        del self.context["cxxCompilerVersion"]
        with self.assertRaisesRegex(ValueError, "cxxCompilerVersion"):
            self.check()

    def test_file_content_differs_at_same_size(self):
        self.binary.write_bytes(b"MZ-invalid")
        with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
            self.check()

    def test_failed_ctest(self):
        self.results = (
            '<testsuite><testcase name="smoke"><failure/>'
            '</testcase></testsuite>'
        )
        with self.assertRaisesRegex(ValueError, "not green"):
            self.check()

    def test_empty_ctest(self):
        self.results = '<testsuite tests="0"/>'
        with self.assertRaisesRegex(ValueError, "no named test cases"):
            self.check()

    def test_duplicate_artifact_names(self):
        self.manifest["artifacts"] *= 2
        with self.assertRaisesRegex(ValueError, "duplicate artifact"):
            self.check()
