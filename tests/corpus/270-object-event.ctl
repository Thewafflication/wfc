VERSION 5.00
Begin VB.UserControl Meter
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   900
   ScaleWidth      =   1800
End
Attribute VB_Name = "Meter"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Event Changed(ByVal NewValue As String, Cancel As Boolean, _
    Count As Long)
Public Event Bare()
Event Mixed(Any1 As Variant, ByVal Half As Integer, Amount As Double, _
    Item As Object)
Public Sub Fire()
    Dim c As Boolean, n As Long
    n = 5
    RaiseEvent Changed("text", c, n)
    Ev "after Changed " & c & " " & n
    RaiseEvent Bare
End Sub
Public Sub FireMixed()
    Dim v As Variant, d As Double
    v = "v": d = 1.5
    RaiseEvent Mixed(v, 7, d, Nothing)
    Ev "after Mixed " & v & " " & d
End Sub
