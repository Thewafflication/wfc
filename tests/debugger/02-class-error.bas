Attribute VB_Name = "Module1"
Option Explicit

Sub Main()
    Dim c As New Counter
    c.Bump 5
    c.Bump 7
    Print "count"; c.Total
    Print 1 / (c.Total - 12)
End Sub
