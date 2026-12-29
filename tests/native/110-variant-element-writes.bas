Option Explicit

' Writes to an element of an element of a Variant that holds a Collection or
' an array of objects: only an array in an array is changed.
Private Sub Fill(ByVal n As Long)
    Dim v As Variant, c As New Collection, d As Object, i As Long
    c.Add Array(1, 2)
    Set v = c
    For i = 1 To n
        v(1)(0) = "text" & i
    Next
    Print "collection"; v(1)(0); c(1)(0)
    Set d = CreateObject("Scripting.Dictionary")
    v = Array(d, 2, Array(3, 4))
    For i = 1 To n
        v(0)("a") = "text" & i
        v(2)(1) = "more" & i
    Next
    Print "dictionary "; d("a"); d.Count
    Print "array "; v(2)(1); v(2)(0)
End Sub

Sub Main()
    Fill 1
    Fill 50
    Print "done"
End Sub
