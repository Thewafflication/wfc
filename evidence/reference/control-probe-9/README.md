# Control probe 9: the dates, months, bold days and clicks of MonthView

**Content type:** Reference evidence

`control-probe-2` compares the properties of a MonthView one by one. This probe
selects dates and ranges from code, leaves the range of dates, shows several
months, answers `GetDayBold`, and clicks, drags and presses keys. The control
is made by `Controls.Add` and answers through `ObjectEvent`, so the project
references no OCX and builds without elevation. The mouse and the keys are
window messages to the control of the probe itself.

`capture/control-probe.txt` is the answer of Visual Basic 6 (313 lines) and
`control-probe.txt.provenance.json` next to it records how it was made.

```powershell
python -B scripts/run_vb6_probe.py --make evidence/reference/control-probe-9/ControlProbe9.vbp evidence/reference/control-probe-9/capture/control-probe.txt
```

The sources need CRLF line endings for Visual Basic 6 to read them.

## What it showed

- **From code** nothing raises `SelChange`. The errors are those of the OCX:

  | Error | When |
  | --- | --- |
  | 380 | `Day`, `Month` or `Year` gives no date, or one after `MaxDate` |
  | 35770 | a range that leaves the dates or is longer than `MaxSelCount` |
  | 35772 | `MinDate` before 1753 |
  | 35773 | `Value` before `MinDate`; `DayBold` of a day that is not shown |
  | 35774, 35775 | `MaxDate` below `MinDate`, `MinDate` above `MaxDate` |
  | 35776, 35777 | `MonthRows` or `MonthColumns` outside 1 to 12, more than 12 months |
  | 35778 | `Value` after `MaxDate` |
  | 35779, 35781, 35783 | `Day`, `Month`, `Year` with `MultiSelect` |
  | 35785, 35786 | `SelEnd`, `SelStart` without `MultiSelect` |

- **Month and Year** never change the day: `Month = 2` on the 31st is error 380.
- **A range**: `SelStart` after the end, or `SelEnd` before the start, leaves
  that one day. `Value` drops the range. `MaxSelCount` cannot go below the days
  that are selected.
- **The time** of a date stays in `Value`, `MinDate` and `MaxDate`. `Week`,
  `DayOfWeek` and a click drop it.
- **The days shown** start with at least one day of the month before and end six
  weeks from the start of the last month. `VisibleDays` after them is error 380.
  A date that is not shown scrolls as little as possible.
- **MonthRows and MonthColumns** start at January when there are as many months
  as the number of the month of `Value`; otherwise the first month stays.
- **GetDayBold** asks for all the days shown when the months or their number
  change, and when `MultiSelect` changes. The days lose their bold then.
- **HitTest** takes the units of the form and gives the date 0 off the days.
- **A click** without `MultiSelect` raises `SelChange` and `DateClick` when the
  button is let go. With it, `SelChange` comes with the press and with each day
  the mouse reaches, and `DateClick` with the first day at the end. `SelChange`
  runs with the new dates in place.
- **Cancel** in `SelChange` only undoes a click without `MultiSelect`, and only
  after `DateClick`.
- **A double click** raises `DblClick`, `DateDblClick`, `MouseUp` and `DateClick`
  again; without `MultiSelect`, `SelChange` too.
- **A title button** moves the selection to the same day of the new month, with
  `SelChange`. `ScrollRate` is the number of months.
- **A cancelled press**, which happens when another window takes over while the
  button is held, ends without `MouseUp` and `Click`, and so does the real
  release. Without `MultiSelect` nothing is selected; with it the days reached
  stay and `DateClick` follows. A release without a press raises nothing, and
  each button counts for itself: the right button and the second press of a
  double click hold the mouse too (the `interrupt` group).
- **Keys** raise `SelChange`, never `DateClick`. Return and Space do nothing.

## Where WFC differs

`TC-MP0010-control-probe-9-interpret` and `-native` check every line but the two
in `known-differences.txt`. A title button that reaches `MaxDate` gives the
original a date after `MaxDate`, and it raises `SelChange` again with every
click. WFC selects `MaxDate` and raises `SelChange` once.

The program of another window can take over while the probe runs, as happens on
a CI machine. The probe notices that (the foreground window changed, the press
does not hold the mouse, or a release raised no `MouseUp`) and runs the group of
lines again, up to ten times. It remembers where the days are, so that a try
is short. The tests also run it on a desktop of its own
(`tests/private_desktop.cpp`), where no other window can take over.

A title button that stays pressed scrolls again by a timer, in both. The probe
presses and releases it at once so the answer does not depend on the time.

The probe does not cover `MonthBackColor` and the other colours, the menu of
months in the title, or dragging a range out of the calendar.
