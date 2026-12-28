Attribute VB_Name = "Bytes3"
Option Explicit

Public Sub P0081()
    On Error GoTo h
    Dim v As Variant
    v = Array(1, 2, 3)
    Say CStr(UBound(v, Twice(1) - 1)) & CStr(IsArray(v)) & CStr(VarType(v)) & TypeName(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0082()
    On Error GoTo h
    Dim s As String
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    s = v
    Say CStr(LenB(s)) & "," & CStr(AscW(s))
    Say BfLen(v)
    v = BfText("abc")
    s = v
    Say CStr(LenB(s)) & BfLen(v)
    s = "x" & v
    Say CStr(LenB(s))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0083()
    On Error GoTo h
    Dim s As String
    Dim a(1) As Long
    Dim v As Variant
    v = a
    s = v
    Say "none"
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0084()
    On Error GoTo h
    Dim a(1, 1) As Byte
    Dim v As Variant
    v = a
    SayV Len(CStr(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0085()
    On Error GoTo h
    Dim v As Variant
    Dim w As Variant
    v = BfText("abcd")
    w = v
    v(1) = 1
    Say CStr(v(1)) & "," & CStr(w(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0086()
    On Error GoTo h
    Dim a(1 To 2, 1 To 2) As Byte
    Dim v As Variant
    Dim i As Integer
    a(2, 1) = 7
    v = a
    i = 2
    Say CStr(v(i, 1))
    v = BfText("abc")
    Say CStr(v(i)) & CStr(v(1.6)) & CStr(v("1")) & TypeName(v(i))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0087()
    On Error GoTo h
    Dim v As Variant
    v = BfText("abc")
    Say CStr(v(3))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0088()
    On Error GoTo h
    Dim v As Variant
    v = BfText("abc")
    Say CStr(v(-1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0089()
    On Error GoTo h
    Dim v As Variant
    v = Array(1, Empty, Null, "x", New ByteBox, Array(4, 5))
    Say TypeName(v(0)) & TypeName(v(1)) & TypeName(v(2)) & TypeName(v(3)) & TypeName(v(4)) & TypeName(v(5))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0090()
    On Error GoTo h
    Say TypeName(BfNoLongs()) & CStr(VarType(BfNoLongs()))
    Say TypeName(BfNoStrings()) & TypeName(BfNoVariants()) & TypeName(BfNoDoubles())
    Say TypeName(BfDates()) & CStr(VarType(BfDates()))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0091()
    On Error GoTo h
    Dim o As Object
    Dim s As String
    Set o = New ByteBox
    Say o.Take(BfText("abc"))
    s = o.Replace(BfText("abc"))
    Say s
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0092()
    On Error GoTo h
    Dim v As Variant
    Dim w As Variant
    v = Array(BfText("abc"), 5)
    w = v(0)
    w(0) = 1
    Say CStr(v(0)(0)) & "," & CStr(w(0)) & "," & CStr(LenB(w))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0093()
    On Error GoTo h
    Dim b() As Byte
    Dim c(1, 2) As Long
    Dim s(1) As String
    Dim o(1) As Object
    Say TypeName(b) & CStr(VarType(b)) & CStr(IsArray(b))
    b = StrConv("abc", vbFromUnicode)
    Say TypeName(b) & CStr(VarType(b)) & CStr(IsArray(b))
    Say TypeName(c) & CStr(VarType(c)) & CStr(IsArray(c)) & CStr(IsEmpty(c)) & CStr(IsNull(c))
    Say TypeName(s) & TypeName(o) & CStr(IsObject(o))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0094()
    On Error GoTo h
    Dim n As Integer
    Dim w As Variant
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    w = v
    v(0) = 1
    v(1) = 2
    n = 3
    v(n) = 255
    Say CStr(v(0)) & CStr(v(1)) & CStr(v(3)) & TypeName(v(3)) & CStr(w(0)) & CStr(w(3))
    w = v
    v(2) = "7"
    v(1) = 2.5
    Say CStr(v(2)) & CStr(v(1)) & CStr(w(2)) & CStr(w(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0095()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    v(0) = 1
    v(0) = 256
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0096()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    v(0) = 1
    v(0) = -1
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0097()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    v(4) = 1
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0098()
    On Error GoTo h
    Dim v As Variant
    v = Array(1, 2)
    v(0) = v
    v(1) = 5
    Say TypeName(v(0)) & CStr(v(0)(1)) & CStr(v(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0099()
    On Error GoTo h
    Dim v As Variant
    Dim o As New ByteBox
    o.Text = "x"
    v = Array(1, 2)
    Set v(0) = o
    v(1) = 5
    Say TypeName(v(0)) & v(0).Text & CStr(v(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0100()
    On Error GoTo h
    Dim a(1) As Long
    Dim v As Variant
    v = a
    v(0) = 5
    v(1) = 70000
    Say TypeName(v(0)) & CStr(v(0) + v(1)) & CStr(a(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub Run()
    Dim r As String
    On Error Resume Next
    Acc = ""
    Err.Clear
    P0081
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds with a side effect", r
    Acc = ""
    Err.Clear
    P0082
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes to text", r
    Acc = ""
    Err.Clear
    P0083
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant longs to text", r
    Acc = ""
    Err.Clear
    P0084
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes text of two dimensions", r
    Acc = ""
    Err.Clear
    P0085
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function result kept", r
    Acc = ""
    Err.Clear
    P0086
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes elements of variants", r
    Acc = ""
    Err.Clear
    P0087
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes element out of range", r
    Acc = ""
    Err.Clear
    P0088
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes element below", r
    Acc = ""
    Err.Clear
    P0089
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "elements of variant arrays", r
    Acc = ""
    Err.Clear
    P0090
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "functions of other arrays", r
    Acc = ""
    Err.Clear
    P0091
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes late call of a function result", r
    Acc = ""
    Err.Clear
    P0092
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes element of a held array", r
    Acc = ""
    Err.Clear
    P0093
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes array variable types", r
    Acc = ""
    Err.Clear
    P0094
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes elements stored", r
    Acc = ""
    Err.Clear
    P0095
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes element stored too large", r
    Acc = ""
    Err.Clear
    P0096
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes element stored below zero", r
    Acc = ""
    Err.Clear
    P0097
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes element stored out of range", r
    Acc = ""
    Err.Clear
    P0098
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes element stored in the array itself", r
    Acc = ""
    Err.Clear
    P0099
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes objects in elements", r
    Acc = ""
    Err.Clear
    P0100
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "longs elements stored", r
End Sub
