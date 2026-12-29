# MSWINSCK (Winsock control): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

Existing cases cover surface, state rules, loopback and registration. The
behaviour is measured with Visual Basic 6 (`control-probe-4`, `-7` and `-11`)
and the few differences are listed. WFC programs and the COM objects of the
DLL share one engine with sockets and events (2026-12-28). See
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
   the order of the events are done (`control-probe-7`), and so are the socket
   options, ports, `Bind` and arguments (`control-probe-11`), the sockets
   and events of COM objects outside a form, and large transfers, quick answers
   and the error texts for COM clients (`control-probe-12`).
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
