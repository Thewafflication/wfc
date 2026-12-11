"""Retain the test evidence of a milestone closeout in the repository.

GitHub Actions keeps the Debug evidence bundles of a run for 14 days. At a
milestone closeout this script downloads the bundles of the closing run (one
per Windows architecture), checks each again with check_test_evidence.py
against its binaries, and copies what identifies the result into
evidence/milestones/<milestone>/<revision>/<architecture>/:

  context.json    runner, toolchain and dependency revisions
  artifacts.json  size and SHA-256 of every tested binary
  ctest.xml       the JUnit report of the test run

with a record.json beside the architectures (the run, its URL and when the
evidence was retained). The binaries themselves are not kept: their hashes
are, and the release reproduces them from the source.

Usage:
  python scripts/retain_milestone_evidence.py --milestone MP-0010 --run <id>
"""

import argparse
import datetime
import importlib.util
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "check_test_evidence", ROOT / "scripts/check_test_evidence.py")
assert SPEC is not None and SPEC.loader is not None
CHECK = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECK)

ARCHITECTURES = ("x86", "x64", "arm64")
KEPT = ("context.json", "artifacts.json", "ctest.xml")
REPOSITORY = "Thewafflication/wfc"


def retain(bundle, architecture, revision, target):
    """Checks one downloaded bundle and copies its evidence into target.

    bundle is the folder the artifact was downloaded to: it holds
    test-results/<architecture>/ and build/windows-<architecture>-debug/Debug/.
    """
    evidence = bundle / "test-results" / architecture
    binaries = bundle / "build" / f"windows-{architecture}-debug" / "Debug"
    CHECK.verify(evidence, binaries, revision, architecture)
    target.mkdir(parents=True, exist_ok=True)
    for name in KEPT:
        shutil.copyfile(evidence / name, target / name)


def write_record(folder, milestone, revision, run, url, architectures):
    record = {
        "schemaVersion": 1,
        "milestone": milestone,
        "sourceRevision": revision,
        "run": run,
        "url": url,
        "architectures": list(architectures),
        "retainedAt": datetime.datetime.now(datetime.timezone.utc)
        .strftime("%Y-%m-%dT%H:%M:%SZ"),
    }
    (folder / "record.json").write_text(
        json.dumps(record, indent=2) + "\n", encoding="utf-8")


def gh(*arguments):
    return subprocess.run(("gh",) + arguments, check=True,
                          capture_output=True, text=True).stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--milestone", required=True)
    parser.add_argument("--run", required=True)
    parser.add_argument("--repository", default=REPOSITORY)
    parser.add_argument("--output", type=Path,
                        default=ROOT / "evidence" / "milestones")
    args = parser.parse_args()
    try:
        run = json.loads(gh("run", "view", args.run, "--repo",
                            args.repository, "--json",
                            "headSha,conclusion,url"))
        CHECK.require(run["conclusion"] == "success",
                      f"run {args.run} did not succeed")
        revision = run["headSha"]
        folder = args.output / args.milestone / revision
        with tempfile.TemporaryDirectory() as scratch:
            for architecture in ARCHITECTURES:
                bundle = Path(scratch) / architecture
                gh("run", "download", args.run, "--repo", args.repository,
                   "--name", f"wfc-{architecture}-debug-{revision}",
                   "--dir", str(bundle))
                retain(bundle, architecture, revision, folder / architecture)
        write_record(folder, args.milestone, revision, args.run, run["url"],
                     ARCHITECTURES)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError,
            CHECK.ET.ParseError) as error:
        print(f"[FAIL] milestone evidence: {error}", file=sys.stderr)
        return 1
    print(f"[PASS] retained the evidence of {revision} in {folder}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
