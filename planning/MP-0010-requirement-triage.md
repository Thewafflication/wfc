# MP-0010 — Requirement Triage for the 0.10.0 Gate

**Content type:** Verification record (requirement inventory)
**Status:** Baselined — owner decisions D1 to D3 recorded 2026-12-02
**Milestone:** MP-0010 — Compatibility Closure Candidate (`0.10.0`),
[roadmap](roadmap-1.0.md)
**Date:** 2026-12-02

## Purpose

The `0.10.0` exit gate requires every 1.0 feature to be verified or to carry an
approved variance, removal or deferment. This record takes every requirement
whose status is still `Proposed` (97 in `requirements/`, 69 in the library
submodules under `lib/`), compares it with the code, tests and reference
evidence on `master` at `0a3491b`, and proposes a class for each.

## Classes

| Class | Meaning | Action |
| --- | --- | --- |
| **A** | Already met: implemented and verified by the method the requirement names. | Status becomes `Implemented` with the evidence linked. |
| **A\*** | Implemented and covered by WFC tests, but the requirement asks for a VB6 reference result that was never measured. | `Implemented` once the owner accepts the verification bar of decision D1; otherwise a probe is added in MP-0010. |
| **B** | Needed for 1.0 and not yet met. | Work package of the 0.10.0 plan; size in the "Left" column. |
| **C** | Candidate for variance, removal or deferment beyond 1.0. | Owner decision; recorded in the compatibility profile. |

Sizes: **XS** about a day, **S** two or three days, **M** about a week,
**L** several weeks. A `-` means nothing is left.

## Summary

| Where | A | A\* | B | C | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| `requirements/` | 37 | 12 | 46 | 2 | 97 |
| `lib/wfc-vbrun` | 6 | 0 | 0 | 1 | 7 |
| `lib/wfc-mscomctl` | 9 | 25 | 2 | 0 | 36 |
| `lib/wfc-mscomctl2` | 1 | 4 | 2 | 0 | 7 |
| `lib/wfc-comdlg32` | 1 | 4 | 1 | 0 | 6 |
| `lib/wfc-mswinsck` | 1 | 1 | 0 | 0 | 2 |
| `lib/wfc-brun71` | 0 | 0 | 0 | 11 | 11 |
| **All** | **55** | **46** | **51** | **14** | **166** |

Of the 46 B rows in `requirements/`, 26 are the VBA API contracts
(`REQ-0069`–`REQ-0094`), which share one small work package: every member
already resolves, but the inspection method needs a VBA member table and a
test like the one the VB controls have. The real work is concentrated in the
forms and controls rows and in the profile-level items below.

What the inventory found, in short:

- **The VB class API contracts are met.** `REQ-0037`–`REQ-0068` ask for the
  members, DISPIDs and signatures of the type library, and the control tables
  are generated from that type library and checked for drift by
  `TC-MP0004-ui-tables-current`. They stayed `Proposed` only because no one
  updated them.
- **The evaluator models more than the Win32 host shows.** Several properties
  are stored and read back correctly but never reach the window: a TextBox's
  selection, `PasswordChar` and `MaxLength`; a form's `WindowState`,
  `ControlBox`, `MinButton`/`MaxButton`, `StartUpPosition` and
  `ShowInTaskbar`; `ToolTipText`; `MousePointer`; a Label's `UseMnemonic`.
  These are common in real programs and are the largest group of B gaps.
- **No behaviour requirement has a VB6 reference probe for intrinsic
  controls.** The MSComctl, MSComCtl2, CommonDialog and Winsock libraries
  have property probes (`control-probe` 1 to 4); the intrinsic controls have
  only WFC tests. Hence the A\* class and decision D1.
- **`AddressOf` is not supported at all**, in the interpreter or the native
  compiler. It is part of the VB6 language and carried as open from MP-0008
  and MP-0009, but no requirement names it.

## Profile-Level Items Without a Proposed Requirement

The gate covers the whole 1.0 profile, not only the `Proposed` files. These
items came out of the closeout records, the compatibility profile and the
WERM port, and have no `Proposed` requirement of their own.

