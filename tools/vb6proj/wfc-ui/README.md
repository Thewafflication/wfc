# WFC UI source library

These Visual Basic components are compiled by WFC as part of the consuming
project. WFC Editor includes them in `wfceditor.vbp`.

- **WfcDockPane** attaches to a container PictureBox and its header
  PictureBox. Set the dock edge to `top`, `left`, `right`, or `bottom`.
  It reparents the same container when it floats, so the pane keeps its
  control state and event handlers.
- **WfcDockFloat** is the resizable tool window used by WfcDockPane.
- **WfcCommandBar** draws a toolbar as in Word 2003 in a PictureBox: flat
  buttons that light up, a gripper, docking at the four edges of the window,
  and a chevron for the buttons that do not fit.
- **WfcBarFloat** is the tool window of a floating WfcCommandBar.
- **WfcConsole** attaches to a multiline TextBox. Use `WriteLine` for a
  message, `Append` for a text chunk, or `Clear` to empty the output.
  It bounds the history to 30,000 characters and follows the tail when
  the caret is there.

- **WfcTerminal** runs a shell in a Windows pseudo console and draws its
  screen in a PictureBox. `Start` needs a `wfc.exe`, whose `console-host`
  holds the console. Hand on the PictureBox's keys and mouse, call `Poll` from
  a timer, and call `Shutdown` to end the shell with all it started.

To reuse the toolbar, declare it `WithEvents`, call `Attach` with the form and
an `AutoRedraw` PictureBox, then `AddButton` and `AddSeparator`. The project
supplies `DrawCommandIcon`, which draws a named icon (`EditorIcons.bas` in WFC
Editor). Hand on the PictureBox's mouse events and call `Poll` from a timer
while `NeedsPoll` is true. On `Moved`, lay the form out again: keep
`Thickness` free at `DockEdge` and call `Place` there. Keep `State` on
`Placed` and give it to `Restore` at the next start. Call `Shutdown` before
unloading the form.

To reuse the dock host, include both the class and the floating form.
Give the owner an `ArrangeEditor` method that places docked panes with
`DockBounds` and a `SizeDockContents` method that arranges their children.
Forward header mouse events to `BeginDrag` and `EndDrag`. Poll
`PollDrag` while a drag is active to catch releases outside a header.
Use `Toggle` for double-click docking and call `Shutdown` before unloading
the owner. The Windows host supplies the native `hWnd` handles.
