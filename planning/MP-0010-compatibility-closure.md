# MP-0010 — Compatibility Closure Candidate

**Content type:** Milestone work plan
**Status:** Baselined 2026-12-02 (owner decisions D1 to D3 of the triage)
**Target baseline:** 0.10.0
**Planned period:** 2026-12-02 through milestone closeout
**Inherited baseline:** MP-0009 closeout (`MP-0009-closeout.md`), `master` at
the `0.9.0` release
**Owner:** Project maintainer
**Approval:** Scope from the
[requirement triage](MP-0010-requirement-triage.md), decisions of 2026-12-02

## Objective and Scope

Feature development for the 1.0 profile ends here. At the exit of this
milestone every 1.0 feature is verified or carries an approved variance,
removal or deferment, there is no unresolved release-gate defect, and the exact
`1.0.0` candidate baseline is nominated
([roadmap](roadmap-1.0.md), MP-0010).

In scope: the 50 class B requirements and the profile-level items of the
triage; the intrinsic-control reference probe that verifies the class A\*
requirements; the status records of every class A, A\* and C requirement; the
open items of the closed side plan
[Distribution, Libraries and Command Line](distribution-and-libraries.md); the
full verification suites; the user, compatibility, deployment and migration
documentation; a reproducible release candidate.

Out of scope: the class C items (deferred beyond 1.0 by the owner, see below),
the BASIC PDS 7.1 library `wfc-brun71` (its own plan and versions), and the
debugger of ADR-0013 (developer tooling outside the compatibility claim; its
work continues on its own track).

### Inherited (do not redo)

The interpreter, the native compiler on three architectures, `wfc-vbrun` with
all 635 exports, the OCX libraries and their property probes, the installer
and command line of the side plan, and the language and library probes
(`REQ-0313`–`REQ-0320`).

## Decisions Taken at Baseline

| # | Decision | Effect on this plan |
| --- | --- | --- |
| D1 | WFC conformance tests verify a behaviour requirement; VB6 probes are added only for intrinsic-control defaults and event order | One probe work package (WP-3); the 46 A\* requirements need no probe each |
| D2 | The B and C calls of the triage stand as proposed | The work packages below; the C list below |
| D3 | The distribution plan is closed without a milestone number | Its open items are WP-9 |

### Deferred beyond 1.0 (class C, decision D2)

| Item | Requirement | 1.0 behavior to document |
| --- | --- | --- |
| OLE container: object creation, linking, insert/paste-special dialogs, in-place activation | `REQ-0129` | container shell stores its properties; creating an object reports a documented diagnostic |
| A WFC `UserControl` or OCX library control hosted by a foreign container (`IOleObject`, `IViewObject`) | `REQ-0294`, `REQ-0328`, `wfc-mscomctl` `COMPATIBILITY.md` | a project of `Type=Control` is an `.ocx` since 2026-12-31; the controls of the libraries work inside WFC programs only |
| Per-monitor DPI | profile, forms | system DPI awareness (variance) |
| `RightToLeft` | `REQ-0112` (part) | property stored, layout left-to-right (variance) |
| WCRT-linked smoke for x64/ARM64 | `REQ-0138` | WCRT used only by the opt-in Windows 2000 runtime |
| Windows 2000 runtime | side plan (owner, 2026-11-01) | opt-in `--target win2000` stays as is |
| Object and p-code engines of `msvbvm60.dll` | `wfc-vbrun` `REQ-0002` (approved 2026-11-18) | WFC compiles such programs from source |
| BASIC PDS 7.1 runtime | `wfc-brun71` `REQ-0001`–`REQ-0011` | outside the VB6 1.0 claim |

Earlier deferrals stand: DDE (`REQ-0130`), the `Data` control and DAO/Jet
(`REQ-0062`, `REQ-0128`), `UserDocument` (`REQ-0066`), OLE1 conversion and
WinHelp display (compatibility profile, 2026-10-09).

## Work Breakdown and Sequence

Work packages in order. Each lands through the commit gate as one or more
increments with tests and a work-log row; requirement statuses change in the
same commit as the evidence.

