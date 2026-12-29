Attribute VB_Name = "Bytes4"
Option Explicit

Public Sub P0101()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim b() As Byte
    b = StrConv("abc", vbFromUnicode)
    k.Change b
    Say CStr(b(0))
    Say CStr(k.Swap(b)) & "," & CStr(b(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0102()
    On Error GoTo h
    Dim b() As Byte
    b = StrConv("abc", vbFromUnicode)
    AfSet b, 1, 200
    Say b(0) & "," & b(1) & "," & b(2)
    Call AfSet(b, 2, 201)
    Say CStr(b(2))
    AfSet (b), 0, 5
    Say CStr(b(0))
    AfSetVal b, 0, 5
    Say CStr(b(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0103()
    On Error GoTo h
    Dim b() As Byte
    b = StrConv("abc", vbFromUnicode)
    Say AfRead(b)
    Say CStr(AfCount(b))
    Say b(0) & "," & UBound(b)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0104()
    On Error GoTo h
    Dim b() As Byte
    b = StrConv("abc", vbFromUnicode)
    AfOn b
    Say b(0) & "," & b(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0105()
    On Error GoTo h
    Dim a(2) As Integer
    AfSet a, 1, 300
    Say a(0) & "," & a(1)
    Say AfRead(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0106()
    On Error GoTo h
    Dim a() As Long
    ReDim a(1 To 3)
    AfSet a, 2, 70000
    AfSet a, 3, "12"
    Say a(1) & "," & a(2) & "," & a(3)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0107()
    On Error GoTo h
    Dim a(1) As Single
    AfSet a, 1, 0.1
    Say a(1) & TypeName(a(1))
    Say AfRead(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0108()
    On Error GoTo h
    Dim a(1) As Double
    AfSet a, 0, 0.1
    Say a(0) & TypeName(a(0))
    Say AfRead(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0109()
    On Error GoTo h
    Dim a(1) As Boolean
    AfSet a, 1, 5
    Say a(0) & "," & a(1)
    Say AfRead(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0110()
    On Error GoTo h
    Dim a() As String
    a = Split("x y z")
    AfSet a, 1, 7
    Say Join(a, ",")
    Say AfRead(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0111()
    On Error GoTo h
    Dim a(1) As Date
    AfSet a, 1, 2.5
    Say CStr(CDbl(a(1))) & TypeName(a(1))
    Say TypeName(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0112()
    On Error GoTo h
    Dim a(1) As Currency
    AfSet a, 0, 1.23456
    Say a(0) & TypeName(a(0))
    Say AfRead(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0113()
    On Error GoTo h
    Dim a(1) As Variant
    AfSet a, 0, "t"
    AfSet a, 1, 3
    Say a(0) & TypeName(a(0)) & a(1) & TypeName(a(1))
    Say AfRead(a)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0114()
    On Error GoTo h
    Dim a(1) As Object
    Dim c(1) As ByteBox
    AfObject a
    Say a(0).Text
    AfObject c
    Say c(0).Text & (c(1) Is Nothing)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0115()
    On Error GoTo h
    Dim a(1, 2) As Byte
    Dim s() As String
    ReDim s(2, 3)
    AfCell a
    AfCell s
    Say a(1, 2) & "," & s(1, 2) & "," & a(0, 2)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0116()
    On Error GoTo h
    Dim r As ArrayRecord
    ReDim r.Bytes(2)
    AfSet r.Bytes, 1, 15
    Say r.Bytes(0) & "," & r.Bytes(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0117()
    On Error GoTo h
    Dim b(1) As Byte
    AfTwo b, b
    Say b(0) & "," & b(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0118()
    On Error GoTo h
    Dim b(1) As Byte
    Dim c(1) As Long
    AfTwo b, c
    Say b(0) & "," & b(1) & "," & c(0) & "," & c(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0119()
    On Error GoTo h
    ReDim Pool(2)
    AfShared Pool
    Say Pool(0) & "," & Pool(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0120()
    On Error GoTo h
    ReDim Pool(2)
    AfSharedOnly Pool
    Say Pool(0) & "," & Pool(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0121()
    On Error GoTo h
    Dim b(1) As Byte
    AfOptional b
    AfOptional
    AfOptional v:=b
    Say CStr(b(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0122()
    On Error GoTo h
    Dim b(1) As Byte
    AfRest b
    Say CStr(b(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0123()
    On Error GoTo h
    Dim b(1) As Byte
    AfFixed b
    Say CStr(b(0))
    AfBytes b
    Say CStr(b(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0124()
    On Error GoTo h
    Dim k As New ArrayBox
    Dim b() As Byte
    k.Own
    b = k.Data
    Say b(0) & "," & b(1) & "," & UBound(b)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0125()
    On Error GoTo h
    Dim b(1) As Byte
    AfSet b, 0, 5
    AfSet b, 0, 300
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0126()
    On Error GoTo h
    Dim b(1) As Byte
    b(0) = 4
    On Error Resume Next
    AfSet b, 0, 300
    Say Err.Number & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0127()
    On Error GoTo h
    Dim b(1) As Byte
    AfSet b, 0, "x"
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0128()
    On Error GoTo h
    Dim b(1) As Byte
    AfSet b, 2, 1
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0129()
    On Error GoTo h
    Dim b(1) As Byte
    On Error Resume Next
    AfFail b
    Say Err.Number & "," & Err.Description & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0130()
    On Error GoTo h
    Dim b() As Byte
    AfSet b, 0, 1
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0131()
    On Error GoTo h
    Dim b() As Byte
    ReDim b(1)
    b(0) = 3
    AfRedim b
    Say UBound(b) & "," & b(0) & "," & b(4)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0132()
    On Error GoTo h
    Dim b() As Byte
    AfRedim b
    Say UBound(b) & "," & b(0) & "," & b(4)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0133()
    On Error GoTo h
    Dim b() As String
    AfRedim b
    Say UBound(b) & "," & b(0) & "," & b(4)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0134()
    On Error GoTo h
    Dim b(1) As Byte
    On Error Resume Next
    b(0) = 3
    AfRedim b
    Say Err.Number & "," & UBound(b) & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0135()
    On Error GoTo h
    Dim b() As Byte
    On Error Resume Next
    ReDim b(1)
    b(0) = 3
    AfRedimLong b
    Say Err.Number & "," & UBound(b) & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0136()
    On Error GoTo h
    Dim b() As Long
    ReDim b(1)
    AfRedimLong b
    Say UBound(b) & "," & b(2)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0137()
    On Error GoTo h
    Dim b() As Byte
    b = StrConv("abc", vbFromUnicode)
    AfPreserve b
    Say UBound(b) & "," & b(0) & "," & b(5)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0138()
    On Error GoTo h
    Dim b(1) As Byte
    On Error Resume Next
    b(0) = 3
    AfPreserve b
    Say Err.Number & "," & UBound(b) & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0139()
    On Error GoTo h
    Dim b() As Byte
    On Error Resume Next
    ReDim b(1)
    AfErase b
    Say CStr(Err.Number)
    Err.Clear
    Say CStr(UBound(b))
    Say CStr(Err.Number)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0140()
    On Error GoTo h
    Dim b(1) As Byte
    On Error Resume Next
    b(1) = 3
    AfErase b
    Say Err.Number & "," & UBound(b) & "," & b(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0141()
    On Error GoTo h
    Dim b(1) As String
    On Error Resume Next
    b(1) = "x"
    AfErase b
    Say Err.Number & "," & UBound(b) & "," & b(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0142()
    On Error GoTo h
    Dim b() As Byte
    On Error Resume Next
    ReDim b(1)
    b(0) = 3
    AfAssign b, "new"
    Say Err.Number & "," & UBound(b) & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0143()
    On Error GoTo h
    Dim b() As Long
    On Error Resume Next
    ReDim b(1)
    b(0) = 3
    AfAssign b, 5
    Say Err.Number & "," & UBound(b) & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0144()
    On Error GoTo h
    Dim b() As Byte
    Dim c() As Byte
    On Error Resume Next
    ReDim b(1)
    c = StrConv("wxyz", vbFromUnicode)
    AfAssign b, c
    Say Err.Number & "," & UBound(b) & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0145()
    On Error GoTo h
    Dim b() As Byte
    Dim c(2) As Long
    On Error Resume Next
    ReDim b(1)
    b(0) = 3
    AfAssign b, c
    Say Err.Number & "," & UBound(b) & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0146()
    On Error GoTo h
    Dim v As Variant
    Dim b() As Byte
    b = StrConv("abc", vbFromUnicode)
    v = b
    AfSet v, 0, 44
    AfPreserve v
    Say v(0) & "," & UBound(v) & "," & b(0)
    AfErase v
    Say TypeName(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0147()
    On Error GoTo h
    Dim o As Object
    Dim a(1) As Long
    Dim s(1) As String
    Set o = New ArrayBox
    o.Change a
    o.Change s
    Say a(0) & "," & s(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0148()
    On Error GoTo h
    Dim a() As Long
    Dim s() As String
    AfRedim a
    AfRedim s
    Say UBound(a) & "," & a(4) & "," & UBound(s) & "," & s(4)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0149()
    On Error GoTo h
    Dim b(1) As Byte
    AfSet b, 1, AfPut(b, 7)
    Say b(0) & "," & b(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0150()
    On Error GoTo h
    Dim v As Variant
    Dim c(1) As Byte
    v = c
    AfRedim v
    Say UBound(v) & "," & v(4) & "," & TypeName(v)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0151()
    On Error GoTo h
    Dim b() As Long
    ReDim b(1)
    b(1) = 5
    AfRedimLong b
    Say UBound(b) & "," & b(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0152()
    On Error GoTo h
    Dim a(1) As Long
    AfResume a
    Say a(0) & "," & a(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0153()
    On Error GoTo h
    Dim b(1) As Byte
    On Error Resume Next
    AfSetObject b
    Say Err.Number & "," & b(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub Run()
    Dim r As String
    On Error Resume Next
    Acc = ""
    Err.Clear
    P0101
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given bytes to a method", r
    Acc = ""
    Err.Clear
    P0102
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given bytes to a procedure", r
    Acc = ""
    Err.Clear
    P0103
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given bytes read only", r
    Acc = ""
    Err.Clear
    P0104
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given bytes passed on", r
    Acc = ""
    Err.Clear
    P0105
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given integers", r
    Acc = ""
    Err.Clear
    P0106
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given longs", r
    Acc = ""
    Err.Clear
    P0107
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given singles", r
    Acc = ""
    Err.Clear
    P0108
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given doubles", r
    Acc = ""
    Err.Clear
    P0109
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given booleans", r
    Acc = ""
    Err.Clear
    P0110
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given strings", r
    Acc = ""
    Err.Clear
    P0111
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given dates", r
    Acc = ""
    Err.Clear
    P0112
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given currencies", r
    Acc = ""
    Err.Clear
    P0113
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given variants", r
    Acc = ""
    Err.Clear
    P0114
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given objects", r
    Acc = ""
    Err.Clear
    P0115
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given two dimensions", r
    Acc = ""
    Err.Clear
    P0116
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given a field of a record", r
    Acc = ""
    Err.Clear
    P0117
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given the same array twice", r
    Acc = ""
    Err.Clear
    P0118
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given two arrays", r
    Acc = ""
    Err.Clear
    P0119
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given a shared array", r
    Acc = ""
    Err.Clear
    P0120
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given a shared array changed only itself", r
    Acc = ""
    Err.Clear
    P0121
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given to an optional parameter", r
    Acc = ""
    Err.Clear
    P0122
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given to a param array", r
    Acc = ""
    Err.Clear
    P0123
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given an array parameter", r
    Acc = ""
    Err.Clear
    P0124
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given own bytes", r
    Acc = ""
    Err.Clear
    P0125
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given value too large", r
    Acc = ""
    Err.Clear
    P0126
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given value too large kept", r
    Acc = ""
    Err.Clear
    P0127
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given text for a byte", r
    Acc = ""
    Err.Clear
    P0128
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given out of range", r
    Acc = ""
    Err.Clear
    P0129
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given to a procedure that fails", r
    Acc = ""
    Err.Clear
    P0130
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given without elements", r
    Acc = ""
    Err.Clear
    P0131
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim", r
    Acc = ""
    Err.Clear
    P0132
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim without elements", r
    Acc = ""
    Err.Clear
    P0133
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim of strings", r
    Acc = ""
    Err.Clear
    P0134
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim of a fixed array", r
    Acc = ""
    Err.Clear
    P0135
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim as long", r
    Acc = ""
    Err.Clear
    P0136
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim as long of longs", r
    Acc = ""
    Err.Clear
    P0137
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim preserve", r
    Acc = ""
    Err.Clear
    P0138
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim preserve of a fixed array", r
    Acc = ""
    Err.Clear
    P0139
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given erase", r
    Acc = ""
    Err.Clear
    P0140
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given erase of a fixed array", r
    Acc = ""
    Err.Clear
    P0141
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given erase of a fixed string array", r
    Acc = ""
    Err.Clear
    P0142
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given a string assigned", r
    Acc = ""
    Err.Clear
    P0143
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given a number assigned", r
    Acc = ""
    Err.Clear
    P0144
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given an array assigned", r
    Acc = ""
    Err.Clear
    P0145
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given an array of another type assigned", r
    Acc = ""
    Err.Clear
    P0146
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given a variant that holds bytes", r
    Acc = ""
    Err.Clear
    P0147
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given in late calls", r
    Acc = ""
    Err.Clear
    P0148
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given longs without elements", r
    Acc = ""
    Err.Clear
    P0149
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given bytes to a call within a call", r
    Acc = ""
    Err.Clear
    P0150
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim of a variant with a fixed array", r
    Acc = ""
    Err.Clear
    P0151
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given redim as the same type", r
    Acc = ""
    Err.Clear
    P0152
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given longs changed after an error inside", r
    Acc = ""
    Err.Clear
    P0153
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "given an object assigned", r
End Sub
