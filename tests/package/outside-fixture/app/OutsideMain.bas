Attribute VB_Name = "OutsideMain"
Option Explicit

Public Sub Main()
    Dim s As New Shelf
    s.Put 40
    Print "shared " & Twice(s.Total + 1)
    Load Box
    Print Len(Box.Label1.Caption) & " " & Replace(Box.Text1.Text, vbCrLf, "|")
    Unload Box
End Sub
