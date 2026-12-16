# MP-0010 Readiness Review

**Status:** Open; not a release or candidate nomination
**Reviewed:** 2026-12-07
**Baseline observed:** WFC master `17bade9`; Gauge32 gitlink `ec2ed57`

This review distinguishes published results from unlanded changes. See the
[milestone plan](MP-0010-compatibility-closure.md) and
[requirement triage](MP-0010-requirement-triage.md) for acceptance criteria.

## Release blocker

[Release ARM64](https://github.com/Thewafflication/wfc/actions/runs/47555403995/job/145784386979)
failed `wfc-gauge32-TC-0002-gauge-automation` at the rejected-range assertion:
one of 784 tests failed. That assertion covers the error code, clamping,
event count, and a rejected minimum change; the log does not identify which
condition failed. A separate Gauge32 test patch identifies the first failure
without changing any expected behavior. GitHub did not authorize the remote
rerun. On an authorized ARM64 job, run the instrumented test before changing
the implementation or declaring the existing failure intermittent.

The [Linux x64 Winelib job](https://github.com/Thewafflication/wfc/actions/runs/47555403995/job/145784387153)
built and ran its smoke test on the baseline. It did not verify the proposed
changes or the Windows x64 commit gate.

### Windows and ARM64 follow-up

The Windows x64 full suite passed **790/790** on WFC `ce502a7`, including
the reference comparisons and submodule tests. The
[Release ARM64 job](https://github.com/Thewafflication/wfc/actions/runs/47971090581/job/147157085476)
still failed one of 786 tests. The Gauge32 diagnostic identified the exact
mismatch: assigning `Value = -1` returned success (`0x0`) instead of VB error
380 (`0x800a017c`). Debug ARM64 and the other build/test jobs passed.

Gauge32 `de2b25d` adapts the signed 32-bit range comparison from the
existing fix branch and exercises both rejected bounds without a spurious
`Change` event. The standalone Windows x64 gate passed. The Release ARM64
test must pass against the updated WFC gitlink before closing this blocker.

**Closed 2026-12-10.** The Release ARM64 job of
[run 48698475577](https://github.com/Thewafflication/wfc/actions/runs/48698475577)
(WFC `855c58a`) passed 793 of 793 tests, the Gauge32 test among them. The
strict-warning fixture, the compiler boundary test and the evidence checker
passed in the Windows jobs of the same run.

## Work packages still open

| Package | What remains |
| --- | --- |
| WP-6 | Nothing; closed 2026-12-11. |
| WP-7 | The manual screen-reader pass, with WP-12. |
| WP-8 | Close the historical provenance gaps and add ADODB requirements (the first fresh capture with a record, compiled with `/make`, is the picture probe of 2026-12-11). The Winelib build is under the warning policy (REQ-0134, 2026-12-11). |
| WP-9 | Done 2026-12-11: COM client key and mouse events (`wfc-mscomctl` 84975e5, `mscomctl-TC-0009-dll`), the clean install and uninstall on fresh Actions runners (`Clean install` jobs, x64 and ARM64), and the library edge cases (picture probe, `LSet` between records, the x87 variance of `Sin`). |
| WP-10 | Every line of the `known-differences` lists is fixed or has a stated reason (2026-12-16): the control differences were fixed with `control-probe-6`, the argument probe has none left, and the READMEs of the control, statement and picture probes say why the rest stays. The owner approves these variances with WP-11. |
| WP-11 | Complete the compatibility, deployment, and migration documentation; record maintainer approval of the 1.0 profile and variances. |
| WP-12 | Run the full matrix and required local suites, retain releasable evidence, reproduce the candidate twice with equal hashes, then nominate the exact commit. |

## Verification of the unlanded WFC patch

- Both staged dependency pins agree with the approved records.
- Twenty-nine portable Python tests passed, including evidence rejection for
  mismatched commits, missing compiler identity, changed binaries, and bad
  test results.
- The IDE provenance runner and validator were exercised with simulated captures; no actual VB6 execution was available.
- The portable compiler harness checked year, form metadata and tracing.
- The clean GCC warning control built; the deprecated fixture produced the
  expected warning-as-error diagnostic.
- No Windows x64 gate, ARM64 diagnostic run, release nomination, or publish
  was performed for these changes.
