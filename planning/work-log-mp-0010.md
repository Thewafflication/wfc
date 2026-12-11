# MP-0010 — Compatibility Closure: Work Log

Plan: [MP-0010](MP-0010-compatibility-closure.md). The earlier work package
history is in the [requirement triage](MP-0010-requirement-triage.md#progress).

Goal-level token usage and elapsed time are `Not reported`.

| Date | Type | Work | Verification |
| --- | --- | --- | --- |
| 2026-12-07 | Construction | WP-8: lint now rejects WSP or WCRT gitlinks that disagree with staged approval records (REQ-0132). | Both project pins and six temporary-index tests pass on Linux. Windows commit gate not run. |
| 2026-12-07 | Construction | WP-8: add negative warning-policy fixture (REQ-0134) and verify the Debug CI evidence bundle before publishing (REQ-0137). | GCC positive/negative fixture passed; 13 Python tests passed. Windows verification pending. |
| 2026-12-07 | Verification | Review master readiness and isolate failing Release ARM64 Gauge32 test to the rejected range checks. | GitHub Actions job 145784386979; targeted rerun denied. Distinct diagnostics prepared in Gauge32, not a behavior change. |
| 2026-12-07 | Construction | WP-8 REQ-0135: inject the clock year, form-member lookup and tracing options; add a semantic dependency lint guard. | Portable compiler boundary harness and 19 engineering tests pass; Windows gate remains pending. |
| 2026-12-07 | Construction | WP-8 REQ-0139: attach machine-readable environment and output identity to new VB6 IDE runs, plus a validation and comparison procedure. | 29 portable tests passed, including ten probe provenance tests; actual Windows/VB6 run pending. |
| 2026-12-08 | Verification | WFC `ce502a7` passed the Windows x64 full release suite; Release ARM64 exposed the exact Gauge32 HRESULT mismatch. | 790/790 locally; one Release ARM64 failure in job 147157085476. |
| 2026-12-08 | Correction | Point WFC at the Gauge32 signed range fix and lower/upper clamp assertions. | Standalone Gauge32 x64 gate passed; integrated ARM64 Release confirmation pending. |
| 2026-12-10 | Verification | Master `855c58a`: warning policy (REQ-0134), compiler boundary (REQ-0135) and evidence validator (REQ-0137) passed on Windows CI; the Gauge32 range fix passed on Release ARM64. | GitHub Actions run 48698475577, all jobs; 793/793 in Release ARM64. |
| 2026-12-10 | Construction | WP-6 REQ-0294: UserControl lifecycle, `AmbientChanged` and a live `Ambient` in VB6's order; events of a control reach the form in compiled code, with `Index`, and not while it loads; `Extender` and the other UserControl members in compiled code. Compiled code clears `Err` at `On Error`, `Resume` and on leaving a handler. | Corpus 266, 267 and 268 equal the traces of VB6 EXEs, interpreted and compiled. |
| 2026-12-10 | Construction | WP-6 REQ-0294: focus and access key events of UserControls, `DefaultCancel`, `CanGetFocus`, tab order through a control, and `UserControl.Member` in its code. | Corpus 269 equals the trace of a VB6 EXE but for one event of its unload, interpreted and compiled. |
| 2026-12-10 | Construction | WP-6 REQ-0293, REQ-0294: `ObjectEvent` of `VBControlExtender`; `AsyncRead` of local files with its events and constants. Events of OCX controls pass the `Index` of an array element. An array variable may get the value of an object in a branch that does not run. | Corpus 270 and 271 equal the traces of VB6 EXEs, interpreted and compiled. |
| 2026-12-11 | Construction | WP-6 REQ-0114: real OLE drag and drop, within a program and between programs, with automatic and manual sources and targets, late data and effects. An unstretched `Image` takes the size of its picture. `As Any` parameters of DLLs take the type of their argument; the last `ByRef` argument before `Else` gets its value back; `Is` compares late-bound with typed objects. `ComboBox`: `SelText`, the selection, `ListIndex` and `Text` follow VB6 (no `Change` for a picked item). | Corpus 272 to 275. The traces of VB6 EXEs (`evidence/reference/ole-drag`) are repeated in a real window, interpreted and compiled; drags between a VB6 EXE and WFC agree in both directions. |
