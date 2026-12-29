VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "ClassDefaultHolder"
Option Explicit
Private Const Start As Long = 11
Private Const Twice = Start * 2

Public Sub Tell(Optional ByVal n As Long = Start, Optional ByVal m As Long = Twice)
    Print n; m
End Sub
