# REQ-0137 — Repeatable test and evidence dispatch

**Content type:** Project requirement

**Status:** Proposed

**Source:** MP-0001 test and evidence objective

## Requirement

WFC shall expose automated tests through CTest, assign stable test identifiers
and requirement/milestone labels, report failures with actionable diagnostics,
and retain sufficient structured context to reproduce each milestone gate,
including source revision, dependency revisions, toolchain, target, commands,
results, and artifact identities.

## Rationale

Passing output without its inputs and environment cannot support a durable
compatibility or release decision.

## Verification

**Method:** Inspection and test

Run the applicable CTest preset, inspect its registered tests and labels, and
validate a generated evidence record against the controlled evidence schema.

## Relationships

- **Derived from:** MP-0001 verification stage
- **Depends on:** REQ-0132 and REQ-0133
- **Conflicts with:** None known

## Tailoring

Local exploratory output may be transient, but no milestone gate may be closed
without the controlled evidence defined by the test strategy.

## Implementation Record

CTest dispatch, stable names, labels, and failure output exist. GitHub Actions
retains JUnit results, runner and dependency context, CTest failure output, and
SHA-256 identities for Debug binaries and symbols per architecture. Successful Windows
Debug jobs now validate the v1 bundle with `scripts/check_test_evidence.py`:
context and manifest must identify the same source and target, the test report
must contain results with no failures, and collected file sizes and hashes
must match the binaries. The checker has portable fixture tests, and it
accepted the bundles of GitHub Actions
[run 48698475577](https://github.com/Thewafflication/wfc/actions/runs/48698475577);
`scripts/retain_milestone_evidence.py` keeps the evidence of a milestone
closeout beyond the 14 days of GitHub Actions: it downloads the Debug bundles
of the closing run, checks each again against its binaries, and copies
`context.json`, `artifacts.json` and `ctest.xml` of every architecture with a
`record.json` (run, URL, time) into
`evidence/milestones/<milestone>/<revision>/` (about 750 KB; the binaries
are identified by their hashes). Tested by
`tests/engineering/test_retain_milestone_evidence.py` and once against the
green run 48867232590 of 3f06f9c; a milestone's own evidence is retained at
its closeout. GitHub Actions
[run 33142252890](https://github.com/Thewafflication/wfc/actions/runs/33142252890)
verified the complete retained-evidence path for x86, x64, and native ARM64.
