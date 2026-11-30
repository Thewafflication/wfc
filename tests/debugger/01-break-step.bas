Option Explicit

Sub Main()
    Dim total As Long
    Dim i As Long
    For i = 1 To 3
        total = Add(total, i)
    Next i
    Print "total"; total
End Sub

Function Add(ByVal a As Long, ByVal b As Long) As Long
    Dim sum As Long
    sum = a + b
    Add = sum
End Function
