# WFC UI source library

These Visual Basic components are compiled by WFC as part of the consuming
project. WFC Editor includes them in `wfceditor.vbp`.

- **WfcDockHost** docks the panels and toolbars of a form: splitters, tabs,
  dragging with a drop mark, floating windows, collapsed sides, and the whole
  layout as one line of text. **WfcDockTree** computes the places,
  **WfcDockPane** is one panel, **WfcDockSplitter** the strip between two, and
  **WfcDockFloat** the window of a floating panel.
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

## Docking in another project

[`example/DockExample.vbp`](example/DockExample.vbp) is a complete small
project. Add these files to yours: `WfcDockHost.cls`, `WfcDockTree.cls`,
`WfcDockPane.cls`, `WfcDockSplitter.cls`, `WfcDockFloat.frm`,
`WfcCommandBar.cls` and `WfcBarFloat.frm`. Each panel is a borderless
PictureBox on the form with the panel's controls and, first, an `AutoRedraw`
PictureBox for its header, whose `BackColor` is the header's color.

```vb
Private WithEvents docks As WfcDockHost

Private Sub Form_Load()
    Set docks = New WfcDockHost
    docks.Attach Me
    docks.AddPanel "notes", "Notes", paneNotes, headNotes
    docks.AddPanel "log", "Log", paneLog, headLog
    docks.Places.DockSide "notes", "left", 2400
    docks.Places.DockSide "log", "bottom", 1500
    docks.KeepDefault
    Call docks.Restore(keptLayout)
    docks_Arrange
End Sub

Private Sub Form_Resize()
    docks_Arrange
End Sub

Private Sub docks_Arrange()
    Dim x As Long, y As Long, w As Long, h As Long
    If docks Is Nothing Then Exit Sub
    w = Me.ScaleWidth
    h = Me.ScaleHeight
    docks.ArrangeBars x, y, w, h
    docks.ArrangePanels x, y, w, h
    docks.CentreBounds x, y, w, h
    txtPage.Move x, y, w, h
End Sub

Private Sub docks_PanelSized(ByVal key As String)
    ' Place the controls of the panel, below `docks.HeaderHeight`.
End Sub

Private Sub docks_Placed()
    keptLayout = docks.State        ' keep it where your settings are
End Sub

Private Sub Form_Unload(Cancel As Integer)
    docks.Shutdown
End Sub
```

- `Places` has the first layout: `DockSide`, `DockBeside` (another panel, or
  `""` for the form's own area) and `DockWith` for tabs.
- `SetOpen`, `IsShown`, `SetCollapsed`, `HasSide`, `Toggle` and `Reset` are for
  a View menu. `SetAvailable` takes a panel away while it makes no sense.
- `Restore` gives False for a damaged text and changes nothing.
- Keys are words without spaces or the marks `+ * ( ) : / |`.
- While a splitter is dragged only a line moves; `Arrange` comes when the button
  is let go.
- Sizes are in twips. The form's `ScaleMode` stays at twips.
- `Tag` of a header says, while it is dragged, where the panel would go; `Tag`
  of a splitter, its place in twips.

## Toolbars

Declare the toolbar `WithEvents`, call `Attach` with the form and an
`AutoRedraw` PictureBox, then `AddButton` and `AddSeparator`. The project
supplies `DrawCommandIcon`, which draws a named icon (`EditorIcons.bas` in WFC
Editor, `example/ExampleIcons.bas` in the example). Pass the toolbar to
`docks.AddBar`, which places it, moves it between rows and edges, and keeps it
in the layout's text.

Without a WfcDockHost, call `Poll` from a timer while `NeedsPoll` is true. On
`Moved`, lay the form out again: keep `Thickness` free at `DockEdge` and call
`Place` there. Keep `State` on `Placed` and give it to `Restore` at the next
start. Call `Shutdown` before unloading the form.
