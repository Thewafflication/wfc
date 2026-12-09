# WFC UI source library

These Visual Basic components are compiled by WFC as part of the consuming
project. WFC Editor includes them in `wfceditor.vbp`.

- **WfcDockPane** attaches to a container PictureBox and its header
  PictureBox. Set the dock edge to `top`, `left`, `right`, or `bottom`.
  It reparents the same container when it floats, so the pane keeps its
  control state and event handlers.
- **WfcDockFloat** is the resizable tool window used by WfcDockPane.
- **WfcConsole** attaches to a multiline TextBox. Use `WriteLine` for a
  message, `Append` for a text chunk, or `Clear` to empty the output.
  It bounds the history to 30,000 characters and follows the tail when
  the caret is there.

To reuse the dock host, include both the class and the floating form.
Give the owner an `ArrangeEditor` method that places docked panes with
`DockBounds` and a `SizeDockContents` method that arranges their children.
Forward header mouse events to `BeginDrag` and `EndDrag`. Poll
`PollDrag` while a drag is active to catch releases outside a header.
Use `Toggle` for double-click docking and call `Shutdown` before unloading
the owner. The Windows host supplies the native `hWnd` handles.
