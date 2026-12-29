Attribute VB_Name = "CollectionArrayElement"
Option Explicit
' c(1)(0) = x writes in a copy of the array that the Collection holds; an
' object in the array is the object itself. The answers are VB6's.
Private Function List() As Variant
    List = Array(1, 2, 3)
End Function

Private Function Numbered(ByVal n As Long) As Variant
    Print "call"; n
    Numbered = List()
End Function

Sub Main()
    Dim c As New Collection, o As Object, d As Object
    Dim longs(2) As Long, bytes(1) As Byte, item As New ElementItem
    longs(1) = 5
    c.Add List()
    c.Add longs, "k"
    c.Add Array(Array(1, 2), 3)
    c.Add Array(item)
    c.Add bytes

    c(1)(0) = 9
    c("k")(1) = 6
    c.Item(1)(1) = 9
    c(3)(0)(1) = 7
    c(1)(2) = c(1)(1) + 1
    Let c(1)(0) = 9
    With c
        .Item(1)(0) = 9
    End With
    Print c(1)(0); c(1)(1); c(1)(2); c("k")(1); c(3)(0)(1)

    c(4)(0).Size = 4
    Print item.Size

    Set o = c
    o(1)(0) = 9
    Print o(1)(0)

    If longs(1) = 1 Then c(1)(0) = 9
    If longs(1) = 1 Then
        c(3)(0)(1) = 9
        c(8)(1).Size = 4
        o(1)(0) = 9
    End If

    Numbered(1)(0) = 9
    List()(0) = 9
    Print List()(0)

    Set d = CreateObject("Scripting.Dictionary")
    d.Add "a", List()
    d("a")(0) = 9
    d.Item("a")(0) = 9
    Print d("a")(0)
    c.Add Array(d)
    c(6)(0)("b") = 1
    Print d("b")

    On Error Resume Next
    c(1)(9) = 7
    Print Err.Number
    Err.Clear
    c("k")(1) = "x"
    Print Err.Number
    Err.Clear
    c(5)(0) = 300
    Print Err.Number
    Err.Clear
    c(9)(0) = 1
    Print Err.Number
    Print c(1)(1); c("k")(1); c(5)(0)
End Sub
