# MSCOMCTL2 (Windows Common Controls-2): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

The type table lists five controls, 214 members and 63 events; it does not
prove behavioral parity. The library compatibility and roadmap documents
conflict on class-factory support, and the README's evaluator coverage needs
reconciliation. See [compatibility](../../lib/wfc-mscomctl2/COMPATIBILITY.md),
[roadmap](../../lib/wfc-mscomctl2/ROADMAP.md) and
[MP-0010](../MP-0010-compatibility-closure.md).

## Work sequence

1. **Baseline:** reconcile documentation with executable behavior and classify
   each member, event, hosting path and existing test by evidence.
2. **Reference:** probe the target control for defaults, errors, event order,
   persistence and appearance; record environment and differential results.
3. **Close gaps:** the flat FlatScrollBar drawing, several MonthView months, the
   buddy of UpDown and the callbacks of DTPicker (`control-probe-8`), the
   dates, errors, `GetDayBold` and events of MonthView (`control-probe-9`), and
   the errors, playback and clicks of Animation (`control-probe-10`) are done;
   next are hosted control events according to probe results. Coordinate with MP-0010 WP-6.
4. **Interoperability:** exercise a Microsoft-typelib client, registration and
   restoration, COM activation and WFC corpus cases.
5. **Evidence:** disposition remaining differences and update compatibility,
   traceability, CI and release records. Follow the submodule's instruction to
   make future library changes in a separate clone.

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
