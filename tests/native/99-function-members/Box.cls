VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Box"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Prop As Variant
Public Obj As Object
Public Index As Integer
Private mChild As Box

Public Property Get Child() As Box
    If mChild Is Nothing Then Set mChild = New Box
    Set Child = mChild
End Property

Public Sub Run(ByVal v As Variant)
    Prop = v
    Say "run " & v
End Sub

Public Sub Twice(ByVal a As Variant, ByVal b As Variant)
    Say "twice " & a & b
End Sub

Public Function Mine() As Box
    Set Mine = Child
End Function

Public Function MineN(ByVal i As Integer) As Box
    Set MineN = Child
    MineN.Index = i
End Function

Public Function Own() As Box
    Set Own = New Box
    Own.Prop = 40
    Own.Run 41
End Function

Public Function Again() As Collection
    Index = Index + 1
    Set Again = New Collection
    Again.Add Index
    If Index < 7 Then Again().Add 100
End Function

Public Sub Test()
    Mine.Prop = 21
    Say Child.Prop
    Mine.Run 22
    Mine().Run 23
    Set Mine.Obj = New Collection
    Mine.Obj.Add 1
    MineN(5).Prop = 24
    Say Child.Prop & " " & Child.Index & " " & Child.Obj.Count
    Child.Run 25
    Mine.Child.Run 26
    Say Own.Prop
End Sub
