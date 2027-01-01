VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Paint"
   ClientHeight    =   3000
   ClientWidth     =   4500
   KeyPreview      =   -1  'True
   Begin VB.PictureBox Picture1
      Height          =   600
      Left            =   120
      TabIndex        =   1
      Top             =   120
      Width           =   600
   End
   Begin VB.TextBox Text1
      Height          =   300
      Left            =   1200
      TabIndex        =   0
      Top             =   120
      Width           =   1500
   End
   Begin VB.Shape Shape1
      BackColor       =   &H000000FF&
      BackStyle       =   1  'Opaque
      Height          =   600
      Left            =   1200
      Top             =   1200
      Width           =   600
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' The Paint event and a KeyAscii changed in KeyPress (REQ-0290, REQ-0289).
Private Sub Form_Load()
    Print "load"
    Line (3000, 2000)-(3300, 2300), vbGreen, BF
End Sub
Private Sub Form_Activate()
    Print "activate"
    DoEvents
    ' What Load drew is gone; the shape is over what Paint drew.
    Print Hex$(Point(3100, 2100)); " "; Hex$(Point(1000, 1300)); " "; Hex$(Point(1500, 1500))
    Print "refresh"
    Refresh
    Print "refreshed"
    Picture1.Refresh
    Print "no paint"
    Cls
    BackColor = vbWhite
    DoEvents
    Print "moved"
    Shape1.Left = 1800
    Print "color"
    Shape1.BackColor = vbBlue
    Print "later"
    DoEvents
    Print "AutoRedraw"
    AutoRedraw = True
    Refresh
    DoEvents
    AutoRedraw = False
End Sub
Private Sub Form_Paint()
    Print "paint"
    Line (900, 1100)-(2500, 1900), vbYellow, BF
End Sub
Private Sub Picture1_Paint()
    Print "picture paint"
End Sub
Private Sub Form_KeyPress(KeyAscii As Integer)
    If KeyAscii = 113 Then KeyAscii = 97
End Sub
Private Sub Text1_KeyPress(KeyAscii As Integer)
    Print "key"; KeyAscii
    If KeyAscii = 97 Then KeyAscii = 65
    If KeyAscii = 120 Then KeyAscii = 0
End Sub
Private Sub Text1_Change()
    Print "text "; Text1.Text
End Sub
