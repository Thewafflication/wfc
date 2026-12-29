Attribute VB_Name = "POther"
Option Explicit
Private mp1 As Long
Private mi(5) As Long
Public Sub Say(ByVal s As String)
    Print s
End Sub
Public Property Get MP() As Long
    MP = mp1
End Property
Public Property Let MP(ByVal n As Long)
    mp1 = n
End Property
Public Property Get MI2(ByVal i As Long) As Long
    MI2 = mi(i)
End Property
Public Property Let MI2(ByVal i As Long, ByVal n As Long)
    mi(i) = n
End Property
Public Property Get Both() As Long
    Both = 1000
End Property
Public Property Let Both(ByVal n As Long)
    Say "module both " & n
End Property
Public Sub Bump(n As Long)
    n = n + 1
End Sub
Public Sub BumpS(s As String)
    s = s & "!"
End Sub
