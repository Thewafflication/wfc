VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "DefaultScopesHolder"
Option Explicit
Private Const Start As Long = 11
Private Const Label = "class"

Public Sub Tell(Optional ByVal n As Long = Start, _
                Optional ByVal s As String = Label)
    Print n; s
End Sub

Public Sub TellWithOwnConstant()
    Const Start = 7
    Tell
    Print Start
End Sub

Public Property Get Value(Optional ByVal n As Long = Start) As Long
    Value = n
End Property
