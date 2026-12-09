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
    If Not Pane Is Nothing Then Pane.ResizePalette
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    If Not Pane Is Nothing Then
        If Not Pane.RedockOnClose() Then
            Cancel = 1
            Exit Sub
        End If
        Set Pane = Nothing
    End If
End Sub
