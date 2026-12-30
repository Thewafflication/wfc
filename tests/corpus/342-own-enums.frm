VERSION 5.00
Begin VB.Form EForm
   Caption         =   "cap"
   ClientHeight    =   1800
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "EForm"
   ScaleHeight     =   1800
   ScaleWidth      =   3000
End
Attribute VB_Name = "EForm"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Enum Own
    Two = 9
    Three = 8
    Hid = 30
    Six = 31
End Enum
Private Const Kc As Long = 71
Private Const Twice As Long = Two * 2
Private Const Tw3 As Long = Own.Two * 3
Private Const Mx As Long = Mm.Two + Ee.Two
Private b(Own.Two) As Long
Private e As Own
Private a(Two) As Long
Public Sub Go()
    Dim n As Ee
    n = Mm.Two
    e = Own.Two
    Say "form " & Two & " " & Mm.Two & " " & Ee.Two & " " & Mm.Ee.Two & " " & Own.Two & " " & Three & " " & Mm.Three
    Say "form2 " & n & " " & e & " " & Twice & " " & UBound(a) & " " & Four & " " & Ee.Four & " " & Hid & " " & Own.Hid & " " & Kc & " " & Mm.Kc
    Args Two, Mm.Two, Ee.Two
    Say "form3 " & Tw3 & " " & Mx & " " & UBound(b) & " " & Eo.Six & " " & Seven & " " & Six
    Args2
    Select Case 6
        Case Two: Say "wrong"
        Case Ee.Two: Say "right"
    End Select
    Loc
End Sub
Private Sub Args(ByVal a1 As Long, ByVal b1 As Long, Optional ByVal c1 As Long = Two)
    Say "args " & a1 & " " & b1 & " " & c1
End Sub
Private Sub Args2(Optional ByVal a1 As Long = Own.Two, Optional ByVal b1 As Long = Ee.Two)
    Say "args2 " & a1 & " " & b1
End Sub
Private Sub Loc()
    Dim Two As Long
    Const Three As Long = 33
    Two = 22
    Args Two, Mm.Two
    Say "loc " & Two & " " & Mm.Two & " " & Ee.Two & " " & Own.Two & " " & Three & " " & Mm.Three & " " & Own.Three
End Sub
