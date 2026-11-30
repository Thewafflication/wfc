Attribute VB_Name = "Shapes"
Option Explicit

Type Point
    X As Long
    Y As Long
End Type

Dim Origin As Point
Dim Names(1 To 3) As String

Sub Main()
    Dim p As Point
    Dim v As Variant
    Dim s As String * 4
    Dim total As Double
    Names(1) = "one": Names(2) = "two"
    p.X = 3
    p.Y = 4
    v = 7
    s = "ab"
    total = Scale(p, 2)
    v = "done"
    Print total; v
End Sub

Function Scale(pt As Point, ByVal factor As Integer) As Double
    Dim k As Long
    For k = 1 To factor
        pt.X = pt.X + 1
    Next k
    Scale = pt.X * pt.Y
End Function
