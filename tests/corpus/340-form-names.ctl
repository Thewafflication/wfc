VERSION 5.00
Begin VB.UserControl Named
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   900
   ScaleHeight     =   600
   ScaleWidth      =   900
   Begin VB.TextBox Box
      Height          =   300
      Left            =   0
      TabIndex        =   0
      Text            =   "inner"
      Top             =   0
      Width           =   600
   End
End
Attribute VB_Name = "Named"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

' Left, Move, Hide, Caption and Icon are not members of a UserControl: its
' extender has them, and the names of the module are the ones meant here.
Public Sub Names()
    Tag = "uctag"
    Say Tag & " " & FormNamesOther.Tag
    Left = 7
    Say Left & " " & Extender.Left
    Move 8
    Hide
    Say Caption & " " & Icon
    Cls
    Refresh
    Say Height & " " & BorderStyle & " " & MinButton
    Say Box & " " & Extender.Name
End Sub
