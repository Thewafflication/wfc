Attribute VB_Name = "Bytes5"
Option Explicit

Public Sub P0154()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim b() As Byte
    Dim c() As Byte
    b = StrConv("abc", vbFromUnicode)
    k.Data = b
    b(0) = 1
    c = k.Data
    Say UBound(c) & "," & c(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0155()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim b() As Byte
    Dim c() As Byte
    k.Data = b
    c = k.Data
    Say CStr(UBound(c))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0156()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim b() As Byte
    Dim c() As Byte
    b = StrConv("abc", vbFromUnicode)
    k.Changed = b
    c = k.Changed
    Say b(0) & "," & c(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0157()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim b() As Byte
    Dim c() As Byte
    b = StrConv("abc", vbFromUnicode)
    k.Grown = b
    c = k.Grown
    Say UBound(b) & "," & UBound(c) & "," & c(6)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0158()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim c() As Byte
    k.Data = BfText("wxyz")
    c = k.Data
    Say UBound(c) & "," & c(0)
    k.Changed = BfText("wxyz")
    c = k.Data
    Say UBound(c) & "," & c(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0159()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim j As New ArrayBox
    Dim c() As Byte
    k.Data = BfText("wxyz")
    j.Changed = k.Data
    c = j.Data
    Say UBound(c) & "," & c(0)
    c = k.Data
    Say CStr(c(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0160()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim s() As String
    Dim t() As String
    s = Split("a b c")
    k.Names(5) = s
    t = k.Names(5)
    Say k.Index & "," & Join(t, "-") & "," & Join(s, "-")
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0161()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim r As ArrayRecord
    Dim c() As Byte
    ReDim r.Bytes(2)
    r.Bytes(2) = 9
    k.Changed = r.Bytes
    c = k.Data
    Say r.Bytes(0) & "," & c(2)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0162()
    On Error GoTo h
    Dim a() As Long
    Dim c() As Long
    ReDim a(1)
    a(0) = 4
    AfHeld = a
    c = AfHeld
    Say a(0) & "," & c(0) & "," & AfCalls
    ArrayFns.AfHeld = a
    c = ArrayFns.AfHeld
    Say a(0) & "," & c(0) & "," & AfCalls
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0163()
    On Error GoTo h
    Dim b() As Byte
    Dim c() As Byte
    b = StrConv("abc", vbFromUnicode)
    With New ArrayBox
        .Changed = b
        c = .Data
    End With
    Say b(0) & "," & c(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0164()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim b(1) As Byte
    Dim v As Variant
    k.Anything = b
    v = k.Anything
    Say b(0) & "," & v(0) & TypeName(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0165()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim v As Variant
    v = BfText("abc")
    k.Anything = v
    Say v(0) & "," & k.Anything(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0166()
    On Error GoTo h
    Dim o As Object
    Dim b(1) As Byte
    Dim c() As Byte
    Set o = New ArrayBox
    o.Data = b
    c = o.Data
    Say CStr(UBound(c))
    o.Changed = b
    Say CStr(b(0))
    o.Anything = b
    Say CStr(b(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0167()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim v As Variant
    Dim c() As Byte
    v = BfText("abc")
    k.Changed = v
    c = k.Data
    Say v(0) & "," & UBound(c)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0168()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim v As Variant
    Dim a(1) As Long
    v = a
    k.Data = v
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0169()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim c() As Byte
    k.Data = StrConv("abc", vbFromUnicode)
    c = k.Data
    Say CStr(UBound(c))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0170()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim s() As String
    Dim t() As String
    On Error Resume Next
    k.Empties = s
    Say CStr(Err.Number)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0171()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim v As Variant
    v = "ab"
    k.Data = v
    Say CStr(UBound(k.Data))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0172()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim v As Variant
    k.Data = v
    Say "taken"
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub Run()
    Dim r As String
    On Error Resume Next
    Acc = ""
    Err.Clear
    P0154
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let bytes", r
    Acc = ""
    Err.Clear
    P0155
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let bytes without elements", r
    Acc = ""
    Err.Clear
    P0156
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let bytes changed by the property", r
    Acc = ""
    Err.Clear
    P0157
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let bytes grown by the property", r
    Acc = ""
    Err.Clear
    P0158
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a function result", r
    Acc = ""
    Err.Clear
    P0159
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let from another property", r
    Acc = ""
    Err.Clear
    P0160
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let strings with an index", r
    Acc = ""
    Err.Clear
    P0161
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a field of a record", r
    Acc = ""
    Err.Clear
    P0162
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let in a module", r
    Acc = ""
    Err.Clear
    P0163
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let in a with block", r
    Acc = ""
    Err.Clear
    P0164
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a variant property", r
    Acc = ""
    Err.Clear
    P0165
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a variant property of a variant", r
    Acc = ""
    Err.Clear
    P0166
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let in late calls", r
    Acc = ""
    Err.Clear
    P0167
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a variant that holds bytes", r
    Acc = ""
    Err.Clear
    P0168
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a variant that holds longs", r
    Acc = ""
    Err.Clear
    P0169
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a string", r
    Acc = ""
    Err.Clear
    P0170
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let strings without elements", r
    Acc = ""
    Err.Clear
    P0171
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let a variant that holds text", r
    Acc = ""
    Err.Clear
    P0172
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "let an empty variant", r
End Sub
