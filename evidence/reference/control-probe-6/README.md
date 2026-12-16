# Control probe 6: controls that hold something, on a visible form

**Content type:** Reference evidence

The generated control probes 1 to 5 set each property of an empty control on a
form that is never shown. Three kinds of answers were missing there: ranges
that depend on what a control holds (`SortKey`, `TopIndex`, `ListIndex`, the
selection of an ImageCombo), run-time errors that the container showed as a
message box (the `= hang` lines of `ShowTips`, `HotTracking`, `Orientation`,
`Center` and `BackStyle`), and errors that depend on another property
(`MaxSelCount` without `MultiSelect`). This probe asks them with controls made
by `Controls.Add`, so the project references no OCX and builds without
elevation.

`capture/control-probe.txt` is the answer of Visual Basic 6 (247 lines) and
`control-probe.txt.provenance.json` next to it records how it was made;
`scripts/vb6_probe_record.py` checks that the file is the one recorded. The
command line may name one group (`combo`); without one, every group runs.

```powershell
python -B scripts/run_vb6_probe.py --make evidence/reference/control-probe-6/ControlProbe6.vbp evidence/reference/control-probe-6/capture/control-probe.txt
```

## What it showed

- **ListView.SortKey** is 0 or the index of a column header that exists;
  another value is error 380. The key stays with its column when a header
  before it is removed and becomes 0 when its own column goes.
- **ImageCombo**: a control made by `Controls.Add` has its name as text.
  `Text` clears the selection, a selected item selects its whole text, and
  `SelText` leaves the caret behind the new text. `SelStart` moves only the
  start: the end of the selection stays and the start cannot pass it, so
  `SelStart = 1` on a fresh text changes nothing. A negative `SelLength` acts
  as `EM_SETSEL` does. The focus does not matter for this.
- **CommonDialog.FontName** takes the name of an installed font in any letter
  case, or an empty name. Another name, also one that Windows substitutes
  (`Helv`, `MS Shell Dlg`), leaves the property as it was, without an error.
  `FileTitle` and `hDC` are error 383.
- **Set at design time only**: `ShowTips` of TabStrip, Toolbar and StatusBar
  and `HotTracking` of TabStrip are error 383; `Orientation` of UpDown and
  `Center` and `BackStyle` of Animation are error 382, for every value.
- **MonthView.MaxSelCount** below 1 is error 380; any other value without
  `MultiSelect` is error 35784.
- **Lists**: `TopIndex` stops at a full page, is 380 outside the items, and
  survives changes of the items. `List(n)` outside the items reads an empty
  text. `List(-1) = x` is ignored. `Selected` and `ItemData` are error 381.
- **DirListBox**: `ListCount` counts the subfolders; `ListIndex` and `List`
  use -1 for the folder itself and lower numbers for its parents, up to the
  drive. `TopIndex` counts every line from the drive at 0.

## Where WFC differs

`TC-MP0010-control-probe-6-interpret` and `-native` run the probe with real
windows (`--gui`) and check every line. `known-differences.txt` holds one
label: `@MS Gothic` is a font of the machine of the capture that other
machines may not have. The headless host has no visible page, so there
`TopIndex` does not stop at a full page.
