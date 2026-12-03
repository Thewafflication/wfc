# MSCOMCTL (Windows Common Controls): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

The compatibility inventory lists nine classes, 421 members and 118 events;
per-member behavior remains unmeasured. The compatibility document and the
registration code and roadmap disagree about class-factory availability.
[Compatibility](../../lib/wfc-mscomctl/COMPATIBILITY.md),
[roadmap](../../lib/wfc-mscomctl/ROADMAP.md),
[tests](../../lib/wfc-mscomctl/tests/README.md), and
[MP-0010](../MP-0010-compatibility-closure.md) provide the starting evidence.

## Work sequence

1. **Baseline:** resolve the factory documentation against implementation and
   tests; inventory members, events, persistence and hosting paths by evidence.
2. **Reference:** compare defaults, properties, errors, events and rendering
   against the target Microsoft control. Include ProgressBar orientation and
   fill (REQ-0026), and preserve reproducible fixtures and differences.
3. **Close gaps:** prioritize confirmed mismatches, evaluator integration,
   image-list drawing and overlays, ListView hover, and real input event paths.
   Coordinate the shared control work with MP-0010 WP-6 and WP-10.
4. **Interoperability:** verify activation, registration restoration and a
   Microsoft-typelib client. Foreign-container hosting is deferred for WFC
   1.0; any expanded scope requires a separate decision.
5. **Evidence:** connect requirements to tests and publish measured results,
   explicit variances, platform results and package readiness.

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
