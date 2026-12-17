Attribute VB_Name = "Main287"
Option Explicit

Sub Main()
    Dim one As New Shelf, two As New Shelf
    one.Name = "one"
    two.Name = "two"
    one.Fill two
    one.Wrong
    one.Finish
    Print one.Best Is Nothing
End Sub
