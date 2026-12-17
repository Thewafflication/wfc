VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "D"
Attribute VB_Exposed = False
Option Explicit
Private mVal As Variant
Public Property Get Val() As Variant
Attribute Val.VB_UserMemId = 0
    Val = mVal
End Property
Public Property Let Val(ByVal x As Variant)
    mVal = x
End Property
