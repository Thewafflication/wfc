' VarType of a Variant that holds an array: vbArray Or the element type.
Option Explicit

Sub Main()
    Dim v As Variant, n(1 To 2) As Long, s() As String
    v = Array(1, 2)
    Print VarType(v); VarType(Array())
    v = n
    Print VarType(v)
    ReDim s(0 To 1)
    v = s
    Print VarType(v); VarType(v) And vbArray
End Sub
