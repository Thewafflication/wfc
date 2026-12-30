Attribute VB_Name = "NValues"
Option Explicit
Private Pub(2) As New XItem
Private Fa(2) As New StdFont
Public Sub Whole(a() As XItem)
    Dim c As XItem
    On Error Resume Next
    Say "whole " & (a(0) Is Nothing) & " " & Err.Number
    Err.Clear
    a(0).V = 7
    Say "whole2 " & Err.Number
    Err.Clear
    Say "whole3 " & (a(0) Is Nothing)
    Set a(0) = Nothing
    Say "whole4 " & (a(0) Is Nothing)
    Set c = a(1)
    Say "whole5 " & (c Is Nothing)
    Bump a(1)
    Say "whole6 " & Err.Number
End Sub
Private Sub WholeF(a() As StdFont)
    On Error Resume Next
    a(0).Bold = True
    Say "wholef " & Err.Number & " " & (a(0) Is Nothing)
End Sub
Public Sub Bump(c As XItem)
    c.V = c.V + 1
End Sub
Private Sub VarArr(v As Variant)
    On Error Resume Next
    Say "vararr " & TypeName(v) & " " & (v(0) Is Nothing) & " " & Err.Number
    Err.Clear
    v(0).V = 3
    Say "vararr2 " & Err.Number
End Sub
Private Sub Redims()
    Dim d() As New XItem, e() As XItem, v As Variant
    ReDim d(2) As New XItem
    d(1).V = 4
    Say "redim " & d(1).V
    e = d
    Say "copy " & (e(1) Is d(1)) & " " & (e(0) Is Nothing)
    d = e
    Say "back " & d(2).V & " " & d(1).V
    v = d
    Say "variant " & TypeName(v) & " " & (v(0) Is Nothing)
    For Each v In d
        Say "each " & (v Is Nothing)
    Next
End Sub
Private Sub Para(ParamArray p() As Variant)
    Say "para " & TypeName(p(0))
End Sub
Private Sub Opt(Optional c As XItem)
    Say "opt " & (c Is Nothing)
End Sub
Public Sub TestValues()
    Dim La(1) As New XItem, h As XHold, Lb(1) As New StdFont, c As New XItem
    Whole La
    Whole Pub
    WholeF Lb
    WholeF Fa
    Erase La
    VarArr La
    Pub(1).V = 5
    Say Pub(1).V
    Pub(2) = 6
    Say "default " & Pub(2) & " " & (Pub(2) + 1)
    Bump Pub(0)
    Say TypeOf Pub(1) Is XItem
    Set Pub(1) = Nothing
    Set Pub(1) = New XItem
    Say "new " & Pub(1).V
    Set Pub(1) = Nothing
    Pub(1) = 9
    Say "let " & Pub(1)
    Set Pub(1) = Nothing
    Pub(1).Name = Pub(1).Name & "a"
    Say "name " & Pub(1).Name
    Set Pub(1) = Nothing
    Para Pub(1)
    Set Pub(1) = Nothing
    Opt Pub(1)
    Set Pub(1) = Nothing
    If Pub(1).V = 0 And Pub(2).V = 6 Then Say "if"
    Set Pub(1) = Nothing
    Say IIf(Pub(1) Is Nothing, "none", "one")
    Say "obj " & IsObject(Pub(1)) & " " & VarType(Pub) & " " & TypeName(Pub) & " " & UBound(Pub)
    Set Pub(1) = Nothing
    CallByName Pub(1), "V", VbLet, 8
    Say "cbn " & Pub(1).V
    c = 5
    Say "c " & c
    Redims
    Set h = New XHold
    h.Go
    Say "h " & h.Arr(2).V
    Set h.Priv = Nothing
    h.Priv = 3
    Say "hp " & h.Priv
    Set h = Nothing
    Say "values end"
End Sub
