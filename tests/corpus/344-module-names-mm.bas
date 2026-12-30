Attribute VB_Name = "Mm"
Option Explicit
Public Enum Ee
    One = 5
    Two = 6
End Enum
Public Type Rec
    A As Long
    B As String
End Type
Public Const Kon As Long = 500
Public Zed As String
Public Arr(5) As Long
Public Vv As Variant
Public Cnt As Long
Public Tx As String
Public Rc As Rec
Public Dyn() As Long
Public Ob As QItem
Public i As Long
Public Other As Long
Private pv As Long
Private mi(9) As Long

Public Property Get Pp() As Long
    Pp = pv
End Property
Public Property Let Pp(ByVal n As Long)
    pv = n
End Property
Public Property Get MI2(ByVal i As Long) As Long
    MI2 = mi(i)
End Property
Public Property Let MI2(ByVal i As Long, ByVal n As Long)
    mi(i) = n
End Property
Public Property Get Tw(ByVal a As Long, ByVal b As Long) As String
    Tw = Mm.Other & ":" & a & ":" & b
End Property
Public Property Let Tw(ByVal a As Long, ByVal b As Long, ByVal s As String)
    Other = a * 10 + b
    Say "tw " & a & " " & b & " " & s
End Property
Public Property Set Os(ByVal i As Long, ByVal o As QItem)
    Say "os " & i & " " & o.V
End Property
Public Property Get Os(ByVal i As Long) As QItem
    Set Os = New QItem
    Os.V = i
End Property
Public Function Fn(ByVal n As Long) As Long
    Fn = n + 1
End Function
Public Function Fo() As QItem
    Set Fo = New QItem
    Fo.V = 77
End Function
Public Function Rg() As Long
    Rg = 44
End Function
Public Sub Doit(ByVal n As Long)
    Say "doit " & n
End Sub
Public Sub Bare()
    Say "bare"
End Sub
Public Sub Bump(n As Long)
    n = n + 1
End Sub
Public Sub BumpS(s As String)
    s = s & "!"
End Sub
Public Sub Same()
    Dim Zed As Long, Doit As Long
    Zed = 1
    Mm.Zed = "in Mm"
    Say "same " & Zed & " " & Mm.Zed
    Mm.Doit 5
End Sub
