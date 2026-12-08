"""Exercises the dependency check against the index of a temporary repo."""

import importlib.util
import subprocess
import tempfile
import unittest
from pathlib import Path

SCRIPT = (
    Path(__file__).resolve().parents[2] / "scripts/check_dependency_pins.py"
)
SPEC = importlib.util.spec_from_file_location("dependency_pins", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
PINS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PINS)

WSP_SHA = "1" * 40
WCRT_SHA = "2" * 40


class DependencyPinsTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.git("init", "--quiet")
        self.stage(
            ".gitmodules",
            '[submodule "wsp"]\n    path = wsp\n    url = ../wsp\n'
            '[submodule "wcrt"]\n    path = wcrt\n    url = ../wcrt\n',
        )
        for (name, (path, label)), sha in zip(
            PINS.RECORDS.items(), (WSP_SHA, WCRT_SHA), strict=True
        ):
            self.stage(path, f"**{label}:** `{sha}`\n")
            self.git("update-index", "--add", "--cacheinfo",
                     f"160000,{sha},{name}")

    def git(self, *args):
        subprocess.run(["git", *args], cwd=self.root, check=True,
                       capture_output=True)

    def stage(self, name, content):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")
        self.git("add", "--", name)

    def check(self, name):
        return PINS.check_pin(self.root, name, *PINS.RECORDS[name])

    def test_matches_without_submodule_checkouts(self):
        self.assertEqual(self.check("wsp"), WSP_SHA)
        self.assertEqual(self.check("wcrt"), WCRT_SHA)

    def test_staged_gitlink_drift(self):
        self.git("update-index", "--cacheinfo", f"160000,{WCRT_SHA},wsp")
        with self.assertRaisesRegex(ValueError, "gitlink is"):
            self.check("wsp")

    def test_staged_record_drift_ignores_unstaged_fix(self):
        path, label = PINS.RECORDS["wsp"]
        self.stage(path, f"**{label}:** `{WCRT_SHA}`\n")
        (self.root / path).write_text(f"**{label}:** `{WSP_SHA}`\n",
                                      encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "gitlink is"):
            self.check("wsp")

    def test_duplicate_pin_rejected(self):
        path, label = PINS.RECORDS["wcrt"]
        self.stage(path, f"**{label}:** `{WCRT_SHA}`\n" * 2)
        with self.assertRaisesRegex(ValueError, "one full"):
            self.check("wcrt")

    def test_wrong_submodule_path(self):
        self.stage(".gitmodules", '[submodule "wcrt"]\n    path = lib/wcrt\n')
        with self.assertRaisesRegex(ValueError, "root wcrt/"):
            self.check("wcrt")

    def test_missing_gitlink_rejected(self):
        self.git("update-index", "--force-remove", "wcrt")
        with self.assertRaisesRegex(ValueError, "staged root gitlink"):
            self.check("wcrt")


if __name__ == "__main__":
    unittest.main()