| Item | Source | Current state | Proposed class | Left |
| --- | --- | --- | --- | --- |
| `AddressOf` callbacks (subclassing, `EnumWindows`, timers) | profile "language"; MP-0008/0009 carry-over | done in WP-5, interpreter and compiled code (`TC-MP0010-addressof`, `-native`) | - | - |
| Floating-point `Declare` arguments on x64/ARM64 | `REQ-0307` known limits; carry-over | done in WP-5 (`TC-MP0010-declare-floats`) | - | - |
| Accessibility (names and roles for screen readers) | profile "forms and controls"; roadmap suites | done in WP-7 (`REQ-0322`; `TC-MP0004-win32-host` reads them as a screen reader does) | - | - |
| Per-monitor DPI | MP-0004 deferral | system DPI only | C (variance: system DPI) or B | M |
| `UserControl` events `InitProperties`, `WriteProperties`, `AmbientChanged`, `EnterFocus`/`ExitFocus`, `AccessKeyPress`, `AsyncRead*` | `REQ-0294` (Implemented), `REQ-0064` | done in WP-6 (corpus 266, 268, 269 and 271) | - | - |
| A WFC `UserControl` or OCX library control in a foreign container (`IOleObject`, `IViewObject`) | `REQ-0294`, `REQ-0328`, `COMPATIBILITY.md` of `wfc-mscomctl` | UserControls done (`Type=Control`, 2026-12-31); library controls in-project only; `DllGetClassObject` refuses MSComctl controls | C | L |
| `ObjectEvent` of `VBControlExtender` | `REQ-0068`, `REQ-0293` | done in WP-6 (corpus 270) | - | - |
| `GetObject` with a moniker (`"winmgmts:"`) | WERM port #10 | done in WP-5: monikers bound already; the errors now match VB6 (`TC-MP0002-corpus-265-getobject-moniker`) | - | - |
| Known differences of the reference probes (`control-probe` 27, `-2` 28, `-3` 11, `-4` 1; `statement-probe`, `argument-probe`) | `evidence/reference/*/known-differences*.txt` | listed, not dispositioned | B: fix, or record each as a variance | M |
| Operator and library edge cases (`Mid` with a Null length, `Format` pictures, `Left` of a number, `Sin` last digit) | open item of the distribution plan | open | B | S |
| `wfc-adodb` has no requirements | `lib/wfc-adodb` | library works (WERM port) but is not in the inventory | B (write requirements) or C (outside the profile) | S |
| Install script's PATH, Start menu and registry parts | open item of the distribution plan | tested with `-FilesOnly` only | B (run on a clean machine or VM) | XS |
| Windows 2000 runtime | open item of the distribution plan | deferred by the owner, 2026-11-01 | C (already decided) | - |
| ADR-0010: key and mouse events of a COM client | open item of the distribution plan | open | B | S |

The 13 `Accepted` requirements (`REQ-0284`–`REQ-0295`, `REQ-0303`) were
accepted as first increments; each becomes `Implemented` when the B items
above that name it are done, or is split.

## Decisions

Recorded here as the owner answers; the 0.10.0 plan is written from them.

| # | Question | Recommendation | Owner decision |
| --- | --- | --- | --- |
| D1 | Verification bar for behaviour requirements (the 46 A\* rows) | WFC conformance tests suffice; add VB6 probes only for intrinsic-control defaults and event order, which run headless with `VB6.EXE /make` | Accepted as recommended (owner, 2026-12-02) |
| D2 | The B and C calls of this table and of the profile-level items | As proposed | Accepted as proposed (owner, 2026-12-02); per-monitor DPI and the WFC control in a foreign container are C, accessibility and `wfc-adodb` requirements are B |
| D3 | The two documents named MP-0010 | Close `MP-0010-distribution-and-libraries.md` as a completed side plan without a milestone number and carry its open items into the 0.10.0 plan | Accepted (owner, 2026-12-02): renamed `distribution-and-libraries.md`, closed; open items are WP-9 of `MP-0010-compatibility-closure.md` |

## Progress

- **WP-1 (2026-12-02):** the 37 class A requirements of this repository and
  18 of the libraries are `Implemented`: `wfc-vbrun` 6 (`1aef4e0`),
  `wfc-mscomctl` 9 (`9683ef1`), `wfc-mscomctl2` 1 (`9f281ba`),
  `wfc-comdlg32` 1 (`6d80fcc`), `wfc-mswinsck` 1 (`2f4616b`). Checking the
  evidence moved `wfc-comdlg32` `REQ-0002` from A to B: its member table is
  written by hand and nothing compares it with the type library (WP-2).
