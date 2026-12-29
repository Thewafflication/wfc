VERSION 5.00
Begin VB.Form frmWfcDockFloat
   Caption         =   "Tool window"
   BorderStyle     =   5
   ClientWidth     =   2520
   ClientHeight    =   1800
   ScaleWidth      =   2520
   ScaleHeight     =   1800
   ShowInTaskbar   =   0
End
Attribute VB_Name = "frmWfcDockFloat"
Attribute VB_PredeclaredId = True
Option Explicit

Public Pane As WfcDockPane

Private Sub Form_Resize()
    If Not Pane Is Nothing Then Pane.Resized
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    ' (Modes above 1: Windows ends, or the program is ended.)
    If Pane Is Nothing Or UnloadMode > 1 Then Exit Sub
    ' The panel comes back at its place when it opens again.
    Cancel = 1
    Pane.CloseWindow
End Sub
