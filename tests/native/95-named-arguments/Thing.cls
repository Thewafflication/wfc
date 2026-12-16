VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Thing"
Option Explicit
Implements IFace
Private mText As String
Public Function Add(ByVal Name As String, Optional ByVal Price As Double = 1.5, Optional Qty As Variant) As String
    Add = Name & "/" & Price & "/" & IsMissing(Qty)
    If Not IsMissing(Qty) Then Add = Add & "/" & Qty
End Function
Public Sub Bump(N As Long, V As Variant)
    N = N + 1: V = V & "?"
End Sub
Public Property Get Cell(ByVal Row As Long, ByVal Col As Long) As String
    Cell = Row & ":" & Col & ":" & mText
End Property
Public Property Let Cell(ByVal Row As Long, ByVal Col As Long, ByVal Text As String)
    mText = Row & "," & Col & "=" & Text
End Property
Private Function IFace_Mix(ByVal A As Long, Optional ByVal B As Long = 7) As String
    IFace_Mix = A & "-" & B
End Function
Private Property Get IFace_Spot(ByVal P As Long, ByVal Q As Long) As String
    IFace_Spot = P & "." & Q & mText
End Property
Private Property Let IFace_Spot(ByVal P As Long, ByVal Q As Long, ByVal R As String)
    mText = P & ";" & Q & "=" & R
End Property
