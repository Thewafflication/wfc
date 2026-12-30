Attribute VB_Name = "NMain"
Option Explicit
Public Fa(2) As New StdFont
Public Ca(1 To 3) As New NItem
Private Co(1) As New Collection
Private Dy() As New NItem
Private Two(1, 1) As New NItem

Private Sub Change(f As StdFont)
    f.Bold = Not f.Bold
End Sub
Private Sub Fresh(c As NItem)
    Set c = New NItem
    c.N = 50
End Sub
Private Sub Bump(c As NItem)
    c.N = c.N + 1
End Sub
Private Sub Drop(c As NItem)
    Set c = Nothing
End Sub
Private Sub ByValue(ByVal c As NItem)
    c.N = c.N + 10
End Sub
Private Sub AnObject(o As Object)
    Say "obj " & TypeName(o)
End Sub
Private Sub AVariant(v As Variant)
    Say "var " & TypeName(v)
End Sub
Private Sub Whole(a() As NItem)
    On Error Resume Next
    Say "whole " & (a(1) Is Nothing) & " " & Err.Number
    Err.Clear
    a(1).N = 7
    Say "whole2 " & Err.Number
    Err.Clear
    Say "whole3 " & (a(1) Is Nothing)
End Sub

Private Sub Fonts()
    Dim i As Long, x As StdFont
    Fa(1).Bold = True
    Say "font " & Fa(1).Bold & " " & Fa(0).Bold & " " & TypeName(Fa(2))
    Set Fa(1) = Nothing
    Say "font2 " & Fa(1).Bold & " " & (Fa(1) Is Nothing)
    Set Fa(1) = Nothing
    Change Fa(1)
    Say "font3 " & Fa(1).Bold
    Set Fa(1) = Nothing
    AnObject Fa(1)
    Set Fa(1) = Nothing
    AVariant Fa(1)
    Set Fa(1) = Nothing
    Set x = Fa(1)
    x.Italic = True
    Say "font4 " & Fa(1).Italic & " " & (x Is Fa(1))
    Set Fa(1) = Nothing
    With Fa(1)
        .Underline = True
        Say "font5 " & .Underline & " " & Fa(1).Underline
    End With
    For i = 0 To 2
        Fa(i).Strikethrough = (i = 1)
    Next
    Say "font6 " & Fa(0).Strikethrough & Fa(1).Strikethrough & Fa(2).Strikethrough
    Erase Fa
    Say "font7 " & Fa(1).Bold & " " & Fa(1).Strikethrough
End Sub

Private Sub Items()
    Dim i As Long, c As NItem
    Say "items"
    Ca(1).N = 5
    Say "item " & Ca(1).N & " " & Ca(1).Twice & " " & Ca(2).N
    Set Ca(1) = Nothing
    Say "item2 " & Ca(1).N
    Set Ca(1) = Nothing
    Say "item3 " & (Ca(1) Is Nothing)
    Set Ca(1) = Nothing
    Bump Ca(1)
    Bump Ca(1)
    Say "item4 " & Ca(1).N
    Drop Ca(1)
    Say "item5 " & Ca(1).N
    Set Ca(1) = Nothing
    Fresh Ca(1)
    Say "item6 " & Ca(1).N
    Set Ca(1) = Nothing
    ByValue Ca(1)
    Say "item7 " & Ca(1).N
    Set Ca(1) = Nothing
    AnObject Ca(1)
    Set Ca(1) = Nothing
    AVariant Ca(1)
    Set Ca(1) = Nothing
    Set c = Ca(1)
    c.N = 9
    Say "item8 " & Ca(1).N & " " & TypeName(Ca(3))
    i = 3
    Set Ca(i) = Ca(i - 2)
    Say "item9 " & Ca(3).N
    Set Ca(1) = Nothing
    Set Ca(3) = Nothing
    Set c = Nothing
    Ca(1).Fnt.Bold = True
    Say "item10 " & Ca(1).Fnt.Bold
    Set Ca(1).Fnt = Nothing
    Say "item11 " & Ca(1).Fnt.Bold
    Set Ca(1) = Nothing
    If Ca(1).N = 0 Then Say "item12"
End Sub

