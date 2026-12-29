Attribute VB_Name = "ByteFns"
Option Explicit

Public Type ArrayRecord
    Bytes() As Byte
    Count As Long
End Type

Public Function BfText(ByVal s As String) As Byte()
    BfText = StrConv(s, vbFromUnicode)
End Function

Public Function BfWide(ByVal s As String) As Byte()
    BfWide = s
End Function

Public Function BfCopy(ByVal s As String) As Byte()
    Dim b() As Byte
    b = StrConv(s, vbFromUnicode)
    BfCopy = b
End Function

Public Function BfVar(ByVal v As Variant) As Byte()
    BfVar = v
End Function

Public Function BfLongs(ByVal v As Variant) As Long()
    BfLongs = v
End Function

Public Function BfNone() As Byte()
End Function

Public Function BfTwice() As Byte()
    BfTwice = StrConv("first", vbFromUnicode)
    BfTwice = "ab"
End Function

Public Function BfTake(ByVal v As Variant) As String
    BfTake = TypeName(v) & "," & VarType(v) & "," & IsArray(v)
End Function

Public Function BfRef(ByRef b() As Byte) As String
    BfRef = LBound(b) & ".." & UBound(b) & "=" & b(UBound(b))
End Function

Public Function BfChangeVal(ByVal v As Variant) As String
    v(0) = 200
    BfChangeVal = CStr(v(0))
End Function

Public Function BfChangeRef(ByRef v As Variant) As String
    v(0) = 201
    BfChangeRef = CStr(v(0))
End Function

Public Function BfBounds(ByRef v As Variant) As String
    BfBounds = LBound(v) & ".." & UBound(v)
End Function

Public Function BfLen(ByVal s As String) As Long
    BfLen = LenB(s)
End Function

Public Function BfNoLongs() As Long()
End Function

Public Function BfNoStrings() As String()
End Function

Public Function BfNoVariants() As Variant()
End Function

Public Function BfNoDoubles() As Double()
End Function

Public Function BfDates() As Date()
    Dim a(1) As Date
    BfDates = a
End Function
