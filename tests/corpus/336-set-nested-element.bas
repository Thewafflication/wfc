Attribute VB_Name = "SetNestedMain"
Option Explicit
' Set and Let of an element of an element: an array in a Collection or from a
' function is a copy, one in a Variant or in an array is changed. The answers
' are VB6's.
Private Type Holder
    v As Variant
End Type

Private Function Named(ByVal text As String) As SetNestedItem
    Set Named = New SetNestedItem
    Named.Label = text
End Function

Private Function Made(ByVal n As Long) As Variant
    Print "made"; n
    Made = Array(1, 2)
End Function


Private Sub Copies(ByVal item As SetNestedItem)
    Dim c As New Collection, v As Variant, d As Object
    c.Add Array(1, 2), "a"
    c.Add Array(Array(1, 2), 3)
    Set c(1)(0) = item
    Set c("a")(1) = item
    Set c.Item(1)(0) = item
    Set c(2)(0)(1) = item
    With c
        Set .Item(1)(0) = item
    End With
    Print TypeName(c(1)(0)); TypeName(c("a")(1)); TypeName(c(2)(0)(1))
    Set v = c
    Set v(1)(0) = item
    Print TypeName(v(1)(0))
    Set d = CreateObject("Scripting.Dictionary")
    d.Add "a", Array(1, 2)
    Set d("a")(0) = item
    Print TypeName(d("a")(0))
    ' An object in the array is the object itself.
    c.Add Array(d)
    Set c(3)(0)("b") = item
    Print TypeName(d("b"))
    Set Made(1)(0) = item
    ' What only the copy holds ends with the statement.
    Set c(1)(0) = Named("copy")
    Print "after the copy"
    If c.Count = 1 Then
        Set c(1)(0) = item
        Set c(9)(9)(9) = item
        Set v(1)(0) = item
        Set Made(2)(0) = item
    End If
End Sub

Private Sub Places(ByVal item As SetNestedItem)
    Dim v As Variant, other As Variant, list(1) As Variant, h As Holder
    v = Array(Array(1, 2), Array(Array(3, 4)))
    other = v
    Set v(0)(1) = item
    Set v(1)(0)(0) = item
    v(1)(0)(1) = 5
    Print TypeName(v(0)(1)); v(0)(0); TypeName(v(1)(0)(0)); v(1)(0)(1)
    Print TypeName(other(0)(1)); other(1)(0)(0); other(1)(0)(1)
    list(0) = Array(Array(1, 2), 3)
    Set list(0)(1) = item
    Set list(0)(0)(1) = item
    list(0)(0)(0) = 6
    Print TypeName(list(0)(1)); TypeName(list(0)(0)(1)); list(0)(0)(0)
    h.v = Array(Array(1, 2), 3)
    Set h.v(0)(1) = item
    h.v(0)(0) = 7
    Print TypeName(h.v(0)(1)); h.v(0)(0)
    Set v(0)(1) = Named("first")
    Set v(0)(1) = Named("second")
    Print "replaced"
    v = Empty
    Print "emptied"
End Sub

Sub Main()
    Dim item As SetNestedItem
    Set item = Named("item")
    Copies item
    Places item
    Set item = Nothing
    Print "done"
End Sub
