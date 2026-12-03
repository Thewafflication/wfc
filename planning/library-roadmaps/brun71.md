# BRUN71 (BASIC PDS 7.1 runtime): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

The library implements several text-mode features, but its compatibility
record says behavior has not been checked against BRUN71 under DOS. This is a
separate track outside the WFC VB6 1.0 claim. See
[compatibility](../../lib/wfc-brun71/COMPATIBILITY.md),
[roadmap](../../lib/wfc-brun71/ROADMAP.md) and
[MP-0010](../MP-0010-compatibility-closure.md).

## Work sequence

1. **Define scope:** distinguish text-mode completion from graphics screens
   and the PDS UI Toolbox; record host differences and owner decisions.
2. **Reference:** establish a reproducible DOS reference environment and
   compare screen, keyboard, input, printing, sound, errors and control flow.
   Map each rule to evidence or a documented unknown.
3. **Close text-mode gaps:** prioritize input editing, native and interpreter
   key traps, background PLAY and error/default-type mismatches found by the
   probes; add regression fixtures for each correction.
4. **Expand if in scope:** plan graphics and the toolbox as separate increments
   with representative real PDS programs and reference comparisons.
5. **Evidence:** verify standalone and WFC integration, platform CI and
   traceability; update compatibility and release records.

## Completion gate

- Every in-scope requirement and API behavior has a status, a test or reference
  evidence link, and any variance has an owner-approved disposition.
- Reference environment, binary versions and test results are recorded. A
  member table or successful build alone does not establish behavior parity.
- Local verification uses x64; x86 and ARM64 results come from CI. Standalone
  and WFC integration paths are covered where claimed.
- Compatibility, requirements, test traceability and release records agree
  with the verified implementation. Release and platform scope remain subject
  to the library owner's decisions.
