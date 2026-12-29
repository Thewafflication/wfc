VERSION 5.00
Begin VB.Form frmDockExample
   Caption         =   "Docking example"
   ClientWidth     =   12000
   ClientHeight    =   7500
   ScaleWidth      =   12000
   ScaleHeight     =   7500
   Begin VB.PictureBox picFile
      BorderStyle     =   0
      AutoRedraw      =   -1
   End
   Begin VB.PictureBox picPaint
      BorderStyle     =   0
      AutoRedraw      =   -1
   End
   Begin VB.TextBox txtPage
      MultiLine       =   -1
      Text            =   "The form's own area"
   End
   Begin VB.PictureBox paneNotes
      BorderStyle     =   0
      Begin VB.PictureBox headNotes
         BorderStyle     =   0
         BackColor       =   &H00E4DDD1&
         AutoRedraw      =   -1
      End
      Begin VB.TextBox txtNotes
         MultiLine       =   -1
         Text            =   "Notes"
      End
   End
   Begin VB.PictureBox paneColours
      BorderStyle     =   0
      Begin VB.PictureBox headColours
         BorderStyle     =   0
         BackColor       =   &H00E4DDD1&
         AutoRedraw      =   -1
      End
      Begin VB.ListBox lstColours
      End
   End
   Begin VB.PictureBox paneLog
      BorderStyle     =   0
      Begin VB.PictureBox headLog
         BorderStyle     =   0
         BackColor       =   &H00E4DDD1&
         AutoRedraw      =   -1
      End
      Begin VB.TextBox txtLog
         MultiLine       =   -1
         Text            =   "Log"
      End
   End
   Begin VB.Menu mnuView
      Caption         =   "&View"
      Begin VB.Menu mnuNotes
         Caption         =   "&Notes"
      End
      Begin VB.Menu mnuColours
         Caption         =   "&Colours"
      End
      Begin VB.Menu mnuLog
         Caption         =   "&Log"
      End
      Begin VB.Menu mnuCollapse
         Caption         =   "C&ollapse Left Side"
      End
      Begin VB.Menu mnuReset
         Caption         =   "&Reset Layout"
      End
   End
End
Attribute VB_Name = "frmDockExample"
Attribute VB_PredeclaredId = True
Option Explicit

' Three panels and two toolbars around a text box, docked by WfcDockHost. The
' layout is kept in the file that the command line names.
Private WithEvents docks As WfcDockHost
Private WithEvents fileBar As WfcCommandBar
Private WithEvents paintBar As WfcCommandBar
Private layoutPath As String

Private Sub Form_Load()
    Dim kept As String
    lstColours.AddItem "Red"
    lstColours.AddItem "Green"
    Set docks = New WfcDockHost
    docks.Attach Me
    docks.AddPanel "notes", "Notes", paneNotes, headNotes
    docks.AddPanel "colours", "Colours", paneColours, headColours
    docks.AddPanel "log", "Log", paneLog, headLog
    docks.Places.DockSide "notes", "left", 2400
    docks.Places.DockBeside "colours", "notes", "below"
    docks.Places.DockSide "log", "bottom", 1500
    Set fileBar = New WfcCommandBar
    fileBar.Attach Me, picFile, "File"
    fileBar.AddButton "clear", "Clear the page", "red"
    fileBar.AddButton "log", "Write to the log", "green"
    docks.AddBar "file", fileBar
    Set paintBar = New WfcCommandBar
    paintBar.Attach Me, picPaint, "Paint"
    paintBar.AddButton "paint", "Paint", "blue"
    docks.AddBar "paint", paintBar
    docks.KeepDefault
    layoutPath = Replace(Command$, """", "")
    If Len(layoutPath) > 0 Then
        If Len(Dir$(layoutPath)) > 0 Then
            Open layoutPath For Input As #1
            If Not EOF(1) Then Line Input #1, kept
            Close #1
        End If
    End If
    Call docks.Restore(kept)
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
    If w < 600 Or h < 600 Then Exit Sub
    docks.ArrangeBars x, y, w, h
    docks.ArrangePanels x, y, w, h
    docks.CentreBounds x, y, w, h
    txtPage.Move x, y, w, h
    mnuNotes.Checked = docks.IsShown("notes")
    mnuColours.Checked = docks.IsShown("colours")
    mnuLog.Checked = docks.IsShown("log")
    mnuCollapse.Checked = docks.IsCollapsed("left")
End Sub

Private Sub docks_PanelSized(ByVal key As String)
    Select Case key
    Case "notes": FillPane paneNotes, txtNotes
    Case "colours": FillPane paneColours, lstColours
    Case "log": FillPane paneLog, txtLog
    End Select
End Sub

Private Sub FillPane(ByVal pane As PictureBox, ByVal inner As Object)
    Dim top As Long
    top = docks.HeaderHeight
    If pane.ScaleHeight > top + 300 Then
        inner.Move 0, top, pane.ScaleWidth, pane.ScaleHeight - top
    End If
End Sub

Private Sub docks_Placed()
    If Len(layoutPath) = 0 Then Exit Sub
    Open layoutPath For Output As #1
    Print #1, docks.State
    Close #1
End Sub

Private Sub mnuNotes_Click()
    docks.SetOpen "notes", Not docks.IsShown("notes")
End Sub

Private Sub mnuColours_Click()
    docks.SetOpen "colours", Not docks.IsShown("colours")
End Sub

Private Sub mnuLog_Click()
    docks.SetOpen "log", Not docks.IsShown("log")
End Sub

Private Sub mnuCollapse_Click()
    docks.SetCollapsed "left", Not docks.IsCollapsed("left")
End Sub

Private Sub mnuReset_Click()
    docks.Reset
End Sub

Private Sub fileBar_ButtonClick(ByVal key As String)
    If key = "clear" Then txtPage.Text = ""
    If key = "log" Then txtLog.Text = txtLog.Text & vbCrLf & "Pressed"
End Sub

Private Sub Form_Unload(Cancel As Integer)
    docks.Shutdown
End Sub
