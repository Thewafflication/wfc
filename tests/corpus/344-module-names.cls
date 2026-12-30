VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "QCls"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Sub Go(ByVal Zed As Long)
    Dim Doit As Long, Fn As Long, Ob As Long, i As Long, Pp As Long
    Doit = 1: Fn = 2: Ob = 3: Pp = 4
    Mm.Zed = "class"
    Mm.Pp = 30
    Mm.Pp = Mm.Pp + Pp
    Set Mm.Ob = New QItem
    Mm.Ob.V = 31
    Mm.Doit Mm.Fn(Fn)
    Say "go " & Zed & " " & Mm.Zed & " " & Mm.Pp & " " & Ob & " " & Mm.Ob.V
End Sub
Public Sub Prop()
    Dim a(3) As Long, k As Long
    MI2(2) = 20
    MI2(3) = MI2(2) + 6
    k = 2
    MI2(k + 2) = MI2(k) * 2
    Mm.MI2(5) = 55
    Say "mi " & MI2(2) & " " & MI2(3) & " " & MI2(4) & " " & Mm.MI2(5)
    Tw(1, 2) = "t"
    Tw(MI2(2), k) = "u" & k
    Say Tw(3, 4)
End Sub
