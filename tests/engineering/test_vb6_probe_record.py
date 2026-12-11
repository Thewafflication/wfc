"""Test probe provenance and runner integration without starting VB6."""

import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts"))
try:
    import run_vb6_probe as runner
    import vb6_probe_record as record
finally:
    sys.path.pop(0)


class TestProbeProvenance(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        root = Path(work.name)
        self.project = root / "Probe.vbp"
        self.project.write_bytes(b"Type=Exe\r\n")
        self.vb6 = root / "VB6.EXE"
        self.runtime = root / "msvbvm60.dll"
        for path in (self.vb6, self.runtime):
            path.write_bytes(
                b"MZ" + bytes(58) + struct.pack("<I", 64)
                + b"PE\0\0" + struct.pack("<H", 0x14C)
            )
        self.output = root / "result.txt"
        self.output.write_bytes(b"result\r\n")
        self.windows = {
            "version": "10.0.22631", "architecture": "AMD64",
            "user_locale": "en-US", "system_locale": "en-US",
        }
        self.environment = {
            "project": record.identity(self.project),
            "windows": self.windows,
            "binaries": {
                "ide": {
                    **record.identity(self.vb6), "architecture": "x86",
                    "file_version": "6.0.8176.0",
                },
                "runtime": {
                    **record.identity(self.runtime), "architecture": "x86",
                    "file_version": "6.0.9848.0",
                },
            },
        }

    def write(self):
        path = record.write_record(self.output, self.environment)
        return json.loads(path.read_text(encoding="utf-8"))

    def test_record_round_trip(self):
        manifest = self.write()
        record.validate(manifest, self.output)
        self.assertEqual(manifest["result"]["size"], 8)
        self.assertEqual(manifest["binaries"]["ide"]["architecture"], "x86")
        self.assertNotIn(str(self.output.parent), json.dumps(manifest))

    def test_validator_cli(self):
        self.write()
        command = [sys.executable, "-B", record.__file__, str(self.output)]
        verified = subprocess.run(
            command, capture_output=True, text=True, check=False
        )
        self.assertEqual(verified.returncode, 0, verified.stderr)
        self.output.write_bytes(b"changed")
        failed = subprocess.run(
            command, capture_output=True, text=True, check=False
        )
        self.assertEqual(failed.returncode, 1)
        self.assertIn("does not match", failed.stderr)

    def test_detects_same_size_result_change(self):
        manifest = self.write()
        self.output.write_bytes(b"RESULT\r\n")
        with self.assertRaisesRegex(ValueError, "does not match"):
            record.validate(manifest, self.output)

    def test_rejects_missing_reference_identity(self):
        manifest = self.write()
        del manifest["binaries"]["runtime"]
        with self.assertRaisesRegex(ValueError, "missing IDE or runtime"):
            record.validate(manifest, self.output)

    def test_rejects_empty_output(self):
        self.output.write_bytes(b"")
        with self.assertRaisesRegex(ValueError, "empty"):
            self.write()
        self.assertFalse(record.record_path(self.output).exists())

    def test_checks_pe_header_and_architecture(self):
        self.assertEqual(record.pe_machine(self.vb6), "x86")
        self.vb6.write_bytes(
            self.vb6.read_bytes()[:-2] + struct.pack("<H", 0x8664)
        )
        with self.assertRaisesRegex(ValueError, "not an x86"):
            record.pe_machine(self.vb6)

    def test_runner_success(self):
        def run_probe(*_):
            self.output.write_bytes(b"new output")

        with patch.object(
            runner, "inputs", return_value=self.environment
        ), patch.object(
            runner, "run", side_effect=run_probe
        ):
            runner.capture(
                self.project, self.output, 10, self.vb6, self.runtime, []
            )
        path = record.record_path(self.output)
        manifest = json.loads(path.read_text(encoding="utf-8"))
        record.validate(manifest, self.output)

    def test_make_runner_records_its_mode(self):
        def make_probe(*_):
            self.output.write_bytes(b"made output")

        with patch.object(
            runner, "inputs", return_value=self.environment
        ), patch.object(
            runner, "run_make", side_effect=make_probe
        ), patch.object(
            runner, "run", side_effect=AssertionError("the IDE ran")
        ):
            runner.capture(
                self.project, self.output, 10, self.vb6, self.runtime, [],
                make=True,
            )
        path = record.record_path(self.output)
        manifest = json.loads(path.read_text(encoding="utf-8"))
        record.validate(manifest, self.output)
        self.assertEqual(manifest["mode"], "vb6-make-compile")

    def test_rejects_unknown_mode(self):
        manifest = self.write()
        manifest["mode"] = "guessed"
        with self.assertRaisesRegex(ValueError, "mode"):
            record.validate(manifest, self.output)

    def test_runner_failure_clears_old_manifest(self):
        self.write()
        with patch.object(
            runner, "inputs", return_value=self.environment
        ), patch.object(
            runner, "run", side_effect=SystemExit("failed probe")
        ):
            with self.assertRaisesRegex(SystemExit, "failed probe"):
                runner.capture(
                    self.project, self.output, 10, self.vb6, self.runtime, []
                )
        self.assertFalse(record.record_path(self.output).exists())

    def test_runner_rejects_changed_environment(self):
        self.write()
        changed = {
            **self.environment,
            "windows": {**self.windows, "user_locale": "fr-FR"},
        }
        with patch.object(
            runner, "inputs", side_effect=[self.environment, changed]
        ), patch.object(
            runner, "run"
        ):
            with self.assertRaisesRegex(ValueError, "changed during the run"):
                runner.capture(
                    self.project, self.output, 10, self.vb6, self.runtime, []
                )
        self.assertFalse(record.record_path(self.output).exists())

    def test_runner_rejects_overwrite_of_input(self):
        before = self.project.read_bytes()
        with self.assertRaisesRegex(ValueError, "overwrite a probe input"):
            runner.capture(
                self.project, self.project, 10, self.vb6, self.runtime, []
            )
        self.assertEqual(before, self.project.read_bytes())