| WP | Outcome | Requirements and items | Size | Completion condition |
| --- | --- | --- | --- | --- |
| WP-1 | Status records closed for class A | 37 main (landed with this plan); 18 in the libraries (`wfc-vbrun` 6, `wfc-mscomctl` 9, `wfc-mscomctl2` 1, `wfc-comdlg32` 1, `wfc-mswinsck` 1), each in its own repository, then the submodule pointers | S | Done 2026-12-02 (see the triage's Progress) |
| WP-2 | VBA and `stdole` surfaces checked like the controls | VBA member table generated from `vba-6.0-type-library.json` and a test that every member resolves in the interpreter and the native compiler (`REQ-0069`–`REQ-0094`); `MacScript` as VB6 answers on Windows; `IFont` and `IPicture` methods, `SaveAsFile`, `Render` on a real DC, unqualified `stdole` constants (`REQ-0095`, `REQ-0096`, `REQ-0098`); the CommonDialog member table compared with its type library (`wfc-comdlg32` `REQ-0002`) | S + S | 30 requirements `Implemented`; Done 2026-12-02 (30) |
| WP-3 | Intrinsic-control reference probe (D1) | a `control-probe-5` for the intrinsic controls: defaults, set/read back, and the event order of load, show, focus, validate, unload, built with `VB6.EXE /make` and compared by a `TC-MP0002-*` test | M | the 12 main A\* behaviour rows `Implemented`; differences fixed or listed; Done 2026-12-03 (11; `REQ-0321` keeps its Print-dialog gap) |
| WP-4 | The Win32 host applies what the evaluator stores | `WindowState`, `ControlBox`, `MinButton`/`MaxButton`, `StartUpPosition`, `ShowInTaskbar`, `Moveable`, `AutoShowChildren`, MDI menu merging (`REQ-0110`); z-order (`REQ-0111`); `ToolTipText`, `MousePointer`/`MouseIcon` (`REQ-0112`); `UseMnemonic` (`REQ-0117`); TextBox selection, `PasswordChar`, `MaxLength`, `HideSelection` (`REQ-0118`); `MaskColor` (`REQ-0120`, `REQ-0121`); checkbox list style, `ItemCheck`, `IntegralHeight` (`REQ-0122`); attribute filters (`REQ-0126`); `WindowList` (`REQ-0127`) | M + M | GUI tests per property; 10 requirements `Implemented`; Done 2026-12-03 (10; `RightToLeft` shown as a bidirectional Windows does, the owner's decision) |
| WP-5 | Language and platform calls | `AddressOf` callbacks in the interpreter and the three back ends (new requirement); floating-point `Declare` arguments on x64/ARM64 (`REQ-0307`); `GetObject` with a moniker | L + S + S | corpus and native tests; `REQ-0307` known limits removed; Done 2026-12-03 (`AddressOf` recorded in `REQ-0307`, not a new requirement; limits left: `ByVal` `Single`/`Double` callback parameters, 32 procedures of at most 10 parameters, the Windows 2000 runtime) |
| WP-6 | Components, persistence and OCX leftovers | real OLE drag and drop between processes (`REQ-0114`); MSCOMCTL binary persistence in `.frx` and `OleObjectBlob` (`REQ-0115`); `UserControl` events `InitProperties`, `WriteProperties`, `AmbientChanged`, `EnterFocus`/`ExitFocus`, `AccessKeyPress`, `AsyncRead*`; `ObjectEvent`; `ImageList.Draw` and overlays, ListView hover (`wfc-mscomctl` `REQ-0036`, `REQ-0041`); several months of MonthView, flat FlatScrollBar (`wfc-mscomctl2` `REQ-0003`, `REQ-0002`) | M + M + S + S | requirements `Implemented`; `REQ-0292`–`REQ-0294` closed; Done 2026-12-11 |
| WP-7 | Accessibility | audit with Accessibility Insights or Inspect; names and roles for windowless controls (Label, Image, Shape, Line) and owner-drawn controls; a test that reads them | M | accessibility suite in the gate; Done 2026-12-11 (`REQ-0322`; the manual screen-reader pass belongs to WP-12) |
| WP-8 | Engineering records | gitlink/baseline agreement check (`REQ-0132`); negative warning-policy fixture (`REQ-0134`); dependency-direction check (`REQ-0135`); evidence schema check (`REQ-0137`); environment identity per reference set (`REQ-0139`); requirements for `wfc-adodb` | S + S | 5 requirements `Implemented`; `wfc-adodb` in the inventory |
| WP-9 | Open items of the closed side plan | key and mouse events of a COM client (ADR-0010); operator and library edge cases (`Mid` with a Null length, `Format` pictures, `Left` of a number, `Sin` last digit); the install script's PATH, Start menu and registry parts run on a clean Windows machine or VM; Windows 2000 recorded as deferred | S + S + XS | tests or recorded variances |
| WP-10 | Known differences dispositioned | every line of `known-differences*.txt` of the probes (`control-probe` 27, `-2` 28, `-3` 11, `-4` 1, `statement-probe`, `argument-probe`) fixed or recorded as a variance; the A\* library rows `Implemented` | M | no undispositioned difference |
| WP-11 | Compatibility profile and documentation | `compatibility-profile-1.0.md` approved (it is still `Proposed`) with every variance, removal and deferment of this plan; user guide, compatibility statement, deployment (install, static/dynamic linking, libraries) and migration guide; per-library `COMPATIBILITY.md` current | M | documents reviewed against the implementation |
| WP-12 | Release candidate | the suites below green; release-gate defects resolved; nondeterminism removed; reproducible candidate built twice with identical hashes; readiness record; `1.0.0` candidate commit nominated; closeout record | M | exit criteria pass |

WP-2 to WP-10 may run in parallel sessions where their files do not overlap
(WP-4 and WP-6 both touch `src/ui/win32_host.cpp` and run one after the
other). WP-11 starts with WP-2 and is finished after WP-10. WP-12 is last.

## Verification Suites (WP-12)

| Suite | What runs | Where |
| --- | --- | --- |
| Regression | full `ctest` (interpreter and native corpus, unit tests, GUI tests) | local x64; CI x86, x64, ARM64 |
| Reference conformance | every `TC-MP0002-*-probe-*` test, including those the commit gate skips | local x64, run by hand |
| Real projects | the `tests/vb6games` games, the MP-0008 project corpus, the WERM port tests (`tools/Run-WermVb6Tests.ps1`), the legacy x86 corpus of `wfc-vbrun` | local x64; CI x86 |
| Architecture | the dependency-direction check of WP-8 | gate |
| Accessibility | the test of WP-7 and one manual screen-reader pass | local |
| Performance | the performance matrix of MP-0009 against `0.9.0` | local release build |
| Security | static analysis (MSVC `/analyze` or CodeQL), dependency and license review, signing of the packages | CI |
| Static analysis | clang-format and WSP style (gate), the analysis above | gate, CI |
| Recovery | install, upgrade from `0.9.0`, uninstall; rebuild of the candidate from a fresh `git clone --recurse-submodules` | clean machine or VM |

## Requirement and Verification Allocation

The per-requirement allocation is the
[triage table](MP-0010-requirement-triage.md#requirement-rows): class A rows to
WP-1, the VBA and `stdole` rows to WP-2, the intrinsic behaviour rows to WP-3
and WP-4, the component rows to WP-6, the foundation rows to WP-8, the A\*
library rows to WP-10. The 13 `Accepted` requirements (`REQ-0284`–`REQ-0295`,
`REQ-0303`) become `Implemented` when the work packages that name them are
done, or are split.

## Roles and Review

| Role | Assignment | Responsibility or independence condition |
| --- | --- | --- |
| Owner | Project maintainer | Scope, variances, candidate nomination |
| Reviewer | Documented approved exception (single-maintainer project) | Review requirement records and the readiness record |
| Verifier | Project maintainer | Execute and retain build/test evidence |

## Risks and Controls

| Risk | Impact | Planned control | Owner or trigger |
| --- | --- | --- | --- |
| `AddressOf` needs callable thunks in three back ends and the interpreter | Largest item; may delay the gate | Start it early (WP-5 in parallel with WP-2/3); x64 first, then x86 and ARM64 in CI | WP-5 |
| Host fidelity changes break GUI tests or games | Regressions | GUI test per property; games played after WP-4 | WP-4 |
| Probes need the elevated VB6 for OCX controls | Slow measurement | WP-3 uses intrinsic controls only, which build without elevation | WP-3 |
| New defects from real projects late in the milestone | Gate slips | Run the real-project suite after each work package, not only in WP-12 | every WP |
| Several sessions land at once | Gate contention | one commit gate at a time (`AGENTS.md`) | every WP |

## Estimate and Forecast

Forecast 40–60 increments: WP-5 (`AddressOf`) and WP-4/WP-6 dominate. Replan
after WP-4.

## Execution and Evidence

- Local x64 debug configure, build and CTest per `AGENTS.md`; x86 and ARM64 are
  validated by GitHub Actions.
- Progress is recorded in `work-log-mp-0010.md` (created with the first
  increment); triage rows are updated as requirements close.

## Exit Criteria

| Criterion | Required evidence | Gate | Status |
| --- | --- | --- | --- |
| Every 1.0 requirement `Implemented` or with an approved variance, removal or deferment | triage table, requirement records, compatibility profile | Required | Open |
| The suites above pass on the required matrix | CI and local evidence | Required | Open |
| No unresolved release-gate defect or nondeterminism | issue list, flaky-test record | Required | Open |
| User, compatibility, deployment and migration documentation complete | WP-11 documents | Required | Open |
| Reproducible candidate and readiness record; `1.0.0` candidate nominated | two identical builds, readiness record | Required | Open |

## Change Control

A new requirement, or a change of class in the triage, needs the owner's
decision recorded in the triage. Replan when a work package runs more than
twice its size.

## References

- [Roadmap to 1.0.0](roadmap-1.0.md)
- [Requirement triage](MP-0010-requirement-triage.md)
- [1.0 compatibility profile](compatibility-profile-1.0.md)
- [Closed side plan: Distribution, Libraries and Command Line](distribution-and-libraries.md)
- [MP-0009 closeout](MP-0009-closeout.md)
