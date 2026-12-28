Attribute VB_Name = "Bytes1"
Option Explicit

Public Sub P0001()
    On Error GoTo h
    Say TypeName(BfText("abcd"))
    Say CStr(VarType(BfText("abcd")))
    Say BfTake(BfText("abcd"))
    Say CStr(UBound(BfText("abcd")))
    Say CStr(IsArray(BfText("abcd")))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0002()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = BfText("abc")
    v = BfText("abc")
    Say CStr(UBound(b)) & "," & CStr(b(2))
    Say TypeName(v) & CStr(UBound(v)) & "," & CStr(v(2))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0003()
    On Error GoTo h
    Say TypeName(BfWide("abcd"))
    Say CStr(VarType(BfWide("abcd")))
    Say BfTake(BfWide("abcd"))
    Say CStr(UBound(BfWide("abcd")))
    Say CStr(IsArray(BfWide("abcd")))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0004()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = BfWide("abc")
    v = BfWide("abc")
    Say CStr(UBound(b)) & "," & CStr(b(2))
    Say TypeName(v) & CStr(UBound(v)) & "," & CStr(v(2))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0005()
    On Error GoTo h
    Say TypeName(BfCopy("abcd"))
    Say CStr(VarType(BfCopy("abcd")))
    Say BfTake(BfCopy("abcd"))
    Say CStr(UBound(BfCopy("abcd")))
    Say CStr(IsArray(BfCopy("abcd")))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0006()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = BfCopy("abc")
    v = BfCopy("abc")
    Say CStr(UBound(b)) & "," & CStr(b(2))
    Say TypeName(v) & CStr(UBound(v)) & "," & CStr(v(2))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0007()
    On Error GoTo h
    Say TypeName(BfText(""))
    Say CStr(LBound(BfText("")))
    Say CStr(UBound(BfText("")))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0008()
    On Error GoTo h
    Dim v As Variant
    v = "ab"
    Say TypeName(BfVar(v))
    Say CStr(UBound(BfVar(v)))
    v = StrConv("abc", vbFromUnicode)
    Say TypeName(v)
    Say CStr(UBound(BfVar(v)))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0009()
    On Error GoTo h
    Say TypeName(BfVar(BfText("abc")))
    Say CStr(UBound(BfVar(BfText("abc"))))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0010()
    On Error GoTo h
    Say TypeName(BfVar(5))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0011()
    On Error GoTo h
    Dim a(1 To 2) As Long
    Say TypeName(BfVar(a))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0012()
    On Error GoTo h
    Say TypeName(BfVar(Empty))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0013()
    On Error GoTo h
    Dim a(1 To 2) As Long
    Say TypeName(BfLongs(a))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0014()
    On Error GoTo h
    Say TypeName(BfLongs("ab"))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0015()
    On Error GoTo h
    Say TypeName(BfLongs(BfText("ab")))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0016()
    On Error GoTo h
    Say TypeName(BfNone())
    Say CStr(VarType(BfNone()))
    Say CStr(IsArray(BfNone()))
    Say CStr(UBound(BfNone()))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0017()
    On Error GoTo h
    Say TypeName(BfTwice())
    Say CStr(UBound(BfTwice()))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0018()
    On Error GoTo h
    Say CStr(BfText("abcd")(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0019()
    On Error GoTo h
    Say BfRef(BfText("abc"))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0020()
    On Error GoTo h
    Say StrConv(BfText("abc"), vbUnicode)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0021()
    On Error GoTo h
    Dim s As String
    s = BfWide("abc")
    Say s
    s = BfText("abc")
    Say CStr(LenB(s)) & "," & CStr(Len(s))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0022()
    On Error GoTo h
    Dim o As New ByteBox
    Dim b() As Byte
    o.Text = "abc"
    Say TypeName(o.Data)
    Say BfTake(o.Data)
    b = o.Data
    Say CStr(UBound(b))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0023()
    On Error GoTo h
    Dim o As Object
    Dim b() As Byte
    Set o = New ByteBox
    o.Text = "abc"
    Say TypeName(o.Data)
    Say BfTake(o.Data)
    b = o.Data
    Say CStr(UBound(b))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0024()
    On Error GoTo h
    Dim b() As Byte
    Dim n As Long
    For n = 1 To 5
        b = StrConv(String$(n, "A"), vbFromUnicode)
        Say CStr(UBound(b)) & ":" & CStr(b(UBound(b)))
    Next n
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0025()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv(String$(65537, "z"), vbFromUnicode)
    Say CStr(UBound(b)) & "," & CStr(b(65536))
    Say CStr(UBound(BfCopy(String$(65537, "z"))))
    Say CStr(UBound(BfText(String$(65537, "z"))))
    v = StrConv(String$(65537, "z"), vbFromUnicode)
    b = v
    Say CStr(UBound(b))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0026()
    On Error GoTo h
    Dim b() As Byte
    Dim i As Long
    b = StrConv(ChrW(233) & ChrW(8364) & ChrW(255), vbFromUnicode)
    For i = 0 To UBound(b)
        Say CStr(b(i))
    Next i
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0027()
    On Error GoTo h
    Dim b() As Byte
    b = ChrB(65)
    Say CStr(UBound(b)) & "," & CStr(b(0))
    b = ChrB(65) & ChrB(66) & ChrB(67)
    Say CStr(UBound(b)) & "," & CStr(b(2))
    b = MidB("abcd", 2, 3)
    Say CStr(UBound(b)) & "," & CStr(b(0)) & "," & CStr(b(1)) & "," & CStr(b(2))
    b = LeftB("abcd", 5)
    Say CStr(UBound(b)) & "," & CStr(b(4))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0028()
    On Error GoTo h
    Dim b() As Byte
    Dim c() As Byte
    Dim s As String
    b = StrConv("abc", vbFromUnicode)
    s = b
    Say CStr(LenB(s)) & "," & CStr(Len(s))
    c = s
    Say CStr(UBound(c)) & "," & CStr(c(2))
    Say CStr(LenB(CStr(b)))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0029()
    On Error GoTo h
    Dim b() As Byte
    Dim s As String
    Dim i As Long
    s = ChrW(&HD83D) & ChrW(&HDE00) & ChrW(&HD83D)
    b = s
    For i = 0 To UBound(b)
        Say CStr(b(i))
    Next i
    s = b
    Say CStr(Len(s)) & "," & CStr(AscW(Mid(s, 3, 1)))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0030()
    On Error GoTo h
    Dim b() As Byte
    b = StrConv("abc", vbFromUnicode)
    Say StrConv(b, vbUnicode)
    Say StrConv(StrConv("abc", vbFromUnicode), vbUnicode)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0031()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0032()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    b = StrConv("abcd", vbFromUnicode)
    v = b
    SayV Len(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0033()
    On Error GoTo h
    Dim v As Variant
    v = BfText("abc")
    SayV LenB(v)
    SayV Len(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0034()
    On Error GoTo h
    Dim b(5 To 7) As Byte
    Dim v As Variant
    v = b
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0035()
    On Error GoTo h
    Dim v As Variant
    v = BfText("")
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0036()
    On Error GoTo h
    Dim b() As Byte
    Dim v As Variant
    v = b
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0037()
    On Error GoTo h
    Dim b(1, 2) As Byte
    Dim v As Variant
    v = b
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0038()
    On Error GoTo h
    Dim a(1) As Integer
    Dim v As Variant
    v = a
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0039()
    On Error GoTo h
    Dim a(1) As Long
    Dim v As Variant
    v = a
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0040()
    On Error GoTo h
    Dim a(1) As String
    Dim v As Variant
    v = a
    SayV LenB(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub Run()
    Dim r As String
    On Error Resume Next
    Acc = ""
    Err.Clear
    P0001
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function bftext", r
    Acc = ""
    Err.Clear
    P0002
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function bftext into variables", r
    Acc = ""
    Err.Clear
    P0003
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function bfwide", r
    Acc = ""
    Err.Clear
    P0004
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function bfwide into variables", r
    Acc = ""
    Err.Clear
    P0005
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function bfcopy", r
    Acc = ""
    Err.Clear
    P0006
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function bfcopy into variables", r
    Acc = ""
    Err.Clear
    P0007
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function empty text", r
    Acc = ""
    Err.Clear
    P0008
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function of variant text", r
    Acc = ""
    Err.Clear
    P0009
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function of variant bytes", r
    Acc = ""
    Err.Clear
    P0010
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function of variant number", r
    Acc = ""
    Err.Clear
    P0011
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function of variant longs", r
    Acc = ""
    Err.Clear
    P0012
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function of variant empty", r
    Acc = ""
    Err.Clear
    P0013
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "longs function of variant longs", r
    Acc = ""
    Err.Clear
    P0014
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "longs function of variant text", r
    Acc = ""
    Err.Clear
    P0015
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "longs function of variant bytes", r
    Acc = ""
    Err.Clear
    P0016
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function unassigned", r
    Acc = ""
    Err.Clear
    P0017
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function assigned twice", r
    Acc = ""
    Err.Clear
    P0018
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function element", r
    Acc = ""
    Err.Clear
    P0019
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function to array parameter", r
    Acc = ""
    Err.Clear
    P0020
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function to unicode", r
    Acc = ""
    Err.Clear
    P0021
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes function in text", r
    Acc = ""
    Err.Clear
    P0022
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes property", r
    Acc = ""
    Err.Clear
    P0023
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes property late", r
    Acc = ""
    Err.Clear
    P0024
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes odd lengths", r
    Acc = ""
    Err.Clear
    P0025
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes odd long text", r
    Acc = ""
    Err.Clear
    P0026
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes odd high characters", r
    Acc = ""
    Err.Clear
    P0027
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes odd from chrb and midb", r
    Acc = ""
    Err.Clear
    P0028
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes odd to text and back", r
    Acc = ""
    Err.Clear
    P0029
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes surrogates", r
    Acc = ""
    Err.Clear
    P0030
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "bytes odd unicode", r
    Acc = ""
    Err.Clear
    P0031
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant bytes", r
    Acc = ""
    Err.Clear
    P0032
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "len variant bytes", r
    Acc = ""
    Err.Clear
    P0033
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant bytes odd", r
    Acc = ""
    Err.Clear
    P0034
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant bytes lower bound", r
    Acc = ""
    Err.Clear
    P0035
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant bytes empty", r
    Acc = ""
    Err.Clear
    P0036
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant bytes unallocated", r
    Acc = ""
    Err.Clear
    P0037
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant bytes two dimensions", r
    Acc = ""
    Err.Clear
    P0038
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant integer array", r
    Acc = ""
    Err.Clear
    P0039
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant long array", r
    Acc = ""
    Err.Clear
    P0040
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "lenb variant string array", r
End Sub
