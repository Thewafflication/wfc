Attribute VB_Name = "PMain"
Option Explicit
Public Type Rec
    A As Long
    B As String
End Type
Public Held As Long
Public Arr(5) As Long
Public Obj As PItem
Public R As Rec
Public Texts As String
Public Var As Variant
Public Cn As Long
Public Cn2(3) As Long
Public Lone As Long
Public ObjS As PItem
Public Const Kon As Long = 500
Public Const Kon2 As Long = 600
Public Function Fk() As Long
    Fk = 900
End Function
Public Function Fo() As PItem
    Set Fo = New PItem
    Fo.V = 901
End Function
Sub Main()
    Dim c As PCls
    Held = 100
    Arr(1) = 101
    Set Obj = New PItem
    Obj.V = 102
    Set ObjS = New PItem
    ObjS.V = 103
    R.A = 104: R.B = "module"
    Texts = "mtext"
    Var = Array(1, 2, 3)
    Cn = 105
    Cn2(1) = 106
    Lone = 107
    Set c = New PCls
    c.Go
    Say "globals " & Held & " " & Arr(1) & " " & Obj.V & " " & R.A & R.B & " " & Texts & " " & Cn & " " & Cn2(1) & " " & ObjS.V & " " & Lone
    c.Constants
    c.Modul
    Say "end " & Held & " " & Arr(1) & " " & Cn & " " & MP & " " & Texts
End Sub
