VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Counter"
Option Explicit

Private mTotal As Long

Public Sub Bump(ByVal amount As Long)
    mTotal = mTotal + amount
End Sub

Public Property Get Total() As Long
    Total = mTotal
End Property
