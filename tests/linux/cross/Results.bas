Attribute VB_Name = "Results"
Option Explicit

Private Type Pair
    Name As String
    Amount As Currency
End Type

Public Sub Say(ByVal Text As String)
    Open App.Path & "\out.txt" For Append As #1
    Print #1, Text
    Close #1
End Sub

Public Sub Main()
    Dim total As Double, i As Long
    Dim pairs(1 To 2) As Pair
    Dim names As New Collection
    For i = 1 To 1000
        total = total + Sqr(i)
    Next
    Say Format$(total, "0.000")
    pairs(1).Name = "one"
    pairs(2).Amount = 12.5
    names.Add pairs(1).Name, "first"
    Say names("first") & " " & pairs(2).Amount * 3
    On Error Resume Next
    i = 1 \ (names.Count - 1)
    Say "error " & Err.Number
    On Error GoTo 0
    Cross.Show vbModal
    Say "end"
End Sub
