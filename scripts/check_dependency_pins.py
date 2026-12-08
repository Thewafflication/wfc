"""Validate the staged WSP and WCRT pins without initializing submodules."""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RECORDS = {
    "wsp": ("planning/wsp-adoption-record.md", "Pinned commit"),
    "wcrt": ("architecture/adr-0002-wcrt-integration.md", "Pinned commit"),
}


def git(root, *args):
    return subprocess.run(
        ["git", *args],
        cwd=root,
        capture_output=True,
        encoding="utf-8",
        check=True,
    ).stdout


def check_pin(root, name, path, label):
    configured_path = git(
        root, "config", "--blob", ":.gitmodules", "--get-all",
        f"submodule.{name}.path",
    )
    if configured_path.splitlines() != [name]:
        raise ValueError(f".gitmodules must map {name} to the root {name}/")

    document = git(root, "show", f":{path}")
    entries = [
        line for line in document.splitlines()
        if line.startswith(f"**{label}:**")
    ]
    pattern = rf"\*\*{re.escape(label)}:\*\* `([0-9a-f]{{40}})`"
    match = re.fullmatch(pattern, entries[0]) if len(entries) == 1 else None
    if match is None:
        raise ValueError(f"{path} must have one full {label} SHA")

    expected = match[1]
    index = git(root, "ls-files", "--stage", "--", name)
    entry = re.fullmatch(
        rf"160000 ([0-9a-f]{{40}}) 0\t{re.escape(name)}\n", index
    )
    if entry is None:
        raise ValueError(f"index must have one staged root gitlink at {name}")
    if entry[1] != expected:
        raise ValueError(f"{path} pins {expected}; gitlink is {entry[1]}")
    return expected


def main(root=ROOT):
    failed = False
    for name, (path, label) in RECORDS.items():
        try:
            sha = check_pin(root, name, path, label)
        except subprocess.CalledProcessError as error:
            detail = error.stderr.strip() or f"exit {error.returncode}"
            print(f"[FAIL] {name}: git {error.cmd[1]}: {detail}",
                  file=sys.stderr)
            failed = True
        except ValueError as error:
            print(f"[FAIL] {name}: {error}", file=sys.stderr)
            failed = True
        else:
            print(f"[PASS] {name}: {sha}")
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
