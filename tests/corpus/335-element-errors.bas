Attribute VB_Name = "ElementErrors"
Option Explicit
' The errors of an index on a value that is no array, or with a wrong number
' of subscripts. The answers are VB6's.
Private items As Collection

Private Sub Tell(ByVal what As String)
    Print what; Err.Number
    Err.Clear
End Sub

Private Sub Try(ByVal what As String, ByVal held As Variant)
    Dim v As Variant, list As Variant, o As New Collection
    On Error Resume Next
    items.Add held, what
    items(what)(0) = 1
    Tell what & " in a Collection"
    list = Array(held, 2)
    list(0)(0) = 1
    Tell what & " in an array"
    v = held
    v(0) = 1
    Tell what & " in a Variant"
    Set items(what)(0) = o
    Tell what & " in a Collection, Set"
    Set list(0)(0) = o
    Tell what & " in an array, Set"
    Set v(0) = o
    Tell what & " in a Variant, Set"
End Sub

Sub Main()
    Dim v As Variant, o As New Collection, five As Variant
    Set items = New Collection
    Try "Number", 5
    Try "String", "ab"
    Try "Boolean", True
    Try "Empty", Empty
    Try "Null", Null
    On Error Resume Next
    items.Add Nothing, "Nothing"
    items("Nothing")(0) = 1
    Tell "Nothing in a Collection"
    Set items("Nothing")(0) = o
    Tell "Nothing in a Collection, Set"
    Set v = Nothing
    v(0) = 1
    Tell "Nothing in a Variant"
    Set v(0) = o
    Tell "Nothing in a Variant, Set"
    v = Array(Array(1, 2), Nothing)
    v(1)(0) = 1
    Tell "Nothing in an array"
    Set v(1)(0) = o
    Tell "Nothing in an array, Set"
    items.Add Array(1, 2), "Array"
    items("Array")(0, 1) = 7
    Tell "Two subscripts"
    Set items("Array")(0, 1) = o
    Tell "Two subscripts, Set"
    items("Array")(9) = 7
    Tell "Out of range"
    Set items("Array")(9) = o
    Tell "Out of range, Set"
    v(0)(0, 1) = 7
    Tell "Two subscripts in an array"
    v(0)(9) = 7
    Tell "Out of range in an array"
    five = 5
    Set items("Array")(0) = five
    Tell "No object in a Collection, Set"
    Set v(0)(1) = five
    Tell "No object in an array, Set"
    Print v(0)(0); v(0)(1); items("Array")(0)
End Sub
