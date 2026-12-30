VERSION 5.00
Begin VB.Form MeForm
   Caption         =   "First"
   ClientHeight    =   900
   ClientWidth     =   1800
End
Attribute VB_Name = "MeForm"
Option Explicit

' Me starts a statement after Then and Else on one line too.
Public Sub Rename(ByVal text As String)
    If Me.Caption <> text Then Me.Caption = text Else Me.Tag = "same"
    If Me.Tag = "same" Then Me.Finish: Me.Tag = "done"
End Sub

Public Sub Finish()
    Me.Caption = "Third"
End Sub
