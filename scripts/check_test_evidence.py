"""Validate the v1 Windows Debug evidence bundle before CI publishes it."""

import argparse
import hashlib
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

SHA1 = re.compile(r"[0-9a-f]{40}")
SHA256 = re.compile(r"[0-9a-f]{64}")
ARTIFACT = re.compile(r"[\w.+-]+\.(?:exe|lib|pdb)", re.IGNORECASE)
CONTEXT_STRINGS = (
    "configurePreset", "runner", "runnerArchitecture", "runnerOs",
    "cmakeVersion", "ctestVersion", "cmakeGenerator", "cxxCompiler",
    "cxxCompilerId", "cxxCompilerVersion", "windowsSdkVersion",
)
TARGETS = {"x86", "x64", "arm64"}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_object(path):
    data = json.loads(path.read_text(encoding="utf-8"))
    require(isinstance(data, dict), f"{path.name}: expected a JSON object")
    return data


def matches(pattern, value):
    return isinstance(value, str) and pattern.fullmatch(value) is not None


def verify(evidence, binaries, revision, target):
    require(matches(SHA1, revision), "expected a full source SHA")
    require(target in TARGETS, f"unsupported target architecture: {target}")
    context = read_object(evidence / "context.json")
    manifest = read_object(evidence / "artifacts.json")

    for name, record in (("context.json", context),
                         ("artifacts.json", manifest)):
        require(type(record.get("schemaVersion")) is int
                and record["schemaVersion"] == 1,
                f"{name}: expected schemaVersion 1")
        for key, expected in (("sourceRevision", revision),
                              ("targetArchitecture", target),
                              ("configuration", "Debug")):
            require(record.get(key) == expected, f"{name}: invalid {key}")

    for key in CONTEXT_STRINGS:
        value = context.get(key)
        require(isinstance(value, str) and value.strip(),
                f"context.json: missing or empty {key}")
    require(context["configurePreset"] == f"windows-{target}-debug",
            "context.json: configure preset does not match target")
    for key in ("wspRevision", "wcrtRevision"):
        require(matches(SHA1, context.get(key)),
                f"context.json: invalid {key}")

    require(manifest.get("jobStatusAtCollection") == "success",
            "artifacts.json: job was not successful at collection")
    entries = manifest.get("artifacts")
    require(isinstance(entries, list) and entries,
            "artifacts.json: expected a nonempty artifacts list")
    seen = set()
    for entry in entries:
        require(isinstance(entry, dict), "artifact is not an object")
        name = entry.get("name")
        require(matches(ARTIFACT, name), f"invalid artifact name: {name!r}")
        key = name.casefold()
        require(key not in seen, f"duplicate artifact: {name}")
        seen.add(key)
        size = entry.get("size")
        digest = entry.get("sha256")
        require(type(size) is int and size > 0, f"{name}: invalid size")
        require(matches(SHA256, digest), f"{name}: invalid SHA-256")
        artifact = binaries / name
        require(artifact.is_file() and artifact.stat().st_size == size,
                f"{name}: missing binary or size mismatch")
        with artifact.open("rb") as stream:
            actual = hashlib.file_digest(stream, "sha256").hexdigest()
        require(actual == digest, f"{name}: SHA-256 mismatch")
    require("wfc.exe" in seen, "artifacts.json: wfc.exe missing")

    results = ET.parse(evidence / "ctest.xml").getroot()
    require(results.tag == "testsuite", "ctest.xml: missing test suite")
    cases = results.findall("testcase")
    require(cases and all(case.get("name") for case in cases),
            "ctest.xml: no named test cases")
    require(not results.findall(".//failure")
            and not results.findall(".//error"),
            "ctest.xml: test results are not green")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("evidence", type=Path)
    parser.add_argument("binaries", type=Path)
    parser.add_argument("revision")
    parser.add_argument("target", choices=sorted(TARGETS))
    args = parser.parse_args()
    try:
        verify(args.evidence, args.binaries, args.revision, args.target)
    except (OSError, ValueError, ET.ParseError) as error:
        print(f"[FAIL] test evidence: {error}", file=sys.stderr)
        return 1
    print(f"[PASS] Windows {args.target} Debug evidence: {args.revision}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
