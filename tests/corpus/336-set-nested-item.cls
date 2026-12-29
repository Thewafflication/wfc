VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "SetNestedItem"
Option Explicit
Public Label As String

Private Sub Class_Terminate()
    Print "end of "; Label
End Sub
