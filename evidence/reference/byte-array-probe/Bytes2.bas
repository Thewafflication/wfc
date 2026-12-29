Attribute VB_Name = "Bytes2"
Option Explicit

Public Sub P0041()
    On Error GoTo h
    Dim a(1) As Double
    Dim v As Variant
    v = a
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0042()
    On Error GoTo h
    Dim a(1) As Boolean
    Dim v As Variant
    v = a
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0043()
    On Error GoTo h
    Dim a(1) As Variant
    Dim v As Variant
    v = a
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0044()
    On Error GoTo h
    Dim a(1) As Integer
    Dim v As Variant
    v = a
    SayV Len(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0045()
    On Error GoTo h
    SayV LenB(Array(1, 2))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0046()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV AscB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0047()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV AscW(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0048()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV LenB(MidB(v, 2, 2))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0049()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV LenB(LeftB(v, 3))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0050()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV AscB(RightB(v, 1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0051()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(Mid(v, 2, 1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0052()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV AscW(Left(v, 1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0053()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV InStrB(v, ChrB(99))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0054()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV InStr(v, ChrW(25699))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0055()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(UCase(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0056()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(Trim(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0057()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(Replace(v, ChrW(25699), ""))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0058()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV AscW(StrReverse(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0059()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV StrComp(v, v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0060()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(CStr(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0061()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(v & "x")
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0062()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Val(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0063()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(StrConv(v, vbUpperCase))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0064()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV StrConv(v, vbUnicode)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0065()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV LenB(StrConv(v, vbFromUnicode))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0066()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV IsNumeric(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0067()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Hex(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0068()
    On Error GoTo h
    Dim a(1) As Long
    Dim v As Variant
    v = a
    SayV MidB(v, 1, 1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0069()
    On Error GoTo h
    Dim a(1) As Long
    Dim v As Variant
    v = a
    SayV v & ""
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0070()
    On Error GoTo h
    Dim b() As Byte
    Dim c() As Byte
    Dim v As Variant
    Dim w As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    w = v
    c = b
    b(0) = 1
    v(0) = 2
    w(0) = 3
    c(0) = 4
    Say CStr(b(0)) & CStr(v(0)) & CStr(w(0)) & CStr(c(0))
    b = v
    v(0) = 5
    Say CStr(b(0)) & CStr(v(0)) & CStr(w(0)) & CStr(c(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0071()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    Say BfChangeVal(v) & "," & CStr(v(0))
    Say BfChangeRef(v) & "," & CStr(v(0))
    Say BfChangeVal(b) & "," & CStr(b(0))
    Say BfChangeRef(b) & "," & CStr(b(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0072()
    On Error GoTo h
    Dim o As Object
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    Set o = New ByteBox
    Say o.Take(v) & "," & o.Take(b)
    Say o.ChangeVal(v) & "," & CStr(v(0))
    Say o.ChangeVal(b) & "," & CStr(b(0))
    o.Change v
    Say CStr(v(0))
    Say o.Replace(v)
    Say TypeName(v)
    v = b
    o.Held = v
    v(0) = 9
    b = o.Held
    Say CStr(b(0)) & "," & CStr(v(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0073()
    On Error GoTo h
    Dim a(1) As Variant
    Dim c As New Collection
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    a(0) = v
    a(1) = a(0)
    c.Add v
    v(0) = 9
    a(0)(0) = 8
    Say CStr(v(0)) & "," & CStr(a(0)(0)) & "," & CStr(a(1)(0)) & "," & CStr(c(1)(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0074()
    On Error GoTo h
    Dim a(1 To 3, -2 To 5) As Byte
    Dim v As Variant
    v = a
    Say CStr(LBound(v)) & CStr(UBound(v)) & CStr(LBound(v, 2)) & CStr(UBound(v, 2))
    Say BfBounds(v) & "," & BfBounds(a)
    Say CStr(UBound(v, "2")) & CStr(UBound(v, 1.6))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0075()
    On Error GoTo h
    Dim a(3) As Byte
    Dim v As Variant
    v = a
    Say CStr(UBound(v, 2))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0076()
    On Error GoTo h
    Dim v As Variant
    v = 5
    Say CStr(UBound(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0077()
    On Error GoTo h
    Dim v As Variant
    Say CStr(UBound(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0078()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    v = b
    Say CStr(UBound(v))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0079()
    On Error GoTo h
    Dim v As Variant
    v = Array(1, BfText("abc"), Array(1, 2))
    Say CStr(UBound(v(1))) & CStr(UBound(v(2))) & CStr(LBound(v(1)))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0080()
    On Error GoTo h
    Dim o As Object
    Set o = New ByteBox
    o.Held = BfText("abc")
    Say CStr(UBound(o.Held)) & TypeName(o.Held)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub Run()
    Dim r As String
    On Error Resume Next
    Acc = ""
    Err.Clear
    P0041
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant double array", r
    Acc = ""
    Err.Clear
    P0042
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant boolean array", r
    Acc = ""
    Err.Clear
    P0043
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant variant array", r
    Acc = ""
    Err.Clear
    P0044
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "len variant integer array", r
    Acc = ""
    Err.Clear
    P0045
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb array function", r
    Acc = ""
    Err.Clear
    P0046
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes ascb", r
    Acc = ""
    Err.Clear
    P0047
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes asc", r
    Acc = ""
    Err.Clear
    P0048
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes midb", r
    Acc = ""
    Err.Clear
    P0049
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes leftb", r
    Acc = ""
    Err.Clear
    P0050
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes rightb", r
    Acc = ""
    Err.Clear
    P0051
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes mid", r
    Acc = ""
    Err.Clear
    P0052
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes left", r
    Acc = ""
    Err.Clear
    P0053
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes instrb", r
    Acc = ""
    Err.Clear
    P0054
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes instr", r
    Acc = ""
    Err.Clear
    P0055
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes ucase", r
    Acc = ""
    Err.Clear
    P0056
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes trim", r
    Acc = ""
    Err.Clear
    P0057
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes replace", r
    Acc = ""
    Err.Clear
    P0058
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes strreverse", r
    Acc = ""
    Err.Clear
    P0059
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes strcomp", r
    Acc = ""
    Err.Clear
    P0060
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes cstr", r
    Acc = ""
    Err.Clear
    P0061
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes concat", r
    Acc = ""
    Err.Clear
    P0062
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes val", r
    Acc = ""
    Err.Clear
    P0063
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes strconv upper", r
    Acc = ""
    Err.Clear
    P0064
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes strconv unicode", r
    Acc = ""
    Err.Clear
    P0065
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes strconv from unicode", r
    Acc = ""
    Err.Clear
    P0066
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes isnumeric", r
    Acc = ""
    Err.Clear
    P0067
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant bytes hex", r
    Acc = ""
    Err.Clear
    P0068
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant longs midb", r
    Acc = ""
    Err.Clear
    P0069
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "variant longs concat", r
    Acc = ""
    Err.Clear
    P0070
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes copies apart", r
    Acc = ""
    Err.Clear
    P0071
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes copies in calls", r
    Acc = ""
    Err.Clear
    P0072
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes copies in late calls", r
    Acc = ""
    Err.Clear
    P0073
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes copies in elements", r
    Acc = ""
    Err.Clear
    P0074
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds of variants", r
    Acc = ""
    Err.Clear
    P0075
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds of variants bad dimension", r
    Acc = ""
    Err.Clear
    P0076
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds of a number", r
    Acc = ""
    Err.Clear
    P0077
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds of empty", r
    Acc = ""
    Err.Clear
    P0078
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds of unallocated", r
    Acc = ""
    Err.Clear
    P0079
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds of nested", r
    Acc = ""
    Err.Clear
    P0080
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bounds of object property", r
End Sub
