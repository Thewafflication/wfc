VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "C"
Attribute VB_Exposed = False
Option Explicit
Public Fld As Long
Public Obj As Object
Private mP As Variant
Private mC As Variant
Public Function Add(ByVal Name As String, Optional ByVal Price As Double = 1.5, Optional Qty As Variant) As String
    Add = Name & "/" & Price & "/" & IsMissing(Qty)
    If Not IsMissing(Qty) Then Add = Add & "/" & Qty
End Function
Public Sub Bump(N As Long, V As Variant)
    N = N + 1: V = V & "?"
End Sub
Public Property Get P() As Variant
    P = mP
End Property
Public Property Let P(ByVal x As Variant)
    mP = "let " & x
End Property
Public Property Set P(ByVal x As Variant)
    mP = "set " & TypeName(x)
End Property
Public Property Get Cell(ByVal Row As Long, ByVal Col As Long) As String
    Cell = Row & ":" & Col & ":" & mC
End Property
Public Property Let Cell(ByVal Row As Long, ByVal Col As Long, ByVal x As String)
    mC = Row & "," & Col & "=" & x
End Property
Public Property Get RO() As Long
    RO = 7
End Property
Public Sub Fail()
    If Fld = 0 Then Err.Raise 1000, "Src", "Txt" Else Err.Raise Fld, "Src", "Txt"
End Sub
