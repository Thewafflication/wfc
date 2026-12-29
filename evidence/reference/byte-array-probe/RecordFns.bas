Attribute VB_Name = "RecordFns"
Option Explicit

Public Type FixedInner
    N(1) As Integer
    S As String
End Type

Public Type FixedRecord
    Tag As Long
    Bytes(2) As Byte
    Longs(1 To 3) As Long
    Numbers(1) As Integer
    Flags(1) As Boolean
    Singles(1) As Single
    Doubles(1) As Double
    Dates(1) As Date
    Money(1) As Currency
    Names(1) As String
    Codes(1) As String * 3
    Vars(1) As Variant
    Boxes(1) As ByteBox
    Inner(1) As FixedInner
    Last As Long
End Type

Public Shared1 As FixedRecord

Public Sub RfFill(ByRef r As FixedRecord)
    r.Tag = 11
    r.Bytes(0) = 1: r.Bytes(1) = 2: r.Bytes(2) = 250
    r.Longs(1) = 100000: r.Longs(3) = 3
    r.Numbers(1) = 300
    r.Flags(1) = True
    r.Singles(1) = 0.1
    r.Doubles(0) = 0.1
    r.Dates(1) = DateSerial(2001, 2, 3)
    r.Money(0) = 1.25
    r.Names(0) = "ann": r.Names(1) = "bob"
    r.Codes(1) = "xy"
    r.Vars(0) = 5: r.Vars(1) = "v"
    r.Inner(1).N(1) = 9: r.Inner(1).S = "deep"
    r.Last = 99
End Sub

Public Function RfEnds(ByRef r As FixedRecord) As String
    RfEnds = r.Tag & "/" & r.Last
End Function

Public Sub RfBytes(ByRef a() As Byte)
    Say LBound(a) & ".." & UBound(a) & "=" & a(2)
    a(1) = 44
End Sub

Public Sub RfLongs(ByRef a() As Long)
    Say LBound(a) & ".." & UBound(a) & "=" & a(1)
    a(2) = 45
    Shared1.Longs(3) = 46
    Say CStr(a(3))
End Sub

Public Sub RfNames(ByRef a() As String)
    a(0) = a(0) & a(1)
    a(1) = ""
End Sub

Public Sub RfInner(ByRef a() As FixedInner)
    a(0) = a(1)
    a(1).S = "new"
    a(1).N(0) = 7
End Sub

Public Sub RfDates(ByRef a() As Date)
    a(0) = a(1) + 1
End Sub

Public Sub RfVars(ByRef a() As Variant)
    a(0) = a(0) + 1
    a(1) = Empty
End Sub

Public Sub RfGrow(ByRef a() As Byte)
    ReDim a(9)
End Sub

Public Sub RfErase(ByRef a() As Byte)
    Erase a
End Sub

Public Sub RfFail(ByRef a() As Byte)
    a(0) = 71
    Err.Raise 1236, , "failed"
End Sub

Public Function RfJoin(ByRef a() As Byte) As String
    Dim i As Long
    For i = LBound(a) To UBound(a)
        RfJoin = RfJoin & a(i) & ";"
    Next i
End Function

Public Function RfMade() As FixedRecord
    RfFill RfMade
End Function

Public Sub RfOuter(ByRef a() As Byte)
    Dim c As FixedRecord
    a(0) = 21
    RfInside a
    c = Shared1
    Say RfJoin(c.Bytes) & RfJoin(a) & RfEnds(c)
End Sub

Public Sub RfInside(ByRef a() As Byte)
    Dim c As FixedRecord
    a(1) = 22
    Shared1.Bytes(2) = 23
    c = Shared1
    Say RfJoin(c.Bytes) & RfJoin(a)
End Sub

Public Sub RfOuterAny(ByRef v As Variant)
    v(0) = 31
    AfSet v, 1, 32
    Say CStr(v(1))
End Sub

Public Sub RfBoth(ByRef a() As Byte, ByRef b() As Byte)
    a(0) = 61
    b(1) = 62
    Say a(1) & "," & b(0)
End Sub
