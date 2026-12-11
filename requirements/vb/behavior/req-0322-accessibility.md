# REQ-0322 — Forms and controls for screen readers

**Content type:** Project requirement

**Status:** Implemented

**Source:** Compatibility profile 1.0 (forms and controls); measured with a
Visual Basic 6 EXE, 2026-12-11

## Scope

What Microsoft Active Accessibility (and, through it, UI Automation) reports
of the windows of a WFC program. Windows itself reports the standard controls.

Visual Basic 6 adds nothing to that: a screen reader does not see a Label,
Image, Shape or Line of a VB6 program. WFC tells more, and a program's own
behaviour does not change by it.

## Requirement

- A Label is a text, and names the TextBox after it.
- A visible Image and Shape are graphics, a visible Line is a separator; they
  are children of the Form, PictureBox, Frame or UserControl they are drawn
  in, with their place on the screen. An Image is named by its `ToolTipText`.
  A disabled one is unavailable.
- A CommandButton, CheckBox, OptionButton or PictureBox without a caption is
  named by its `ToolTipText`.
- The items of a ListBox with check boxes (`Style = 1`) are check boxes with
  their state; a screen reader can check one, which raises `ItemCheck`.
- A FlatScrollBar is a scroll bar and reports its value as the system's scroll
  bar does, in percent. A DTPicker is a combo box with its date, a MonthView
  reports the selected days.
- The close button of a full-screen program is a button named "Close".
- A check or a value that changes is announced (`NotifyWinEvent`).
- Nothing of this runs, and `oleacc.dll` is not loaded, until a program asks.

## Verification

**Method:** Test

**References:** `TC-MP0004-win32-host` reads the objects as a screen reader
does (label `accessibility`). `TC-MP0010-gui-image-clicks` covers the place of
an Image that moves. The audit read one form with every intrinsic control
and one with the common controls through both interfaces.

## Relationships

- **Derived from:** `REQ-0001`
- **Depends on:** `REQ-0112`, `REQ-0125`
- **Conflicts with:** None known

## Implementation Record

`src/ui/win32_access.inc`: an object around the system's own for the windows
named above, and names given through dynamic annotation.

## Known limits

- An Image without a `ToolTipText`, a Shape and a Line have no name: they have
  no text a user could be told.
- The tips of Toolbar buttons, tabs and panels, and the name of a Toolbar
  button that has only a `ToolTipText`: the window host shows them and a
  screen reader reads the button by its tip (`TC-MP0004-win32-host`), but
  `wfc-mscomctl` does not pass the `ToolTipText` of its items to the host
  yet (a prepared change, held for the owner).
- UI Automation (not Active Accessibility) reports a DTPicker and a MonthView
  as a pane without a value.
- The text-mode host has no such support; a Winelib build compiles it, but it
  was not tried there.
