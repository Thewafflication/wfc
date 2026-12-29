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
Public Sub Go()
    Dim o As PItem, x As Variant, n As Long
    Say "a " & Held & " " & Held + 1 & " " & Arr(3) & " " & Obj.V & " " & Obj().Twice(1) & " " & R.A & R.B & " " & Fo.V & " " & Texts
    Held = Held + 1
    Arr(2) = Arr(2) + 1
    Texts = Texts & "x"
    Bump Held
    Bump Arr(1)
    BumpS Texts
    Set o = New PItem: o.V = 55
    Set ObjS = o
    Say "b " & ObjS.V & " " & ObjS.Twice(2) & " " & TypeName(Obj) & " " & TypeName(Var)
    With Obj
        Say "c " & .V
    End With
    With R
        Say "d " & .A & .B
    End With
    For Each x In Var
        Say "e " & x
    Next
    For n = Held To Held + 1
        Say "f " & n
    Next
    Select Case Held
    Case 4: Say "g ok"
    Case Else: Say "g bad"
    End Select
    Lone
    Call Lone
    Say "h " & Len(Texts) & " " & Var()(1) & " " & Var()(2)
    ObjS.V = 56
    Say "i " & o.V & " " & (Obj Is ObjS) & " " & (o Is ObjS)
    Say "j " & Kon & " " & Kon2 & " " & Both
    Kon = 1
    Both = Both + 1
    Shadow 3
End Sub
Private Sub Shadow(ByVal Held As Long)
    Dim Texts As String
    Texts = "local"
    Held = Held + 1
    Say "k " & Held & " " & Texts
End Sub
Public Sub Constants()
    Const Lone As Long = 21
    Dim a(Cn) As Long
    Say "l " & Cn & " " & Cn2 & " " & Fk & " " & Lone & " " & UBound(a)
    Select Case 7
    Case Cn: Say "m ok"
    End Select
End Sub
Public Sub Modul()
    MP = 5
    MP = MP + 1
    Say "n " & MP
    Bump MP
    Say "o " & MP
    With Me
        MP = 9
    End With
End Sub
