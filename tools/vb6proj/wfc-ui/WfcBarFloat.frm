VERSION 5.00
Begin VB.Form frmWfcBarFloat
   Caption         =   "Toolbar"
   BorderStyle     =   4
   ClientWidth     =   2520
   ClientHeight    =   390
   ScaleWidth      =   2520
   ScaleHeight     =   390
   ShowInTaskbar   =   0
End
Attribute VB_Name = "frmWfcBarFloat"
Attribute VB_PredeclaredId = True
Option Explicit

Public Bar As WfcCommandBar

' The close box hides the toolbar; the owner's menu brings it back.
Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    If Bar Is Nothing Or UnloadMode <> vbFormControlMenu Then Exit Sub
    Cancel = 1
    Bar.SetOpen False
End Sub
