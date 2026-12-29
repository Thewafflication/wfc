Attribute VB_Name = "OwnNamesOther"
Option Explicit

Public Sub Say(ByVal s As String)
    Print s
End Sub

' Called from the class: the names here are the ones of the module.
Public Sub Back()
    Say "back" & Word
    Word 7
    Shown 8
    Call Shown(9)
End Sub

Public Sub CountCalls()
    Static n As Long
    n = n + 1
    Say "count" & n
End Sub

Public Function Word(Optional ByVal n As Long) As Long
    If n > 0 Then Say "module word" & n
    Word = 3
End Function

Public Sub Shown(ByVal n As Long)
    Say "module shown" & n
End Sub
