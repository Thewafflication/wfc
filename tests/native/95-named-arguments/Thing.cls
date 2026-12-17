VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Thing"
Option Explicit
Implements IFace
Public Other As Object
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
Public Property Get Text() As String
    Text = mText
End Property
Public Property Let Text(ByVal T As String)
    mText = T
End Property
Public Property Get Level() As Long
    Level = 7
End Property
Public Function Made() As Object
End Function
Public Function Count(ParamArray All() As Variant) As Long
    Count = UBound(All) + 1
End Function
Public Sub Store(V As Variant, ByVal X As Variant)
    If IsObject(X) Then Set V = X Else V = X
End Sub
Public Sub Fail(ByVal Number As Long)
    Err.Raise Number, "Thing", "own text"
End Sub
Private Sub Hidden()
End Sub
Friend Sub Inside()
End Sub
