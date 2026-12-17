# MSWINSCK (Winsock control): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

Existing cases cover surface, state rules, loopback and registration, but
per-member parity is unmeasured. Documented gaps include asynchronous name
resolution, byte-array transfers and events; standalone COM objects do not
provide actual sockets. See
[compatibility](../../lib/wfc-mswinsck/COMPATIBILITY.md),
[roadmap](../../lib/wfc-mswinsck/ROADMAP.md) and
[requirements](../../lib/wfc-mswinsck/requirements/).

## Work sequence

1. **Baseline:** verify the target identity and class factory; reconcile
   conflicting compatibility and roadmap claims. Map each member, event,
   state and error to evidence or an explicit gap.
2. **Reference:** compare TCP and UDP connection, data, state transitions,
   event order, errors and edge cases against the Microsoft control.
3. **Close gaps:** byte arrays, name resolution and its states, SendProgress and
   the order of the events are done (`control-probe-7`); socket options remain.
   Implement socket and event behavior for the supported COM hosting scope.
4. **Interoperability:** test a Microsoft-compiled client, activation and
   registration restoration, WFC programs and loopback regression cases.
5. **Evidence:** document supported networking and platform limits; complete
   traceability, CI and package records.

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
