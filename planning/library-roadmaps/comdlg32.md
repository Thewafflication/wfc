# COMDLG32 (Common Dialog): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

The member table inventories 69 members but does not establish per-member
behavior. WFC implements dialog behavior; the standalone COM object exposes
properties and methods without functional dialogs. Documentation differs on
factory creation, and the WFC plan retains a Print-dialog reference gap. See
[compatibility](../../lib/wfc-comdlg32/COMPATIBILITY.md),
[roadmap](../../lib/wfc-comdlg32/ROADMAP.md) and
[MP-0010](../MP-0010-compatibility-closure.md).

## Work sequence

1. **Baseline:** confirm reference version and class-factory behavior; map
   properties and methods to implementation, tests and unknowns.
2. **Reference:** probe file, color, font, print and help dialogs, including
   flags, defaults, cancellation, errors and handle behavior. Record the
   Print-dialog difference tracked by MP-0010.
3. **Close gaps:** fix confirmed WFC mismatches. Define reusable dialog host
   interfaces and implement standalone COM behavior within an explicitly
   agreed hosting scope.
4. **Interoperability:** test activation, Microsoft identifiers, registry
   restoration and a reference-compiled client on supported configurations.
5. **Evidence:** disposition every member and publish traceability, known
   differences and package and platform results.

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