- **WP-2, VBA in the interpreter (2026-12-02):** `tests/corpus/255-vba-surface.bas`,
  generated by `scripts/New-VbaSurfaceProbe.ps1` from
  `evidence/reference/vba-6.0-type-library.json`
  (`TC-MP0010-vba-surface-current` fails when the evidence changes), uses
  every VBA constant and member. All
  128 constants matched. Fixed: `MacScript` and `VarPtr` were missing (both
  now raise error 5, as `MacScript` does in VB6 on Windows; a real `VarPtr`
  address moves to WP-5 with `AddressOf`), `GetObject(, class)` refused its
  empty first argument, and `Date = x` / `Time = x` assigned a variable
  instead of setting the clock (13 for a bad value, 70 when refused, as
  VB6). Not fixed: `Calendar = vbCalHijri` (stored, but Format ignores it)
  and `Calendar = 5` (VB6 raises 5).
- **WP-2, VBA in the native compiler (2026-12-02):**
  `tests/native/88-vba-surface.bas` (generated with the corpus probe) runs
  the same uses natively and matches the interpreter;
  `tests/native/89-vba-statements.bas` checks the values. Fixed: `Reset`,
  `Date = x`, `Time = x` and `Calendar = x` (now run by the shared runtime),
  assignment to `Err.Number`, `Source`, `Description`, `HelpFile` and
  `HelpContext` (a new runtime service, `error_assign`), `Err.LastDllError`,
  and a multi-dimensional array passed to `IsArray`, `TypeName`, `VarType`
  or copied into a Variant (error 13 before). `REQ-0069`-`REQ-0094` are
  `Implemented`; `REQ-0074` records the `Calendar` difference and
  `REQ-0079` the `VarPtr` one.
- **WP-2, stdole (2026-12-02):** measured with VB6 first
  (`tests/corpus/257-stdole-members`, native `tests/native/90-stdole`).
  Fixed in both engines: `As IFont` and `As IPicture`; a project that
  references `stdole2.tlb` no longer swaps the runtime's font and picture
  objects for real OLE ones reached through IDispatch (which lack the
  `IFont`/`IPicture` members); `SetRatio`, `AddRefHfont`, `ReleaseHfont`,
  `Clone` into its argument; `IPicture.Render` draws on the program's device
  context, `SelectPicture`, `CurDC`, `KeepOriginalFormat`, `SaveAsFile` and
  `Handle` answer through a real OLE picture (`Handle` is now a GDI bitmap);
  `stdole.` qualifies constants natively; `ByVal x` in a call's argument
  list (`ByVal 0&` for an `As Any` parameter), in both engines.
  `REQ-0095`, `REQ-0096`, `REQ-0098` are `Implemented` with their known
  differences recorded.
- **WP-2, CommonDialog (2026-12-02):** `wfc-comdlg32` `492d54d` generates its
  member table from `comdlg32-1.2-type-library.json` (the hand-written one had
  made-up dispatch ids and lacked `_Action` and the `FileTitle`/`hDC` Let
  entries); `TC-MP0010-comdlg32-tables-current` checks it. Measured with VB6
  and fixed (corpus 258): `FileTitle =` and `hDC =` raise 383, reading `Action`
  394, `Action = 0` 380, and `CommonDialog.Object` is the control (it was
  Nothing). Left as a known difference: `hDC` reads 0 where VB6 gives a
  device context. `wfc-comdlg32` `REQ-0002` is `Implemented`. WP-2 is done.
- **WP-3, step 1 (2026-12-02):** `control-probe-5` measures 2,915 property
  lines of the intrinsic controls and the form under VB6
  (`TC-MP0002-control-probe-5-interpret`). 948 lines still differ and are
  listed in its `known-differences.txt`: range checks (380), read-only
  properties at run time (382/383), `Visible` on a hidden form, `TabIndex`,
  form size and font sizes. The event-order part follows.
- **WP-3, step 2 (2026-12-03):** the defaults a `.frm` leaves out (`DrawMode`
  13, `MaxButton`, `ControlBox`, `BorderWidth` 1, `MaskColor`, the window
  colours of the edit and list controls, opaque `Label`, ...) and the ranges
  that raise 380 (`DragMode`, `Appearance`, `BorderStyle`, `Alignment`,
  `MousePointer`, `DrawMode`, ...) as VB6 answers them: 501 lines differ.
