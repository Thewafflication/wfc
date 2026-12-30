VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "PvCls"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private f(5) As Long
Private own As Object
Public Function Arr() As Variant
    Arr = Array(7, 8, 9)
End Function
Public Property Get Coll() As Collection
    Set Coll = New Collection
    Coll.Add "c1"
    Coll.Add "c2", "k"
End Property
Public Function Words() As String()
    Words = Split("p q r")
End Function
Public Property Get Cell(Optional ByVal i As Long = 2) As Long
    Cell = f(i)
End Property
Public Property Let Cell(Optional ByVal i As Long = 2, ByVal n As Long)
    Say "class cell " & i & " " & n
    f(i) = n
End Property
Public Property Set Tie(Optional ByVal a As Long = 7, ByVal o As Collection)
    Say "class tie " & a & " " & o.Count
End Property
Public Property Get Both() As String
    Both = Words()(1) & Arr(2)
End Property
Public Sub Go()
    Dim c As New Collection
    c.Add 1
    Set Box = c
    Say "q " & Box.Count
    Set Slot(4) = c
    Mix = "cls"
    Set Mix = c
    Say "r " & Mix.Count
    Set PvMain.Box = Nothing
    Say "s " & Arr(1) & " " & Coll(1) & " " & Coll("k") & " " & Words()(2) & " " & Longs()(3) & " " & PColl("k")
    Cell = 21
    Cell(1) = 22
    Say "t " & Cell & " " & Cell(1)
    Me.Cell = 23
    Set Tie = c
    Set Tie(3) = c
    Opt(1, , "q") = "cls"
End Sub
