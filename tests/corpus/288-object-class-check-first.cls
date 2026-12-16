VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "First"
Option Explicit
Implements Face
Public Tag As Long
Public Kept As First
Public Event Rang(ByVal N As Long)
Private Function Face_Area() As Long
    Face_Area = Tag * 10
End Function
Public Function Name() As String
    Name = "First" & Tag
End Function
Public Sub Ring(ByVal N As Long)
    RaiseEvent Rang(N)
End Sub
