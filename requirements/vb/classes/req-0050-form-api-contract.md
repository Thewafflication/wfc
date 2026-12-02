# REQ-0050 — VB Form API contract

**Content type:** Project requirement

**Status:** Implemented

**Source:** Installed Visual Basic 6.0 object library (`VB6.OLB`)

## Scope

This requirement applies to the WFC compatibility implementation of the `Form` class on supported Windows targets.

## Requirement

The WFC `Form` class shall expose the properties, methods, and events
listed below with the specified Automation names, member identifiers, access
modes, and parameter and return types. Hidden and non-browsable listed members
are part of the compatibility contract.

## Reference Identity

| Item | Observed value |
| --- | --- |
| Type library | `VB` 6.0, `{FCFB3D2E-A0FA-1068-A738-08002B3371B5}` |
| Reference CLSID | `{33AD4F38-6699-11CF-B70C-00AA0060D393}` |
| Default interface | `_Form`, `{33AD4F39-6699-11CF-B70C-00AA0060D393}` |
| Default event interface | `FormEvents`, `{33AD4F3A-6699-11CF-B70C-00AA0060D393}` |

## Property Inventory

| Property | Access | Type | DISPID | Flags |
| --- | --- | --- | ---: | --- |
| `_Default` | Get | `Object` | 0 | — |
| `ActiveControl` | Get | `Control` | 65588 | — |
| `Appearance` | Get/Let | `Integer` | 65601 | — |
| `AutoRedraw` | Get/Let | `Boolean` | 65568 | — |
| `BackColor` | Get/Let | `Long` | 65539 | — |
| `BorderStyle` | Get/Let | `Integer` | 65570 | — |
| `Caption` | Get/Let | `String` | 65537 | — |
| `ClipControls` | Get/Let | `Boolean` | 65586 | — |
| `ControlBox` | Get | `Boolean` | 65576 | — |
| `Controls` | Get | `Object` | 65594 | — |
| `Count` | Get | `Integer` | 65593 | — |
| `CurrentX` | Get/Let | `Single` | 65555 | — |
| `CurrentY` | Get/Let | `Single` | 65556 | — |
| `DrawMode` | Get/Let | `Integer` | 65567 | — |
| `DrawStyle` | Get/Let | `Integer` | 65563 | — |
| `DrawWidth` | Get/Let | `Integer` | 65564 | — |
| `Enabled` | Get/Let | `Boolean` | 65545 | — |
| `FillColor` | Get/Let | `Long` | 65566 | — |
| `FillStyle` | Get/Let | `Integer` | 65565 | — |
| `Font` | Get/Set | `Font` | 65600 | — |
| `FontBold` | Get/Let | `Boolean` | 65550 | — |
| `FontItalic` | Get/Let | `Boolean` | 65551 | — |
| `FontName` | Get/Let | `String` | 65548 | — |
| `FontSize` | Get/Let | `Single` | 65549 | — |
| `FontStrikethru` | Get/Let | `Boolean` | 65552 | — |
| `FontTransparent` | Get/Let | `Boolean` | 65562 | — |
| `FontUnderline` | Get/Let | `Boolean` | 65553 | — |
| `ForeColor` | Get/Let | `Long` | 65540 | — |
| `HasDC` | Get | `Boolean` | 65578 | — |
| `hDC` | Get | `Long` | 65554 | — |
| `Height` | Get/Let | `Single` | 65544 | — |
| `HelpContextID` | Get/Let | `Long` | 65587 | — |
| `hWnd` | Get | `Long` | 65538 | — |
| `Icon` | Get/Let/Set | `Picture` | 65571 | — |
| `Image` | Get | `Picture` | 65577 | — |
| `KeyPreview` | Get/Let | `Boolean` | 65585 | — |
| `Left` | Get/Let | `Single` | 65541 | — |
| `LinkMode` | Get/Let | `Integer` | 65573 | — |
| `LinkTopic` | Get/Let | `String` | 65572 | — |
| `MaxButton` | Get | `Boolean` | 65574 | — |
| `MDIChild` | Get | `Boolean` | 65584 | — |
| `MinButton` | Get | `Boolean` | 65575 | — |
| `MouseIcon` | Get/Let/Set | `Picture` | 65595 | — |
| `MousePointer` | Get/Let | `Integer` | 65547 | — |
| `Moveable` | Get | `Boolean` | 65610 | — |
| `Name` | Get | `String` | 65536 | — |
| `OLEDropMode` | Get/Let | `Integer` | 65607 | — |
| `Palette` | Get/Let/Set | `Picture` | 65608 | — |
| `PaletteMode` | Get/Let | `Integer` | 65609 | — |
| `Picture` | Get/Let/Set | `Picture` | 65569 | — |
| `RightToLeft` | Get/Let | `Boolean` | 65605 | — |
| `ScaleHeight` | Get/Let | `Single` | 65560 | — |
| `ScaleLeft` | Get/Let | `Single` | 65557 | — |
| `ScaleMode` | Get/Let | `Integer` | 65561 | — |
| `ScaleTop` | Get/Let | `Single` | 65558 | — |
| `ScaleWidth` | Get/Let | `Single` | 65559 | — |
| `ShowInTaskbar` | Get | `Boolean` | 65604 | — |
| `StartUpPosition` | Get | `Integer` | 65606 | — |
| `Tag` | Get/Let | `String` | 65583 | — |
| `Top` | Get/Let | `Single` | 65542 | — |
| `Visible` | Get/Let | `Boolean` | 65582 | — |
| `WhatsThisButton` | Get | `Boolean` | 65602 | — |
| `WhatsThisHelp` | Get | `Boolean` | 65603 | — |
| `Width` | Get/Let | `Single` | 65543 | — |
| `WindowState` | Get/Let | `Integer` | 65546 | — |

