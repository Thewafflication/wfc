# Control probe

**Content type:** Reference evidence

The properties of the MSComctlLib controls were measured under Visual Basic 6
(MSCOMCTL.OCX 6.00.8177): for each scalar property of TabStrip, Toolbar,
StatusBar, ProgressBar, TreeView, ListView, ImageList, Slider and ImageCombo
the probe reads the default, and sets a value and reads it back (Boolean, whole
numbers from -1 to 99, Singles, colours, Strings). A result is
`<TypeName>:<text>` or `err<number>`. The answers are in `vb6-reference.txt`
(741 lines); the rules that came out are REQ-0317.

`scripts/New-ControlProbe.ps1` writes the project into this folder (the
generated files are not committed). The properties come from
`../mscomctl-2.0-type-library.json`.

To measure again, compile the project with the VB6 command line as
Administrator (the IDE refuses to load an OCX otherwise) and run the exe:

```powershell
pwsh -NoProfile -File scripts/New-ControlProbe.ps1
VB6.EXE /make ControlProbe.vbp /outdir <folder>
```

Setting `ShowTips` or `HotTracking` hangs the exe of VB6 for TabStrip, Toolbar
and StatusBar; those eight lines are `= hang` in the reference. The exe was
therefore run again after each hang with the probe skipped.

## Where WFC differs

`known-differences.txt` lists the eight `= hang` labels (`ShowTips` and
`HotTracking`); `TC-MP0002-control-probe-interpret` checks every other line.
The hang was the message box of a run-time error: `../control-probe-6` measured
it as error 383, which WFC raises.

The same holds for the probes of the other libraries, whose references are in
`../control-probe-2` (MSCOMCT2.OCX), `../control-probe-3` (COMDLG32.OCX) and
`../control-probe-4` (MSWINSCK.OCX, no differences). Their remaining labels
need no change in WFC:

- `= hang` lines that probe 6 answers with an error WFC raises: `Orientation`
  of UpDown, `Center` and `BackStyle` of Animation (382), `MaxSelCount` of
  MonthView (380 or 35784), `FileTitle` and `hDC` of CommonDialog (383);
- `Day`, `Month`, `Week`, `Year` and `DayOfWeek` of a new MonthView, which are
  those of the day of the run;
- `hDC` of a CommonDialog that has shown no Print dialog: VB6 answers a value
  that means nothing, WFC 0.
