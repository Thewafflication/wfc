Attribute VB_Name = "Main288"
Option Explicit
' An object goes into a variable, parameter, field, element or result of a
' class of the project only when it is of that class or implements it: error
' 13 otherwise, and the variable keeps what it held. The expected output is
' that of the program built with Visual Basic 6 (with Say writing to a file).

Public Type Holder
    One As First
    Any1 As Object
    Many(1 To 2) As First
    Grow() As First
    Shape As Face
End Type
Public gFirst As First

Public Sub Say(ByVal S As String)
    Print S
End Sub

Public Function N(ByVal O As Object) As String
    If O Is Nothing Then N = "-" Else N = TypeName(O)
End Function

Public Sub R(ByVal What As String, ByVal O As Object)
    Dim e As Long, d As String
    e = Err.Number
    d = Err.Description
    Say What & ": " & e & " " & d & " " & N(O)
    Err.Clear
End Sub

Public Sub ByVal1(ByVal A As First)
    Say "  in ByVal1 " & N(A)
End Sub

Public Sub ByRef1(A As First)
    Say "  in ByRef1 " & N(A)
End Sub

Public Sub ByRefChange(A As First, ByVal New1 As Object)
    Set A = New1
    Say "  changed " & N(A)
End Sub

Public Sub ByRefFace(A As Face)
    Say "  in ByRefFace " & N(A)
End Sub

Private Function Give(ByVal V As Variant) As First
    Set Give = gFirst
    Set Give = V
End Function

Private Function GiveObject(ByVal O As Object) As Face
    Set GiveObject = O
End Function

Private Sub Opt(Optional ByVal A As First, Optional B As First)
    Say "  in Opt " & N(A) & " " & N(B)
End Sub

Sub Main()
    Dim a As First, b As Second, c As Third, f As Face, o As Object, v As Variant
    Dim own As New Owner, late As Object, h As Holder, arr(1 To 2) As First
    Dim grow() As First, col As New Collection, w As Variant, auto1 As New First
    Dim k As Collection, n1 As Long
    On Error Resume Next
    Set gFirst = New First
    gFirst.Tag = 7
    Set a = gFirst
    Set b = New Second
    Set c = New Third
    Set late = own
    ReDim grow(1 To 2)
    ReDim h.Grow(1 To 2)

    Set v = b: Set a = v: R "variant to variable", a
    Set o = b: Set a = o: R "object to variable", a
    Set v = New Collection: Set a = v: R "collection to variable", a
    Set o = New Collection: Set a = o: R "collection object to variable", a
    v = 5: Set a = v: R "number to variable", a
    Set a = Empty: R "empty to variable", a
    Set v = c: Set a = v: R "third to variable", a
    Set v = c: Set f = v: R "third to interface", f
    Say "area " & f.Area
    Set v = b: Set f = v: R "second to interface", f
    Set v = a: Set f = v: R "first to interface", f
    Say "area " & f.Area
    Set o = f: Set a = Nothing: Set a = o: R "interface object to class", a
    Say a.Name
    Set v = Nothing: Set a = v: R "nothing in variant", a
    Set o = Nothing: Set a = o: R "nothing in object", a
    Set a = gFirst
    Set v = b: Set auto1 = v: R "as new", auto1

    Set a = b: R "second typed", a
    Set a = f: R "interface typed", a
    Set f = c: Set a = f: R "interface typed holding third", a
    Set b = a: R "first typed to second", b
    Set f = b: R "second typed to interface", f

    Set v = b: Set o = b
    ByVal1 v: R "byval variant", Nothing
    ByVal1 o: R "byval object", Nothing
    ByVal1 gFirst: R "byval right", Nothing
    ByVal1 Nothing: R "byval nothing", Nothing
    ByVal1 b: R "byval second", Nothing
    ByVal1 f: R "byval interface", Nothing
    Set v = gFirst: ByVal1 v: R "byval variant right", Nothing
    ByRef1 col: R "byref collection", Nothing
    Opt v: R "optional", Nothing
    Call Opt: R "optional left out", Nothing

    Set a = Give(b): R "function result", a
    Set a = Nothing: Set a = Give(gFirst): R "function result right", a
    Set f = GiveObject(b): R "function interface", f
    Set f = GiveObject(c): R "function interface right", f

    Set arr(1) = gFirst: Set v = b: Set arr(1) = v: R "array", arr(1)
    Set grow(2) = gFirst: Set grow(2) = o: R "dynamic array", grow(2)
    Set h.One = gFirst: Set h.One = v: R "record field", h.One
    Set h.One = o: R "record field object", h.One
    Set h.One = b: R "record field typed", h.One
    Set h.Many(2) = gFirst: Set h.Many(2) = v: R "record array", h.Many(2)
    Set h.Grow(2) = gFirst: Set h.Grow(2) = v: R "record dynamic", h.Grow(2)
    Set h.Shape = c: R "record interface", h.Shape
    Set h.Shape = v: R "record interface wrong", h.Shape
    Set h.Any1 = b: Set a = h.Any1: R "from record object", a
    ByVal1 h.Any1: R "byval record object", Nothing
    ByVal1 h.One: R "byval record field", Nothing
    Set gFirst.Kept = gFirst: Set gFirst.Kept = v: R "class field", gFirst.Kept
    Set o = gFirst: Set o.Kept = v: R "class field late", gFirst.Kept
    Set gFirst.Kept = Nothing

    Set own.Item = gFirst: Set own.Item = v: R "property set", own.Item
    Set late.Item = v: R "property set late", own.Item
    Set own.Other = v: R "property set byref", own.Item
    Set late.Other = v: R "property set byref late", own.Item
    Set late.Other = gFirst: R "property set late right", own.Item
    own.Take v: R "method", Nothing
    late.Take v: R "method late", Nothing
    late.TakeRef v: R "method byref late", Nothing
    late.TakeRef gFirst: R "method byref late right", Nothing
    Set own.Open1 = v: R "open field", own.Open1
    own.Hear gFirst: gFirst.Ring 1: R "events", Nothing
    own.Hear b: R "events wrong", Nothing
    gFirst.Ring 2
    own.Hear Nothing: gFirst.Ring 3: R "events nothing", Nothing
    Say own.Log

    col.Add gFirst: col.Add b: col.Add gFirst
    Set a = Nothing
    Set a = col(2): R "collection item", a
    Set a = col(1): R "collection item right", a
    n1 = 0
    Set a = Nothing
    Walk col
    R "walk", Nothing
    Set k = v: R "to collection", k
    Set v = col: Set k = v: R "to collection right", k
    References
    Forms1
End Sub

Private Sub Walk(ByVal C As Collection)
    Dim a As First
    For Each a In C
        Say "  each " & a.Name
    Next
End Sub