## Method Inventory

| Method | Parameters | Returns | DISPID | Flags |
| --- | --- | --- | ---: | --- |
| `Refresh` | `` | `HRESULT` | 131072 | — |
| `Move` | `Left: Single, Top: Variant optional, Width: Variant optional, Height: Variant optional` | `HRESULT` | 131073 | — |
| `SetFocus` | `` | `HRESULT` | 131074 | — |
| `ZOrder` | `Position: Variant optional` | `HRESULT` | 131075 | — |
| `Show` | `Modal: Variant optional, OwnerForm: Variant optional` | `HRESULT` | 131076 | — |
| `Hide` | `` | `HRESULT` | 131077 | — |
| `PrintForm` | `` | `HRESULT` | 131078 | — |
| `PopupMenu` | `Menu: Object, Flags: Variant optional, X: Variant optional, Y: Variant optional, DefaultMenu: Variant optional` | `HRESULT` | 131079 | — |
| `Circle` | `Step: Integer, X: Single, Y: Single, Radius: Single, Color: Long, Start: Single, End: Single, Aspect: Single` | `HRESULT` | 131080 | — |
| `Cls` | `` | `HRESULT` | 131081 | — |
| `Line` | `Flags: Integer, X1: Single, Y1: Single, X2: Single, Y2: Single, Color: Long` | `HRESULT` | 131082 | — |
| `PaintPicture` | `Picture: Picture, X1: Single, Y1: Single, Width1: Variant optional, Height1: Variant optional, X2: Variant optional, Y2: Variant optional, Width2: Variant optional, Height2: Variant optional, Opcode: Variant optional` | `HRESULT` | 131083 | — |
| `Point` | `X: Single, Y: Single` | `Long` | 131084 | — |
| `PSet` | `Step: Integer, X: Single, Y: Single, Color: Long` | `HRESULT` | 131085 | — |
| `Scale` | `Flags: Integer, X1: Variant optional, Y1: Variant optional, X2: Variant optional, Y2: Variant optional` | `HRESULT` | 131086 | — |
| `ScaleX` | `Width: Single, FromScale: Variant optional, ToScale: Variant optional` | `Single` | 131087 | — |
| `ScaleY` | `Height: Single, FromScale: Variant optional, ToScale: Variant optional` | `Single` | 131088 | — |
| `TextWidth` | `Str: String` | `Single` | 131089 | — |
| `TextHeight` | `Str: String` | `Single` | 131090 | — |
| `ValidateControls` | `` | `HRESULT` | 131091 | — |
| `WhatsThisMode` | `` | `HRESULT` | 131092 | — |
| `OLEDrag` | `` | `HRESULT` | 131093 | — |

