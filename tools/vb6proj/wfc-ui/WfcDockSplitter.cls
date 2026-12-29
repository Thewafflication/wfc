VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcDockSplitter"
Option Explicit

' The strip between two docked panels, for WfcDockHost, which makes one for
' each: a drag shows where it would go, Esc cancels, and a double click collapses the
' side it is the edge of.

Private Type ScreenPoint
    X As Long
    Y As Long
End Type

Private Declare Function GetAsyncKeyState Lib "user32" (ByVal key As Long) As Integer
Private Declare Function ClientToScreen Lib "user32" ( _
    ByVal hwnd As Long, position As ScreenPoint) As Long

Private WithEvents strip As PictureBox
Private docks As WfcDockHost
Private number As Long
Private held As Boolean
Private byMouse As Boolean      ' and not by a test's script

Public Sub Attach(ByVal host As WfcDockHost, ByVal index As Long, ByVal surface As PictureBox)
    Set docks = host
    Set strip = surface
    number = index
    strip.BorderStyle = 0
    strip.ScaleMode = 3
    strip.TabStop = False
End Sub

Public Sub Place(ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long, _
                 ByVal across As Boolean)
    strip.MousePointer = IIf(across, 9, 7)
    strip.Move x, y, w, h
    strip.Visible = True
End Sub

Public Sub Away()
    strip.Visible = False
End Sub

Private Sub strip_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim at As ScreenPoint
    If Button <> 1 Then Exit Sub
    at.X = X
    at.Y = Y
    Call ClientToScreen(strip.hwnd, at)
    held = True
    byMouse = GetAsyncKeyState(1) < 0
    docks.BeginSplit number, at.X, at.Y
End Sub

Private Sub strip_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim at As ScreenPoint
    If Not held Then Exit Sub
    If (Button And 1) = 0 Then
        ' Windows also sends such moves by itself, when windows shift.
        If Not byMouse Then Exit Sub
        held = False
        docks.EndSplit True
        Exit Sub
    End If
    at.X = X
    at.Y = Y
    Call ClientToScreen(strip.hwnd, at)
    docks.SplitTo at.X, at.Y
    strip.Tag = docks.SplitTarget
End Sub

Private Sub strip_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Not held Then Exit Sub
    held = False
    docks.EndSplit True
End Sub

Private Sub strip_KeyDown(KeyCode As Integer, Shift As Integer)
    If KeyCode <> 27 Or Not held Then Exit Sub
    held = False
    docks.EndSplit False
End Sub

Private Sub strip_DblClick()
    held = False
    docks.EndSplit False
    docks.CollapseAt number
End Sub

Public Sub Shutdown()
    Set strip = Nothing
    Set docks = Nothing
End Sub
