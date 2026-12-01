' A ParamArray (or any whole array) handed on by reference to a Variant
' parameter: the Variant holds the array.
Option Explicit

Sub Show(ByVal tag As String, values As Variant)
    Print tag; IsArray(values); TypeName(values); UBound(values); values(1)
End Sub

Sub Forward(ParamArray values() As Variant)
    Show "param", values
    Dim fixed(0 To 2) As Variant
    fixed(1) = "b"
    Show "fixed", fixed
End Sub

Sub Main()
    Forward 1, "two", 3
End Sub