- **WP-3, step 3 (2026-12-03):** positions in twips are whole numbers, a size
  is at least one pixel and a negative one raises 380, `TabIndex` renumbers
  the tab order (a place past the end is the last), and a control with a
  window reads `Visible = False` while its form is not shown (confirmed with
  a startup form's `Form_Load`; corpus 173 corrected): 301 lines differ.
- **WP-3, step 4 (2026-12-03):** `FontSize` 0 or less, an empty `FontName`,
  a `PasswordChar` of more than one character, a control's `LinkTopic`
  without `|` and `ScaleWidth`/`ScaleHeight` 0 raise 380; `SelStart`,
  `SelLength` and `SelText` stay inside the text; `ListCount` is an Integer;
  `ListBox.Text =` selects the matching item; a CommandButton's `Value` is
  False again after its Click; an empty `Pattern` is `*.*`: 225 lines differ.
- **WP-3, step 5 (2026-12-03):** the event order of two forms (16 steps,
  `evidence/reference/control-probe-5/events`). VB6 raises no `Validate` for
  `SetFocus` in code, moves activation and focus between forms with
  LostFocus, Deactivate, Activate and GotFocus, raises no `Resize` when a
  hidden form is shown again, and raises `Terminate` when the form variable
  is released, not at `Unload`. WFC differs in 11 of the 16 steps (listed).
- **WP-3, step 6 (2026-12-03):** `Form_Terminate` is raised when the last
  reference to an unloaded form goes (`Set Form1 = Nothing`), no longer at
  `Unload`: 7 event steps differ.
- **WP-3, step 7 (2026-12-03):** WFC keeps the active form: showing a form
  moves the activation (LostFocus, Deactivate, Activate, GotFocus of the
  control that had the focus, or of a form without controls), hiding or
  unloading the active form activates the last other form shown, a hidden
  form shown again raises no `Resize`, and `SetFocus` in code raises no
  `Validate`. All 16 event steps are those of VB6; 225 property lines still
  differ.
- **WP-3 done (2026-12-03):** `REQ-0106` to `REQ-0109`, `REQ-0113`,
  `REQ-0116`, `REQ-0119`, `REQ-0123` to `REQ-0125` and `REQ-0131` are
  `Implemented`, verified by `control-probe-5`; the 225 lines left depend on
  the machine (fonts, system metrics, the form's frame), hang VB6, or are
  small and listed in the probe's README. `REQ-0321` (Printer) is not an
  intrinsic-control row and keeps its own gap (the real Print dialog).

## Requirement Rows

Library requirements are numbered within their own repository. The MSComctl
behaviour requirements were renumbered when they moved to `lib/wfc-mscomctl`
(old number + 7); the MP-0006 coverage matrix uses the old numbers.

### Main repository (`requirements/`)

| Requirement | Title | Class | Evidence found | Gap | Left |
| --- | --- | --- | --- | --- | --- |
| `REQ-0037` | VB PictureBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0038` | VB Label API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0039` | VB TextBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0040` | VB Frame API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0041` | VB CommandButton API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0042` | VB CheckBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0043` | VB OptionButton API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0044` | VB ComboBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0045` | VB ListBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0046` | VB HScrollBar API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0047` | VB VScrollBar API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0048` | VB Timer API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0049` | VB Printer API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0050` | VB Form API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0051` | VB Screen API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0052` | VB Clipboard API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0053` | VB DriveListBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0054` | VB DirListBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0055` | VB FileListBox API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0056` | VB Menu API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0057` | VB MDIForm API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0058` | VB App API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0059` | VB Shape API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0060` | VB Line API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0061` | VB Image API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0063` | VB OLE API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0064` | VB UserControl API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0065` | VB PropertyPage API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0067` | VB Global API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0068` | VB VBControlExtender API contract | A | generated member table `src/ui/control_tables.cpp` (`scripts/New-UiControlTables.ps1` from `evidence/reference/vb-6.0-type-library.json`); `TC-MP0004-ui-tables-current` | - | - |
| `REQ-0069` | VBA ErrObject class API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0070` | VBA Collection class API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0071` | VBA Strings module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0072` | VBA Conversion module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0073` | VBA FileSystem module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0074` | VBA DateTime module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0075` | VBA Information module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0076` | VBA Interaction module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2); `MacScript` is missing (probe VB6's answer on Windows) | S (shared) |
| `REQ-0077` | VBA Math module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0078` | VBA Financial module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0079` | VBA _HiddenModule module API contract | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0080` | VBA VbVarType values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0081` | VBA VbMsgBoxStyle values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0082` | VBA VbMsgBoxResult values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0083` | VBA VbFileAttribute values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0084` | VBA VbStrConv values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0085` | VBA VbDayOfWeek values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0086` | VBA VbFirstWeekOfYear values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0087` | VBA VbIMEStatus values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0088` | VBA VbAppWinStyle values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0089` | VBA VbCompareMethod values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0090` | VBA VbCalendar values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0091` | VBA VbDateTimeFormat values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0092` | VBA VbTriState values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0093` | VBA VbCallType values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0094` | VBA Constants values | B | all members resolve in the interpreter and native compiler (names checked against the type library); behaviour measured by `library-probe`, `statement-probe`, `format-probe` (`REQ-0316`, `REQ-0318`-`REQ-0320`) | no VBA member table: the inspection method needs one generated from `vba-6.0-type-library.json` plus a test that every member resolves (WP-2) | S (shared) |
| `REQ-0095` | stdole StdFont API contract | B | `StdFont` complete as an object (corpus 175, `REQ-0291`) | `IFont` methods `SetRatio`, `AddRefHfont`, `ReleaseHfont` | XS |
| `REQ-0096` | stdole StdPicture API contract | B | `StdPicture` object, `LoadPicture`, `Handle`, `Type` | `SelectPicture`, `SetHdc`, `SaveAsFile`; `Render` against a real DC | S |
| `REQ-0097` | stdole picture persistence functions | A | `LoadPicture`/`SavePicture` (corpus 175, `REQ-0291`) | - | - |
| `REQ-0098` | stdole constants contract | B | qualified constants | unqualified `Unchecked`, `Gray`, `Monochrome`, `VgaColor` (OLE_TRISTATE, LoadPictureConstants) | XS |
| `REQ-0106` | Form instance and load lifecycle | A* | corpus 151-163; `REQ-0289`; `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0107` | Form visibility, ownership, and modality | A* | corpus 151-163; `TC-MP0004-win32-host`; `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0108` | Form query, unload, and termination | A* | corpus 151-163 (`QueryUnload`, `Unload`, `Terminate`); `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0109` | Activation, focus, validation, and key preview | A* | corpus 151-163 (focus, `Validate`, `KeyPreview`); `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0110` | Form window geometry, state, and MDI behavior | A | geometry, MDI children, `Arrange` (corpus 167, `TC-MP0004-gui-mdi`) | - (since WP-4: `WindowState`, `ControlBox`, `MinButton`/`MaxButton`, `StartUpPosition` 1 and 2, `ShowInTaskbar`, `Moveable`, `AutoShowChildren`, MDI activation order and menu merging; corpus 264, `TC-MP0004-win32-host`) | - |
| `REQ-0111` | Control containment, lookup, and control arrays | A | containment, `Controls`, `Controls.Add`, control arrays; z-order and `ZOrder` since WP-4 (`TC-MP0004-gui-zorder`, `TC-MP0004-win32-host`) | a Label's text stays above Shapes (its window) | - |
| `REQ-0112` | Common intrinsic-control state and interaction | A | common state modelled by the evaluator; `ToolTipText`, `MousePointer`/`MouseIcon`, `Screen.MousePointer` and `RightToLeft` applied by the host since WP-4 (`TC-MP0004-win32-host`) | - | - |
| `REQ-0113` | Form and PictureBox coordinate and drawing behavior | A* | `REQ-0290`, `REQ-0291`, corpus 160-166, drawing work of MP-0008/0010 (#57, #58); `control-probe-5` | per-monitor DPI is a profile item (WP-6) | - |
| `REQ-0114` | Manual and OLE drag-and-drop behavior | A | manual and OLE drag and drop, within and between programs (corpus 168, 185, 186, 272; `evidence/reference/ole-drag`) | - | - |
| `REQ-0115` | Form and intrinsic-control persistence | A* | `.frm`/`.frx` loading, `PropertyBag`, form header writer (`REQ-0292`), designer-saved state of the common controls as the original controls read it (corpus 277, wfc-mscomctl `REQ-0016`) | an `OleObjectBlob` is not read but reported (`WFC0293`); the form designer saves no nodes or list items | - |
| `REQ-0116` | PictureBox container and presentation behavior | A* | corpus 160-166, `AutoRedraw`, `Picture`, `Image`; `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0117` | Label caption and mnemonic behavior | A | caption, alignment, `AutoSize`, `WordWrap`; `UseMnemonic` since WP-4 (corpus 260, `TC-MP0004-win32-host`) | - | - |
| `REQ-0118` | TextBox editing and selection behavior | A | text, `Change`, `MultiLine`, `Locked`; selection and options applied by the host since WP-4 (`TC-MP0004-gui-textbox`, `TC-MP0004-win32-host`) | - | - |
| `REQ-0119` | Frame containment and option grouping | A* | frame containment and option grouping (corpus 151-159); `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0120` | CommandButton activation behavior | A | `Default`/`Cancel`, `Value`, pictures (corpus 172); `DownPicture`, `DisabledPicture`, `MaskColor`/`UseMaskColor` since WP-4 (corpus 261, `TC-MP0004-win32-host`) | - | - |
| `REQ-0121` | CheckBox and OptionButton selection behavior | A | selection and grouping (corpus 151-159); graphical pictures by state and `MaskColor` since WP-4 (corpus 261) | - | - |
| `REQ-0122` | ListBox and ComboBox item and selection behavior | A | items, `ListIndex`, `ItemData`, `MultiSelect`, `Sorted`; check boxes, `ItemCheck` and `IntegralHeight` since WP-4 (corpus 263, `TC-MP0004-win32-host`) | - | - |
| `REQ-0123` | Horizontal and vertical ScrollBar behavior | A* | range, `Change`/`Scroll` (corpus 151-159); `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0124` | Timer scheduling behavior | A* | corpus, `TC-MP0004-gui-timer`; `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0125` | Image, Shape, and Line presentation behavior | A* | corpus 160-166; `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0126` | Drive, directory, and file list behavior | A | drive, directory and file lists (corpus 170); attribute filters since WP-4, measured from VB6 (corpus 262) | - | - |
| `REQ-0127` | Menu hierarchy and command behavior | A | menus, popup menus, accelerators; `WindowList` since WP-4 (`TC-MP0004-win32-host`) | - | - |
| `REQ-0129` | Intrinsic OLE container behavior | C | container shell: property storage only | no OLE object creation, linking, insert/paste-special dialogs or in-place activation (`OleCreate*` absent) | L |
| `REQ-0131` | Common intrinsic-control data binding | A* | generic binding for class sources (corpus 171); DAO/Jet excluded; `control-probe-5` | listed in `control-probe-5` | - |
| `REQ-0132` | Controlled WSP and WCRT dependencies | B | `check_dependency_pins.py` compares the approved WSP and WCRT commits with the staged root gitlinks in lint | Implemented (WP-8); positive and negative Git index tests | - |
| `REQ-0133` | Reproducible native build matrix | A | `CMakePresets.json` x86/x64/ARM64; GitHub Actions builds every preset from a clean checkout | - | - |
| `REQ-0134` | Strict compile policy | B | Negative fixture registered in Windows CTest; GCC and Windows CI checks passed | Winelib warning-policy disposition | XS |
| `REQ-0135` | Component and dependency boundaries | B | Semantic boundary guard and injected year, form lookup, and trace flag | Implemented (WP-8); verified in Windows CTest | - |
| `REQ-0136` | Minimal source-to-result vertical slice | A | `wfc --eval`; the two named CTest tests | - | - |
| `REQ-0137` | Repeatable test and evidence dispatch | B | Debug evidence validator, its fixture tests, and its first Windows CI runs | Retain release-candidate evidence | S |
| `REQ-0138` | WCRT-linked target proof | C | WCRT is linked only by the opt-in Windows 2000 runtime (`wfcw2k.exe`) | no WCRT consumer for x64/ARM64; goes with the Windows 2000 deferment | S |
| `REQ-0139` | VB6 reference-probe harness | B | probe generators `scripts/New-*Probe.ps1`; 13 reference sets in `evidence/reference/`; `TC-MP0002-*-probe-*` compare WFC with them | IDE capture and validation available locally; real Windows comparison, prior-set provenance and compiled-probe capture pending | XS |
| `REQ-0140` | Core expression execution subset | A | precedence parser and typed evaluator; unit and CLI tests | - | - |
| `REQ-0141` | Module statement and variable subset | A | module statements, variables; unit and CLI tests | - | - |
| `REQ-0306` | Implicit loop variables and default-property assignment | A | corpus `197-implicit-loop-variables`, `198-default-property-assignment` | - | - |
| `REQ-0307` | Calling `Declare`d DLL routines | A | corpus 199, 239, native 78; `Single` and `Double` since WP-5 (`TC-MP0010-declare-floats`) | - | - |
| `REQ-0321` | Printer and Printers reach the Windows printers | A* | `src/ui/printer_device.cpp`, `gdi_draw.cpp`; tests of `e3a7edd` | the real Print dialog not exercised by hand | XS |

### `lib/wfc-vbrun`

| Requirement | Title | Class | Evidence found | Gap | Left |
| --- | --- | --- | --- | --- | --- |
| `wfc-vbrun REQ-0001` | VB6 runtime binary identity and loader contract | A | loader identity; `TC-MP0009-vbrun*` | - | - |
| `wfc-vbrun REQ-0002` | VB6 execution-engine and hosting exports | C | 58 hosting exports implemented | object and p-code engines deferred (approved 2026-11-18, MP-0009 closeout) | - |
| `wfc-vbrun REQ-0003` | VB6 compiler-helper export ABI | A | every export called by a test (row #59) | - | - |
| `wfc-vbrun REQ-0004` | VB6 language-runtime service exports | A | every export called by a test (row #59) | - | - |
| `wfc-vbrun REQ-0005` | VB6 member and memory helper exports | A | every export called by a test (row #59) | - | - |
| `wfc-vbrun REQ-0006` | VB6 native numeric support exports | A | x87 cases; x86 sequences run in CI | - | - |
| `wfc-vbrun REQ-0007` | VB6 runtime export-directory layout | A | export directory checked against `msvbvm60-6.0-runtime.json` | - | - |

### `lib/wfc-mscomctl`

| Requirement | Title | Class | Evidence found | Gap | Left |
| --- | --- | --- | --- | --- | --- |
| `wfc-mscomctl REQ-0001` | TabStrip Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0002` | Toolbar Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0003` | StatusBar Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0004` | ProgressBar Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0005` | TreeView Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0006` | ListView Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0007` | ImageList Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0008` | Slider Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0009` | ImageCombo Automation API contract | A | generated member table `mscomctl_tables.cpp` from `mscomctl-2.0-type-library.json`; `control-probe` (`REQ-0317`) | - | - |
| `wfc-mscomctl REQ-0017` | TabStrip collection and selection | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0010`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0018` | TabStrip layout behavior | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0011`) | row wrapping and overflow spin are the system control's (recorded difference) | - |
| `wfc-mscomctl REQ-0019` | TabStrip pre-selection cancellation | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0012`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0020` | Toolbar button behavior | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0013`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0021` | Toolbar customization | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0014`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0022` | Toolbar state persistence | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0015`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0023` | StatusBar panel model | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0016`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0024` | StatusBar normal and simple modes | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0017`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0025` | ProgressBar range and rendering | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0018`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0026` | ProgressBar orientation and fill style | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0019`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0027` | TreeView hierarchy management | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0020`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0028` | TreeView keyboard navigation | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0021`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0029` | TreeView label editing | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0022`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0030` | TreeView visibility and hit testing | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0023`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0031` | ListView view modes | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0024`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0032` | ListView item and column model | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0025`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0033` | ListView searching and sorting | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0026`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0034` | ListView label editing | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0027`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0035` | ImageList collection and binding | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0028`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0036` | ImageList rendering and composition | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0029`); corpus 278 (pixels of MSCOMCTL.OCX) | - | - |
| `wfc-mscomctl REQ-0037` | Slider value and selection range | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0030`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0038` | Slider input and event timing | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0031`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0039` | Slider ticks and orientation | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0032`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0040` | ImageCombo collection insertion | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0033`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0041` | ListView report presentation options | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0034`); hover selection, hot tracking, column reorder and flat scroll bars by the styles of MSCOMCTL.OCX (`TC-MP0004-win32-host`) | - | - |
| `wfc-mscomctl REQ-0042` | ImageCombo item presentation | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0035`) | no VB6 behaviour probe | - |
| `wfc-mscomctl REQ-0043` | ImageCombo editing lock | A* | corpus 188-195 (MP-0006 coverage matrix); `control-probe` (`REQ-0317`) (was `REQ-0036`) | no VB6 behaviour probe | - |

### `lib/wfc-mscomctl2`

| Requirement | Title | Class | Evidence found | Gap | Left |
| --- | --- | --- | --- | --- | --- |
| `wfc-mscomctl2 REQ-0001` | UpDown control (`MSComCtl2.UpDown`) | A* | corpus 211-221, `control-probe-2` | known differences of `control-probe-2` | - |
| `wfc-mscomctl2 REQ-0002` | FlatScrollBar control (`MSComCtl2.FlatScrollBar`) | A* | corpus 211-221, `control-probe-2`; drawn and driven as MSCOMCT2.OCX does (`TC-MP0004-win32-host`, corpus 284) | - | - |
| `wfc-mscomctl2 REQ-0003` | MonthView control (`MSComCtl2.MonthView`) | A* | corpus 211-221, `control-probe-2`; several months (corpus 284) | - | - |
| `wfc-mscomctl2 REQ-0004` | DTPicker control (`MSComCtl2.DTPicker`) | A* | corpus 211-221, `control-probe-2` | known differences of `control-probe-2` | - |
| `wfc-mscomctl2 REQ-0005` | Animation control (`MSComCtl2.Animation`) | A* | corpus 211-221, `control-probe-2` | known differences of `control-probe-2` | - |
| `wfc-mscomctl2 REQ-0006` | Member table of the type library | A | generated member table from `mscomct2-2.0-type-library.json` | - | - |
| `wfc-mscomctl2 REQ-0007` | Shared library as a COM server | A* | `DllGetClassObject` creates UpDown with its behaviour (row #15) | key and mouse events of a COM client (ADR-0010) | - |

### `lib/wfc-comdlg32`

| Requirement | Title | Class | Evidence found | Gap | Left |
| --- | --- | --- | --- | --- | --- |
| `wfc-comdlg32 REQ-0001` | The library DLL exports, versions and registers | A | library DLL, version, registration tests | - | - |
| `wfc-comdlg32 REQ-0002` | The member table of the CommonDialog class | B | hand-written table `src/comdlg32_tables.cpp`; structure tested by `TC-0002` | the table is not compared with `comdlg32-1.2-type-library.json` (corrected from A during WP-1) | XS |
| `wfc-comdlg32 REQ-0003` | FileTitle and FilterIndex rules | A* | `control-probe-3` (152 lines) | 11 known differences | - |
| `wfc-comdlg32 REQ-0004` | Cancel and the error numbers of the dialogs | A* | `control-probe-3` | 11 known differences | - |
| `wfc-comdlg32 REQ-0005` | Scripted answers stand for the choice of the user | A* | scripted answers in the headless host | - | - |
| `wfc-comdlg32 REQ-0006` | The system dialogs on a Win32 host | A* | system dialogs on the Win32 host | manual check only (the dialogs are modal) | XS |

### `lib/wfc-mswinsck`

| Requirement | Title | Class | Evidence found | Gap | Left |
| --- | --- | --- | --- | --- | --- |
| `wfc-mswinsck REQ-0001` | Winsock control (`MSWinsockLib.Winsock`) | A* | `control-probe-4` (30 lines) | 1 known difference | - |
| `wfc-mswinsck REQ-0002` | Library DLL and registration with Windows | A | library DLL and registration tests | - | - |

### `lib/wfc-brun71`

| Requirement | Title | Class | Evidence found | Gap | Left |
| --- | --- | --- | --- | --- | --- |
| `wfc-brun71 REQ-0001` | Text screen of `SCREEN 0` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0002` | Keyboard and `INKEY$` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0003` | Code page 437 and the Windows console host | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0004` | PDS programs run in WFC | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0005` | `INPUT`, `LINE INPUT` and `INPUT$` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0006` | `PRINT USING` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0007` | `SOUND`, `PLAY`, `BEEP` and `SLEEP` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0008` | Soft keys: `KEY n`, `KEY ON`, `KEY OFF`, `KEY LIST` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0009` | Key trapping: `ON KEY(n) GOSUB`, `KEY(n) ON/OFF/STOP` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0010` | Run-time error messages, `WRITE` and `SCREEN()` | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
| `wfc-brun71 REQ-0011` | VB6 forms in text mode | C | M1-M3 of the BASIC PDS 7.1 library (its own plan) | outside the VB6 1.0 profile; versioned with the library | - |
