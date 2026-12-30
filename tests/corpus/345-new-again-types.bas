Attribute VB_Name = "NTypes"
Option Explicit
Private Type T
    N As Long
    A As New StdFont
    C As New XItem
    R(2) As New XItem
    D() As New XItem
    L As New XItem
End Type
Private Type Outer
    I As T
    L(1) As T
End Type
Private x As T
Private q(2) As T
Private Sub Bump(c As XItem)
    c.V = c.V + 1
End Sub
Private Sub Rec(t As T)
    t.C.V = t.C.V + 1
    Say "rec " & t.C.V
End Sub
Public Sub TestTypes()
    Dim y As T, z As Outer
    x.A.Bold = True
    Say "a " & x.A.Bold
    Set x.A = Nothing
    Say "a2 " & x.A.Bold & " " & (x.A Is Nothing)
    x.C.V = 4
    Say "c " & x.C.V
    y = x
    Say "copy " & y.C.V & " " & (y.C Is x.C)
    Set x.C = Nothing
    Say "c2 " & x.C.V & " " & y.C.V
    Set x.C = Nothing
    Bump x.C
    Say "c3 " & x.C.V
    Set x.C = Nothing
    y = x
    Say "c4 " & (y.C Is Nothing)
    Rec x
    x.R(1).V = 3
    Say "r " & x.R(1).V & " " & x.R(2).V
    Set x.R(1) = Nothing
    Say "r2 " & x.R(1).V
    Set x.R(1) = Nothing
    Bump x.R(1)
    Say "r3 " & x.R(1).V
    ReDim x.D(2)
    x.D(2).V = 6
    Say "d " & x.D(2).V & " " & x.D(1).V
    q(1).C.V = 2
    Say "q " & q(1).C.V & " " & q(2).C.V
    With q(0)
        .C.V = 8
        .A.Italic = True
        .R(0).V = 9
        Say "with " & .C.V & " " & .A.Italic & " " & .R(0).V
    End With
    z.I.C.V = 1
    z.L(1).C.V = 2
    Say "z " & z.I.C.V & z.L(1).C.V & z.L(0).C.V
    x.R(2) = 21
    x.D(0) = 22
    Set x.C = Nothing
    x.C = 23
    Say "let " & x.R(2).V & " " & x.D(0).V & " " & x.C & " " & (x.R(2) + 1)
    Bump x.D(0)
    x.L = 5
    x.L.V = 6
    Say "let2 " & x.D(0).V & " " & x.L
    With x.C
        .V = 12
    End With
    Say "types end " & x.C.V
End Sub
