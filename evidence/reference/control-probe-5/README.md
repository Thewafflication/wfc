# Control probe 5: the intrinsic controls

**Content type:** Reference evidence

The properties of the intrinsic controls of Visual Basic 6 (VB6.OLB) and of
the form itself were measured under Visual Basic 6 SP6 (MP-0010 WP-3, decision
D1). For each scalar property of Form, PictureBox, Label, TextBox, Frame,
CommandButton, CheckBox, OptionButton, ComboBox, ListBox, HScrollBar,
VScrollBar, Timer, DriveListBox, DirListBox, FileListBox, Shape, Line and
Image, the probe reads the default, then sets a value and reads it back. The
values are Booleans, whole numbers from -1 to 99, Singles, colours and
Strings. A result is `<TypeName>:<text>` or `err<number>`. The answers are in
`vb6-reference.txt` (2,915 property lines and 16 event lines).

Each control sits alone on a form that is loaded but never shown. The drive,
directory and file lists show a folder, `lists`, that the probe makes next to
itself: one subfolder and two files. `hDC`, `Path`, `FileName` and `Drive`
depend on the machine, and `LinkMode` starts a DDE conversation, so they are
not probed.

`scripts/New-ControlProbe.ps1 -Library vb` writes the project into this
folder (the generated files are not committed). The properties come from
`../vb-6.0-type-library.json`. The intrinsic controls need no OCX, so the
project builds without elevation:

```powershell
pwsh -NoProfile -File scripts/New-ControlProbe.ps1 -Library vb -Output <folder>
VB6.EXE /make <folder>\ControlProbe5.vbp /outdir <folder>\vb6out
```

Run `ControlProbe5.exe` in that folder; it appends to `control-probe.txt`
next to itself. Setting `ComboBox.Height`, `ComboBox.TopIndex`,
`DriveListBox.Height` and `ListBox.Columns` on a hidden form hangs the exe
(24 `= hang` lines). After each hang, the exe was stopped, the label it
reported in `current.txt` was recorded as `= hang`, and the exe was run again.

The probe then runs the event order of two forms, `frmEvA` (two text
boxes) and `frmEvB` (none), from `events/`: load, show, focus moves with
`SetFocus` (and a `Validate` that cancels), a second form, hide and show
again, an unload that `QueryUnload` cancels, unload, and the release of the
form variable. Each step records the events its statements raised as one
line `Events | <step> | order = <events>` (16 lines). `Paint` is not
recorded. Form B stays visible while A is hidden: a program that hides its
only window loses the foreground, and then Windows activates nothing.

Some answers depend on the machine of the measurement: the height that the
form adds to `ClientHeight` (the caption and borders of the Windows theme, 585
twips here) and the sizes that `MS Sans Serif` offers to `FontSize`.

## Where WFC differs

`known-differences.txt` lists the labels that WFC still answers differently;
`TC-MP0002-control-probe-5-interpret` checks every other line. When first
measured, 948 property lines and 11 of the 16 event steps differed. WP-3
fixed the defaults, the ranges that raise 380, positions and sizes in twips,
the tab order, `Visible` on a hidden form, the text and list answers, and
the whole event order. The 194 lines left (all of them properties) are:

- sizes and fonts that come from the machine: the form's frame (its
  `Left`, `Top`, `Width`, `Height` and `ScaleWidth`, and its smallest
  size), the smallest size of each control and the height a combo box or
  list box takes from its font (`Height`, `Width`), the sizes
  `MS Sans Serif` offers (`FontSize`: 39);
- a `FontName` that no installed font has (`abc`: 13), which is error 380 in
  VB6. WFC takes it, so that a program also runs on a machine (or under Wine)
  that lacks one of its fonts;
- the `= hang` lines (`ComboBox.Height` and `TopIndex`,
  `DriveListBox.Height`, `ListBox.Columns`), which WFC answers; for `TopIndex`
  `../control-probe-6` has the answer of VB6, which WFC gives;
- the drives of the machine (`ListIndex` and `ListCount` of the DriveListBox:
  6) and what depends on the folder of the run and on a visible page
  (`ListIndex` and `TopIndex` of the DirListBox: 3);
- `RightToLeft`, which a Windows without a right-to-left language refuses
  (12): WFC accepts it everywhere and shows it as a bidirectional Windows
  does (the owner's decision, 2026-12-03);
- `WindowState` of a hidden form, which stays 0 (2); `DataChanged` after
  the probe of `DataField` (4); `TabStop` of a lone OptionButton (1).
