Attribute VB_Name = "Bytes6"
Option Explicit

Public Sub P0173()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    Say LBound(r.Bytes) & ".." & UBound(r.Bytes) & "," & LBound(r.Longs) & ".." _
        & UBound(r.Longs)
    Say LBound(r.Longs, 1) & "," & UBound(r.Inner) & "," & UBound(r.Inner(1).N)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0174()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    Say CStr(UBound(r.Bytes, 2))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0175()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    Say TypeName(r.Bytes) & VarType(r.Bytes) & IsArray(r.Bytes)
    Say TypeName(r.Longs) & TypeName(r.Numbers) & TypeName(r.Flags) _
        & TypeName(r.Singles) & TypeName(r.Doubles)
    Say TypeName(r.Dates) & TypeName(r.Money) & TypeName(r.Names) & TypeName(r.Vars)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0176()
    Dim r As FixedRecord
    Dim v As Variant
    On Error GoTo h
    RfFill r
    v = r.Bytes
    v(0) = 9
    Say TypeName(v) & v(0) & "," & v(2) & "," & r.Bytes(0)
    v = r.Longs
    Say TypeName(v) & LBound(v) & ".." & UBound(v) & "=" & v(1)
    v = r.Dates
    Say TypeName(v) & Year(v(1))
    v = r.Money
    Say TypeName(v) & v(0)
    v = r.Vars
    Say TypeName(v) & v(0) & v(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0177()
    Dim r As FixedRecord
    Dim b() As Byte
    Dim s() As String
    On Error GoTo h
    RfFill r
    b = r.Bytes
    b(0) = 8
    Say UBound(b) & "," & b(0) & "," & b(2) & "," & r.Bytes(0)
    s = r.Names
    Say s(0) & s(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0178()
    Dim r As FixedRecord
    Dim a As ArrayRecord
    On Error GoTo h
    RfFill r
    a.Bytes = r.Bytes
    a.Bytes(1) = 7
    Say UBound(a.Bytes) & "," & a.Bytes(1) & "," & r.Bytes(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0179()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfBytes r.Bytes
    Say r.Bytes(0) & "," & r.Bytes(1) & "," & r.Bytes(2)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0180()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfBytes r.Bytes()
    Say CStr(r.Bytes(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0181()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfFill Shared1
    RfLongs Shared1.Longs
    Say Shared1.Longs(1) & "," & Shared1.Longs(2) & "," & Shared1.Longs(3) & "," _
        & RfEnds(Shared1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0182()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfNames r.Names
    Say r.Names(0) & "," & r.Names(1) & "."
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0183()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfInner r.Inner
    Say r.Inner(0).S & r.Inner(0).N(1) & "," & r.Inner(1).S & r.Inner(1).N(0) _
        & r.Inner(1).N(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0184()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfDates r.Dates
    Say CStr(Day(r.Dates(0)))
    RfVars r.Vars
    Say r.Vars(0) & TypeName(r.Vars(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0185()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfGrow r.Bytes
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0186()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfErase r.Bytes
    Say RfJoin(r.Bytes)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0187()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    On Error Resume Next
    RfFail r.Bytes
    Say Err.Number & "," & r.Bytes(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0188()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfSet r.Bytes, 1, 200
    Say r.Bytes(0) & "," & r.Bytes(1) & "," & r.Bytes(2)
    AfSet r.Longs, 2, 70000
    Say CStr(r.Longs(2))
    AfSet r.Names, 1, 7
    Say r.Names(0) & r.Names(1)
    AfSet r.Flags, 0, 5
    AfSet r.Singles, 0, 0.1
    AfSet r.Dates, 0, 2
    AfSet r.Money, 1, "2.5"
    Say r.Flags(0) & "," & r.Singles(0) & "," & CDbl(r.Dates(0)) & "," & r.Money(1)
    AfSet r.Vars, 1, 3
    Say CStr(r.Vars(1))
    Say RfEnds(r)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0189()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    Say AfRead(r.Bytes)
    Say AfRead(r.Longs)
    Say AfRead(r.Doubles)
    Say CStr(AfCount(r.Longs))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0190()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfSet (r.Bytes), 0, 5
    AfSetVal r.Bytes, 0, 6
    Say CStr(r.Bytes(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0191()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfRedim r.Bytes
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0192()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfErase r.Bytes
    Say RfJoin(r.Bytes)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0193()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfAssign r.Bytes, "text"
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0194()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfTwo r.Bytes, r.Numbers
    Say r.Bytes(0) & "," & r.Numbers(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0195()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfObject r.Boxes
    Say r.Boxes(0).Text
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0196()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    AfRest r.Bytes
    Say CStr(r.Bytes(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0197()
    Dim r As FixedRecord
    Dim k As New ArrayBox
    Dim o As Object
    On Error GoTo h
    RfFill r
    k.Change r.Bytes
    Say CStr(r.Bytes(0))
    Set o = k
    r.Bytes(0) = 3
    o.Change r.Bytes
    Say CStr(r.Bytes(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0198()
    Dim r As FixedRecord
    Dim k As New ArrayBox
    On Error GoTo h
    RfFill r
    k.Anything = r.Bytes
    Say k.Anything(0) & "," & r.Bytes(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0199()
    Dim r As FixedRecord
    Dim q(1) As FixedRecord
    Dim i As Long
    On Error GoTo h
    RfFill r
    RfFill q(1)
    i = 1
    With q(i)
            RfBytes .Bytes
            AfSet .Longs, 1, 5
            Say UBound(.Longs) & "," & .Bytes(1) & "," & .Longs(1)
    End With
    AfSet q(1).Inner(1).N, 0, 6
    Say q(1).Inner(1).N(0) & q(1).Inner(1).S & "," & q(0).Bytes(1) & RfEnds(q(1))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0200()
    Dim r As FixedRecord
    Dim c As FixedRecord
    On Error GoTo h
    RfFill r
    RfBytes r.Bytes
    c = r
    AfSet c.Bytes, 0, 90
    AfSet c.Names, 0, "carl"
    RfNames r.Names
    Say c.Bytes(0) & c.Bytes(1) & c.Names(0) & "," & r.Bytes(0) & r.Bytes(1) _
        & r.Names(0) & c.Names(1)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0201()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    Say UBound(RfMade.Longs) & AfRead(RfMade.Longs)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0202()
    Dim r As FixedRecord
    Dim x As Variant
    Dim t As String
    On Error GoTo h
    RfFill r
    Say Join(r.Names, "+")
    For Each x In r.Longs
            t = t & x & ";"
    Next x
    Say t
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0203()
    Dim r As FixedRecord
    Dim s As String
    On Error GoTo h
    RfFill r
    s = r.Bytes
    Say CStr(LenB(s))
    Say CStr(Len(StrConv(r.Bytes, vbUnicode)))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0204()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    Erase r.Bytes
    Erase r.Names
    Erase r.Codes
    Erase r.Dates
    Say RfJoin(r.Bytes) & r.Names(0) & "." & Len(r.Codes(1)) & AscW(r.Codes(1)) _
        & CDbl(r.Dates(1)) & RfEnds(r)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0205()
    Dim r As FixedRecord
    Dim f As Integer
    Dim e As FixedRecord
    On Error GoTo h
    RfFill r
    f = FreeFile
    Open App.Path & "\record.tmp" For Binary As #f
    Put #f, , r.Bytes
    Put #f, , r.Longs
    Say CStr(LOF(f))
    Seek #f, 1
    Get #f, , e.Bytes
    Get #f, , e.Longs
    Close #f
    Kill App.Path & "\record.tmp"
    Say RfJoin(e.Bytes) & e.Longs(1) & "," & e.Longs(3)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0206()
    Dim r As FixedRecord
    Dim e As FixedRecord
    Dim v As Variant
    On Error GoTo h
    RfFill r
    v = e.Names
    Say Len(v(0)) & TypeName(v(0))
    v = e.Dates
    Say TypeName(v(0)) & CDbl(v(0))
    v = e.Boxes
    Say TypeName(v) & (v(0) Is Nothing)
    AfSet e.Money, 0, 1
    Say TypeName(e.Money(1)) & e.Money(0)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0207()
    Dim r As FixedRecord
    Dim o(1) As ByteBox
    Dim q() As ByteBox
    Dim v As Variant
    On Error GoTo h
    RfFill r
    ReDim q(1)
    v = o
    Say TypeName(v) & TypeName(o) & TypeName(q) & TypeName(r.Boxes) & VarType(o)
    Set o(0) = New ByteBox
    v = o
    Say TypeName(v) & TypeName(v(0))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0208()
    Dim r As FixedRecord
    Dim s(1) As String * 2
    Dim t() As String * 2
    On Error GoTo h
    RfFill r
    Say AscW(s(0)) & "," & Len(s(0))
    s(0) = "a"
    Say CStr(AscW(Mid$(s(0), 2)))
    Erase s
    Say AscW(s(0)) & "," & Len(s(0))
    ReDim t(1)
    Say CStr(AscW(t(1)))
    t(0) = "zz"
    ReDim Preserve t(3)
    Say t(0) & AscW(t(3))
    ReDim t(1)
    Say CStr(AscW(t(0)))
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0209()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfFill Shared1
    RfOuter Shared1.Bytes
    Say RfJoin(Shared1.Bytes)
    RfOuterAny Shared1.Bytes
    Say RfJoin(Shared1.Bytes)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub P0210()
    Dim r As FixedRecord
    On Error GoTo h
    RfFill r
    RfBoth r.Bytes, r.Bytes
    Say RfJoin(r.Bytes)
    AfTwo r.Bytes, r.Bytes
    Say RfJoin(r.Bytes)
    Exit Sub
h:
    Acc = Acc & "|err" & Err.Number & ":" & Err.Description
End Sub

Public Sub Run()
    Dim r As String
    On Error Resume Next
    Acc = ""
    Err.Clear
    P0173
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array bounds", r
    Acc = ""
    Err.Clear
    P0174
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array second dimension", r
    Acc = ""
    Err.Clear
    P0175
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array type names", r
    Acc = ""
    Err.Clear
    P0176
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array into a Variant", r
    Acc = ""
    Err.Clear
    P0177
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array into a typed array", r
    Acc = ""
    Err.Clear
    P0178
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array into an array in a record", r
    Acc = ""
    Err.Clear
    P0179
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array bytes to an array parameter", r
    Acc = ""
    Err.Clear
    P0180
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array bytes with parentheses", r
    Acc = ""
    Err.Clear
    P0181
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array longs in the same memory", r
    Acc = ""
    Err.Clear
    P0182
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array names to an array parameter", r
    Acc = ""
    Err.Clear
    P0183
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array records to an array parameter", r
    Acc = ""
    Err.Clear
    P0184
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array dates and variants to array parameters", r
    Acc = ""
    Err.Clear
    P0185
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array ReDim in the procedure", r
    Acc = ""
    Err.Clear
    P0186
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array Erase in the procedure", r
    Acc = ""
    Err.Clear
    P0187
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array an error in the procedure", r
    Acc = ""
    Err.Clear
    P0188
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array to a ByRef Variant", r
    Acc = ""
    Err.Clear
    P0189
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array read through a Variant", r
    Acc = ""
    Err.Clear
    P0190
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array to a Variant in parentheses and ByVal", r
    Acc = ""
    Err.Clear
    P0191
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array other bounds through a Variant", r
    Acc = ""
    Err.Clear
    P0192
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array Erase through a Variant", r
    Acc = ""
    Err.Clear
    P0193
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array another value through a Variant", r
    Acc = ""
    Err.Clear
    P0194
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array two arrays of one record", r
    Acc = ""
    Err.Clear
    P0195
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array objects through a Variant", r
    Acc = ""
    Err.Clear
    P0196
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array to a ParamArray", r
    Acc = ""
    Err.Clear
    P0197
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array to a method", r
    Acc = ""
    Err.Clear
    P0198
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array to a property", r
    Acc = ""
    Err.Clear
    P0199
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array in With and arrays of records", r
    Acc = ""
    Err.Clear
    P0200
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array after a copy of the record", r
    Acc = ""
    Err.Clear
    P0201
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array of a function result", r
    Acc = ""
    Err.Clear
    P0202
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array Join and For Each", r
    Acc = ""
    Err.Clear
    P0203
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array StrConv and text", r
    Acc = ""
    Err.Clear
    P0204
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array Erase", r
    Acc = ""
    Err.Clear
    P0205
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array files", r
    Acc = ""
    Err.Clear
    P0206
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array never filled", r
    Acc = ""
    Err.Clear
    P0207
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array like plain arrays of a class", r
    Acc = ""
    Err.Clear
    P0208
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array like plain arrays of fixed strings", r
    Acc = ""
    Err.Clear
    P0209
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array passed on and copied meanwhile", r
    Acc = ""
    Err.Clear
    P0210
    r = Acc
    If Err.Number <> 0 Then
        r = Acc & "|propagated" & Err.Number & ":" & _
            Err.Description
    End If
    Rec "record array the same array twice", r
End Sub
