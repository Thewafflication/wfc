VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "PCls"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private Const Cn As Long = 7
Private Const Cn2 As Long = 8
Private Const Fk As Long = 9
Private f As Long
Private fs As PItem
Private Property Get Held() As Long
    Held = 4
End Property
Private Property Let Held(ByVal n As Long)
    Say "let held " & n
End Property
Private Property Get Arr(ByVal i As Long) As Long
    Arr = i * 10
End Property
Private Property Let Arr(ByVal i As Long, ByVal n As Long)
    Say "let arr " & i & " " & n
End Property
Private Function Obj() As PItem
    Set Obj = New PItem
    Obj.V = 5
End Function
Private Function Fo() As PItem
    Set Fo = New PItem
    Fo.V = 6
End Function
Private Property Get ObjS() As PItem
    Set ObjS = fs
End Property
Private Property Set ObjS(ByVal o As PItem)
    Say "set objs " & o.V
    Set fs = o
End Property
Private Function R() As Rec
    R.A = 8: R.B = "class"
End Function
Private Property Get Texts() As String
    Texts = "ctext"
End Property
Private Property Let Texts(ByVal s As String)
    Say "let texts " & s
End Property
Private Function Var() As Variant
    Var = Array(7, 8, 9)
End Function
Private Property Get Kon() As Long
    Kon = 11
End Property
Private Property Let Kon(ByVal n As Long)
    Say "let kon " & n
End Property
Private Property Get Both() As Long
    Both = 12
End Property
Private Property Let Both(ByVal n As Long)
    Say "class both " & n
End Property
Private Sub Lone()
    Say "sub lone"
End Sub
Public Sub Modul()
    MP = 5
    MP = MP + 1
    MI2(2) = 20
    MI2(3) = MI2(2) + MP
    Say "n " & MP & " " & MI2(2) & " " & MI2(3)
    Bump MP
    Say "o " & MP
    POther.MP = POther.MP + 1
    Say "p " & MP
    With Me
        MP = 9
    End With
End Sub
Public Sub Qualified()
    Say "q " & PMain.Held & " " & PMain.Arr(1) & " " & PMain.Texts & " " & POther.Both & " " & PMain.Cn & " " & PMain.Kon & " " & PMain.Fk
    PMain.Held = 1
    PMain.Arr(1) = 2
    PMain.Texts = "q"
    PMain.Cn = 3
    POther.Both = 4
    Bump PMain.Held
    Say "r " & PMain.Held & " " & PMain.Obj.V & " " & PMain.R.B & " " & PMain.Fo.V
End Sub
