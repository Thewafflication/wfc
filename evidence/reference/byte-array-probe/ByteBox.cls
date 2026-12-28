VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ByteBox"
Option Explicit

Private mText As String
Public Held As Variant

Public Property Get Data() As Byte()
    Data = StrConv(mText, vbFromUnicode)
End Property

Public Property Get Text() As String
    Text = mText
End Property

Public Property Let Text(ByVal s As String)
    mText = s
End Property

Public Function Take(ByVal v As Variant) As String
    Take = TypeName(v) & "," & LBound(v) & ".." & UBound(v)
End Function

Public Sub Change(ByRef v As Variant)
    v(0) = 77
End Sub

Public Function Replace(ByRef v As Variant) As String
    v = "new"
    Replace = v
End Function

Public Function ChangeVal(ByVal v As Variant) As String
    v(0) = 78
    ChangeVal = CStr(v(0))
End Function
