VERSION 5.00
Begin VB.MDIForm Parent
   Caption         =   "mdicap"
   ClientHeight    =   1800
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Parent"
End
Attribute VB_Name = "Parent"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' An MDIForm has no Cls, Font, Point, BorderStyle or MinButton.
Public Sub Names()
    Say Caption
    Tag = "mditag"
    Say Tag & Me.Tag
    Say BorderStyle & " " & MinButton & " " & Point(1, 2)
    Cls
    Arrange 0
    Say TypeName(Font)
End Sub
