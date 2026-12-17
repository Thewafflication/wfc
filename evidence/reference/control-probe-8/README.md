# Control probe 8: UpDown with its buddy, and the callback fields of DTPicker

**Content type:** Reference evidence

`control-probe-2` compares the properties of an UpDown without a buddy and of
a DTPicker. This probe clicks the arrows, attaches buddies, answers the
callback events of a DTPicker and presses keys in its fields. The controls are
made by `Controls.Add` and answer through `ObjectEvent`, so the project
references no OCX and builds without elevation. The arrows and keys are window
messages to the controls of the probe itself.

`capture/control-probe.txt` is the answer of Visual Basic 6 and
`control-probe.txt.provenance.json` next to it records how it was made. The
command line may name one group (`buddy`); without one, every group runs.

```powershell
python -B scripts/run_vb6_probe.py --make evidence/reference/control-probe-8/ControlProbe8.vbp evidence/reference/control-probe-8/capture/control-probe.txt
```

The sources need CRLF line endings for Visual Basic 6 to read them.

## What it showed

- **An arrow** steps when it is pressed, with `Change`, and raises `UpClick`
  or `DownClick` when it is let go. `Change` comes at the end of the range too,
  where `Value` stays, but not with an `Increment` of 0 or an empty range.
- **The step** depends on the remainder of `Value` divided by `Increment`. From
  a multiple it is one `Increment`; from another value the step goes on by what
  the multiple lacks (4 by 3 gives 9). The same rule with negative values does
  not end on a multiple (-12 by 5 gives -4). It stops at the end of the range.
- **Wrap** goes round from the end itself only: 8 by 4 in a range to 10 gives
  10, the next click 0.
- **Max below Min** is a range that counts down: the up arrow goes to `Max`.
- **From code** every write of `Value` raises `Change`, also of the same value;
  `Min` and `Max` raise it when they move `Value`.
- **The buddy** gets a new `Value` while `SyncBuddy` is True, but not when
  `SyncBuddy`, `BuddyProperty` or `BuddyControl` is set. `Value` never reads the
  buddy; an arrow does before it steps. The text is converted as `CLng` does
  it, and what is no number is 0.
- **Reading** `BuddyControl` gives the name of the control and `BuddyProperty`
  an empty string. A name the form or the buddy does not have is error 380;
  without a buddy, `SyncBuddy` True and `BuddyProperty` are error 35754.
- **AutoBuddy** takes the control before the UpDown in the tab order, or the
  one after it when there is none. Setting `BuddyControl` makes it False.
- **The place**: an attached UpDown is 17 pixels wide and as high as its buddy,
  which gives up those 17 pixels at the side `Alignment` names. Both get their
  own size back when they part. Moving the buddy does not move the UpDown.
- **Callback fields** are runs of `X` outside quotes. A new `CustomFormat` asks
  `FormatSize` of every field and then `Format` of every field; `Refresh` and a
  new date ask `Format`. A key in a field raises `KeyDown`, `CallbackKeyDown`,
  `Change` when the program moved the date, and `KeyUp`.
- **From code** a DTPicker raises no `Change`, whatever it sets.

## Where WFC differs

`TC-MP0010-control-probe-8-interpret` and `-native` check every line but the one
in `known-differences.txt`: the original asks for the `Format` of the fields
again when the selection moves to another field. WFC asks when the format or
the date changes and on `Refresh`.

A picker that loses the focus keeps its selected field in the original. The
system's date picker, which WFC uses, gives it up, so a key message sent to a
picker without the focus does not change the date. Typing never does that, but
the window of another program can take the focus while the probe runs: it then
presses the keys again.

The probe does not cover an UpDown as the buddy of another one, a buddy in a
control array, or what a form file with a buddy does while it loads.