## Event Inventory

| Event | Parameters | DISPID |
| --- | --- | ---: |
| `Load` | `` | 262150 |
| `DragDrop` | `ByRef Source: Control, ByRef X: Single, ByRef Y: Single` | 262144 |
| `DragOver` | `ByRef Source: Control, ByRef X: Single, ByRef Y: Single, ByRef State: Integer` | 262145 |
| `LinkClose` | `` | 262146 |
| `LinkError` | `ByRef LinkErr: Integer` | 262147 |
| `LinkExecute` | `ByRef CmdStr: String, ByRef Cancel: Integer` | 262148 |
| `LinkOpen` | `ByRef Cancel: Integer` | 262149 |
| `Resize` | `` | 262151 |
| `Unload` | `ByRef Cancel: Integer` | 262152 |
| `QueryUnload` | `ByRef Cancel: Integer, ByRef UnloadMode: Integer` | 262153 |
| `Activate` | `` | 262154 |
| `Deactivate` | `` | 262155 |
| `Click` | `` | 262156 |
| `DblClick` | `` | 262157 |
| `GotFocus` | `` | 262158 |
| `KeyDown` | `ByRef KeyCode: Integer, ByRef Shift: Integer` | 262159 |
| `KeyPress` | `ByRef KeyAscii: Integer` | 262160 |
| `KeyUp` | `ByRef KeyCode: Integer, ByRef Shift: Integer` | 262161 |
| `LostFocus` | `` | 262162 |
| `MouseDown` | `ByRef Button: Integer, ByRef Shift: Integer, ByRef X: Single, ByRef Y: Single` | 262163 |
| `MouseMove` | `ByRef Button: Integer, ByRef Shift: Integer, ByRef X: Single, ByRef Y: Single` | 262164 |
| `MouseUp` | `ByRef Button: Integer, ByRef Shift: Integer, ByRef X: Single, ByRef Y: Single` | 262165 |
| `Paint` | `` | 262166 |
| `Initialize` | `` | -6 |
| `Terminate` | `` | -7 |
| `OLEDragOver` | `ByRef Data: DataObject, ByRef Effect: Long, ByRef Button: Integer, ByRef Shift: Integer, ByRef X: Single, ByRef Y: Single, ByRef State: Integer` | 262169 |
| `OLEDragDrop` | `ByRef Data: DataObject, ByRef Effect: Long, ByRef Button: Integer, ByRef Shift: Integer, ByRef X: Single, ByRef Y: Single` | 262170 |
| `OLEGiveFeedback` | `ByRef Effect: Long, ByRef DefaultCursors: Boolean` | 262171 |
| `OLEStartDrag` | `ByRef Data: DataObject, ByRef AllowedEffects: Long` | 262172 |
| `OLESetData` | `ByRef Data: DataObject, ByRef DataFormat: Integer` | 262173 |
| `OLECompleteDrag` | `ByRef Effect: Long` | 262174 |

## Rationale

The VB object library defines the source-visible form, intrinsic-control, and
run-time service classes required to load and execute VB6 form projects.

## Verification

**Method:** Inspection

**References:** `evidence/reference/vb-6.0-type-library.json`; test case TBD

Inspect the WFC type information and compare every listed member name, DISPID,
access mode, signature, and event. Behavioral compatibility requires separate
requirements and executable VB6 reference tests.

## Relationships

- **Derived from:** MP-0001 compatibility discovery objective
- **Depends on:** WCRT integration and form-runtime architecture decisions
- **Conflicts with:** None known

## Tailoring

A member may be deferred only through an approved compatibility-scope change
that identifies the resulting form or source-compatibility limitation.

## Implementation Record

Verified by inspection: the member table of this class in
`src/ui/control_tables.cpp` is generated by `scripts/New-UiControlTables.ps1`
from `evidence/reference/vb-6.0-type-library.json` and carries every listed
member with its name, member identifier, access mode and parameters;
`TC-MP0004-ui-tables-current` fails when the table and the evidence differ.
Behaviour is covered by the behaviour requirements (`REQ-0106`-`REQ-0131`) and
`REQ-0289`-`REQ-0294`.

Status set by the MP-0010 requirement triage
(`planning/MP-0010-requirement-triage.md`, 2026-12-02).
