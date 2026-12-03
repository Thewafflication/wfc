# VBRUN (msvbvm60.dll): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

All 635 named exports are reported implemented and exercised, but export
coverage is not proof of behavior parity. The object and p-code engines are an
approved deferral from the WFC 1.0 profile; original compiled VB6 binaries
are x86. The existing library roadmap includes control-oriented milestones
that need review for applicability. See
[compatibility](../../lib/wfc-vbrun/COMPATIBILITY.md),
[roadmap](../../lib/wfc-vbrun/ROADMAP.md),
[status](../../lib/wfc-vbrun/requirements/implementation-status.md)
and [legacy tests](../../lib/wfc-vbrun/tests/legacy/README.md).

## Work sequence

1. **Baseline:** inventory exports, ordinals, calling conventions, requirements
   and existing reference cases. Classify each behavior as verified, partial,
   unknown or deferred; reconcile the runtime roadmap with its actual scope.
2. **Conformance:** add differential cases for conversion boundaries, error
   numbers, strings, variants and compiled-program ABI. Fix confirmed
   mismatches and link each result to its requirement and test.
3. **Compiled programs:** extend the x86 legacy corpus and error-handler
   coverage. Record current App/Screen and object-lifecycle limitations.
4. **Scope decision:** retain the approved object and p-code deferral unless the
   owner changes it. If included later, plan object, class, form and p-code
   engines separately with original-compiled differential fixtures.
5. **Release evidence:** verify supported platforms and packaging, disposition
   outstanding platform limitations, and update compatibility and traceability.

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
