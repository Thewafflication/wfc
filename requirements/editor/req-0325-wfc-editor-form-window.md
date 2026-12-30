# REQ-0325 — Design view shows the form's window

**Content type:** Project requirement

**Status:** Implemented

## Statement

Design view of WFC Editor shows a form as the window it has when it runs.

- **Frame.** The form has its title bar with caption, icon and buttons, its
  border and its menu bar, as its `.frm` sets them: `Caption`, `Icon`,
  `BorderStyle`, `ControlBox`, `MinButton`, `MaxButton`, `MDIChild` and the
  `VB.Menu` items with `Enabled` and `Visible`. An MDI form shows the
  background of its client area.
- **Look.** Windows draws the frame, so it has the theme, accent color, fonts
  and resolution of the Windows it runs on. The editor makes a real window with
  the styles WFC gives the form, which the screen does not show, and copies its
  picture. It does not draw an imitation.
- **Client area.** The client area has the size of the running form's, and the
  controls have the same places in it. A form too large for the view is made
  smaller as a whole.
- **Selecting and sizing.** A click on the frame selects the form. The buttons
  of the title bar do nothing else. Dragging the right edge, the bottom edge or
  the corner sizes the form in whole pixels, as in the VB6 IDE.
- **Menus.** A click on a menu opens it with its submenus, separators, check
  marks and shortcuts. Choosing an item, or a menu without items, goes to its
  `Click` procedure, which is written when there is none.
- **Properties.** The Properties pane changes `BorderStyle`, `ControlBox`,
  `MaxButton`, `MDIChild` and `MinButton` of a form, `Checked`, `Enabled` and
  `Visible` of a menu, and `Enabled` and `Visible` of a control. The picture
  follows at once.

An MDI child shows its menus on itself. When the program runs they are on the
MDI form's menu bar.

## Verification

`TC-EDITOR-*` (`tools/wfc-editor/tests/editor/cases`) reads what the frame has in words, not its
pixels, which differ between versions of Windows:

- `editor-frame`: the border styles, hidden menus, a form without title bar or
  border, and the properties written to the `.frm`.
- `editor-frame-size`: sizing by the edges and the corner, Undo layout and the
  Properties pane.
- `editor-frame-menu`: an item chosen from an open menu, and a menu whose
  `Click` procedure is written.