Private Sub Others()
    Dim La(2) As New NItem, Lc As New Collection, v As Variant, n As Long
    Say "others"
    Co(0).Add 5
    Co(0).Add 6
    Say "coll " & Co(0).Count & " " & Co(1).Count & " " & Co(0)(2) & " " & Co(0).Item(1)
    Set Co(0) = Nothing
    Say "coll2 " & Co(0).Count
    ReDim Dy(2)
    Dy(1).N = 11
    ReDim Preserve Dy(3)
    Dy(3).N = 13
    Say "dyn " & Dy(1).N & " " & Dy(3).N
    ReDim Dy(1)
    Say "dyn2 " & Dy(1).N
    Erase Dy
    Two(1, 0).N = 21
    Say "two " & Two(1, 0).N & " " & Two(0, 1).N
    Set Two(1, 0) = Nothing
    Set Two(0, 1) = Nothing
    La(2).N = 31
    Say "local " & La(2).N & " " & La(1).N
    Whole La
    Say "local2 " & La(1).N
    Set La(0) = Nothing
    On Error Resume Next
    n = 3
    La(n).N = 1
    Say "range " & Err.Number
    Err.Clear
    Dy(1).N = 1
    Say "range2 " & Err.Number
    On Error GoTo 0
    Erase La
    For Each v In La
        n = n + 1
        Say "each " & (v Is Nothing)
    Next
    Say "others end"
End Sub

Private Sub Stat()
    Static f As New StdFont, c As New NItem, n As Long, a(1) As New NItem
    n = n + 1
    Say "stat " & n & " " & f.Bold & " " & c.N & " " & a(1).N
    f.Bold = True
    c.N = c.N + n
    a(1).N = a(1).N + 2
    If n = 2 Then
        Set f = Nothing
        Set c = Nothing
        Set a(1) = Nothing
    End If
End Sub
Private Static Sub Stat2()
    Dim f As New StdFont, a(1) As New StdFont
    Say "stat2 " & f.Bold & " " & a(0).Bold
    f.Bold = Not f.Bold
    a(0).Bold = True
End Sub
Private Function Deep(ByVal k As Long) As Long
    Static c As New XItem
    c.V = c.V + 1
    If k > 0 Then Deep = Deep(k - 1)
    If k = 1 Then Set c = Nothing
    Deep = Deep + c.V
End Function

Private Sub Fields()
    Dim h As NHold, n As NNode, f As StdFont
    Say "fields"
    Set h = New NHold
    h.Fnt.Bold = True
    Say "field " & h.Fnt.Bold
    Set h.Fnt = Nothing
    Say "field2 " & h.Fnt.Bold & " " & (h.Fnt Is Nothing)
    Set h.Fnt = Nothing
    Set f = h.Fnt
    f.Italic = True
    Say "field3 " & h.Fnt.Italic
    h.It.N = 5
    Say "field4 " & h.It.Twice
    Set h.It = Nothing
    Say "field5 " & h.It.N
    Set h.It = Nothing
    Bump h.It
    Say "field6 " & h.It.N
    Set h.It = Nothing
    ByValue h.It
    Say "field7 " & h.It.N
    Set h.It = Nothing
    AnObject h.It
    Set h.It = Nothing
    AVariant h.It
    With h
        Set .It = Nothing
        .It.N = 3
        Say "field8 " & .It.N
    End With
    h.Col.Add 1
    Set h.Col = Nothing
    Say "field9 " & h.Col.Count
    Set h.It.Fnt = Nothing
    Say "field10 " & h.It.Fnt.Bold
    h.Inside
    h.Arrays
    Set h = Nothing
    Set n = New NNode
    n.Nxt.Nxt.V = 3
    Say "node " & n.V & " " & n.Nxt.V & " " & n.Nxt.Nxt.V
    Set n.Nxt = Nothing
    Say "node2 " & n.Nxt.Nxt.V
End Sub

Sub Main()
    Fonts
    Items
    Others
    Stat
    Stat
    Stat
    Stat2
    Stat2
    Say "deep " & Deep(2) & " " & Deep(0)
    Fields
    TestValues
    TestTypes
    TestMore
    Quiet = True
    Say "end"
End Sub
