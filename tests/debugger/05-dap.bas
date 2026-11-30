Attribute VB_Name = "Dap"
Option Explicit

Type Point
    X As Long
    Y As Long
End Type

Sub Main()
    Dim p As Point, total As Long, k As Integer
    p.X = 2: p.Y = 5
    total = Area(p)
    For k = 1 To 2
        total = total + k
    Next k
    Print "total"; total
    Debug.Print "done"
End Sub

Function Area(pt As Point) As Long
    Area = pt.X * pt.Y
End Function
