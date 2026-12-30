Attribute VB_Name = "QMain"
Option Explicit

Private Sub Own(ByVal Rc As Long, Tx As String)
    Dim Zed As String, Arr(3) As Long, Fn As Long, Doit As Long
    Dim Ob As QItem, Vv As Variant, Dyn() As Long, Pp As Long
    Static Cnt As Long
    Const Kon As Long = 5
    Dim i As Long, Two As Long, Fo As Long
    Zed = "local": Arr(1) = 1: Fn = 2: Doit = 3: Vv = "lv": Pp = 4: Two = 5
    Cnt = Cnt + 1
    ReDim Dyn(1)
    Set Ob = New QItem
    Ob.V = 9
    Mm.Zed = "x"
    Mm.Zed = Mm.Zed & "y"
    Mm.Arr(1) = 11
    Mm.Arr(2) = Mm.Arr(1) + Arr(1)
    Mm.Vv = 12.5
    Mm.Pp = 13
    Mm.Pp = Mm.Pp + Pp
    Mm.Cnt = 70
    Mm.Tx = "mtx"
    Mm.Rc.A = 15
    Mm.Rc.B = "rec"
    ReDim Mm.Dyn(4)
    Mm.Dyn(4) = 16
    Set Mm.Ob = New QItem
    Mm.Ob.V = 17
    Say "a " & Zed & " " & Mm.Zed & " " & Arr(1) & " " & Mm.Arr(1) & " " & Mm.Arr(2)
    Say "b " & Fn & " " & Mm.Fn(20) & " " & Vv & " " & Mm.Vv & " " & Pp & " " & Mm.Pp
    Say "c " & Cnt & " " & Mm.Cnt & " " & Tx & " " & Mm.Tx & " " & Rc & " " & Mm.Rc.A & Mm.Rc.B
    Say "d " & UBound(Dyn) & " " & UBound(Mm.Dyn) & " " & Mm.Dyn(4) & " " & Ob.V & " " & Mm.Ob.V
    Say "e " & Kon & " " & Mm.Kon & " " & Two & " " & Mm.Two & " " & Mm.Ee.Two & " " & Ee.Two
    Mm.Doit 21
    Call Mm.Doit(22)
    Mm.Doit (23)
    Mm.Bare
    Bump Mm.Pp
    Bump Mm.Arr(1)
    BumpS Mm.Tx
    Say "f " & Mm.Pp & " " & Mm.Arr(1) & " " & Mm.Tx & " " & Fo & " " & Mm.Fo.V & " " & Mm.Fo().V
    With Mm.Rc
        .A = .A + 1
    End With
    With Mm.Ob
        .V = .V + 1
        Say "g " & Mm.Rc.A & " " & .V & " " & .Twice(3) & " " & Mm.Ob.Twice(4)
    End With
    For Mm.i = 1 To 3
    Next
    For i = 1 To 2
        Mm.i = Mm.i + i
    Next i
    Say "h " & i & " " & Mm.i
    For Each Mm.Vv In Mm.Dyn
    Next
    Say "i [" & Mm.Vv & "]"
    Mid(Mm.Zed, 1, 1) = "Q"
    Mm.Zed = Mm.Zed & Mm.Zed$
    LSet Mm.Tx = "l"
    Say "j " & Mm.Zed & " " & Len(Mm.Tx) & " " & Len(Mm.Zed)
    Erase Mm.Arr
    Say "k " & Arr(1) & " " & Mm.Arr(1)
    Set Mm.Ob = Nothing
    Say "l " & (Mm.Ob Is Nothing) & " " & (Ob Is Nothing) & " " & TypeName(Mm.Vv) & " " & IIf(Mm.Pp > 0, Mm.Zed, Zed)
    Select Case Mm.Pp
        Case Pp: Say "wrong"
        Case Mm.Pp: Say "right"
    End Select
End Sub

Private Function Rf() As Long
    Rf = 3
    Say "rf " & Rf & " " & Mm.Rg
End Function

Private Sub Indexed()
    Dim MI2 As Long, k As Long
    MI2 = 3
    k = 6
    Mm.MI2(6) = 66
    Mm.MI2(k + 1) = Mm.MI2(k) + MI2
    Tw(1, k) = "m"
    Mm.Tw(2, 3) = "n"
    Say "indexed " & MI2 & " " & Mm.MI2(6) & " " & Mm.MI2(7) & " " & Tw(8, 9)
    Plain
End Sub
Private Sub Plain()
    MI2(8) = 88
    MI2(9) = MI2(8) + 1
    Say "plain " & MI2(8) & " " & MI2(9)
End Sub
Sub Main()
    Dim c As QCls, s As String
    s = "tx"
    Own 2, s
    Own 2, s
    Say "s " & s & " " & Rf()
    Same
    Set c = New QCls
    c.Go 7
    c.Prop
    Say "end " & Mm.Zed & " " & Mm.Pp
    Indexed
    Again
    TestNew
    TestWords
End Sub
