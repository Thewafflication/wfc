Attribute VB_Name = "OwnVariablesOther"
Option Explicit

Public Sub Say(ByVal s As String)
    Print s
End Sub

' Called from the class: the names here are the ones of the module.
Public Sub Back()
    Say "back" & Mixed & Word & Total
    Mixed = Mixed + 1
    Word 7
    Shown 8
    Call Shown(9)
End Sub

Public Property Get Mixed() As Long
    Mixed = Total + 1
End Property

Public Property Let Mixed(ByVal n As Long)
    Total = n
End Property

Public Function Word(Optional ByVal n As Long) As Long
    If n > 0 Then Say "module word" & n
    Word = 3
End Function

Public Sub Shown(ByVal n As Long)
    Say "module shown" & n
End Sub
