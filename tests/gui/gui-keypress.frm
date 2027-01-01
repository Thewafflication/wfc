VERSION 5.00
Begin VB.Form frmKeys 
   Caption         =   "keys"
   ClientHeight    =   3000
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   4500
   ScaleHeight     =   3000
   ScaleWidth      =   4500
   StartUpPosition =   3  'Windows Default
   Begin VB.TextBox txtOne 
      Height          =   300
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   2000
   End
   Begin VB.TextBox txtMany 
      Height          =   900
      Left            =   120
      MultiLine       =   -1  'True
      TabIndex        =   1
      Top             =   600
      Width           =   2000
   End
   Begin VB.ComboBox cboOne 
      Height          =   315
      Left            =   2400
      TabIndex        =   2
      Top             =   120
      Width           =   1500
   End
   Begin VB.ListBox lstOne 
      Height          =   1035
      Left            =   2400
      TabIndex        =   3
      Top             =   600
      Width           =   1500
   End
End
Attribute VB_Name = "frmKeys"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public NoBack As Boolean

' a and b become A and B, x nothing, q an e with an accent, that one an e.
Private Sub Change(ByVal who As String, KeyAscii As Integer)
    Dim was As Integer
    was = KeyAscii
    Select Case KeyAscii
        Case 97, 98: KeyAscii = KeyAscii - 32
        Case 120: KeyAscii = 0
        Case 113: KeyAscii = 233
        Case 233: KeyAscii = 101
        Case 8: If NoBack Then KeyAscii = 0
    End Select
    Note "  " & who & " KeyPress " & was & " " & KeyAscii
End Sub

Private Sub Form_Load()
    lstOne.AddItem "bear"
    lstOne.AddItem "ant"
    lstOne.AddItem "xerus"
End Sub
Private Sub Form_KeyPress(KeyAscii As Integer)
    If KeyAscii = 112 Then KeyAscii = 0
    If KeyAscii = 110 Then KeyAscii = 98
    Note "  form KeyPress " & KeyAscii
End Sub
Private Sub txtOne_KeyDown(KeyCode As Integer, Shift As Integer)
    Note "  one KeyDown " & KeyCode
End Sub
Private Sub txtOne_KeyUp(KeyCode As Integer, Shift As Integer)
    Note "  one KeyUp " & KeyCode
End Sub
Private Sub txtOne_KeyPress(KeyAscii As Integer)
    If KeyAscii = 116 Then txtOne.Text = "set"
    If KeyAscii = 102 Then txtMany.SetFocus
    If KeyAscii = 100 Then DoEvents
    Change "one", KeyAscii
End Sub
Private Sub txtOne_Change()
    Note "  one Change " & Codes(txtOne.Text)
End Sub
Private Sub txtMany_KeyPress(KeyAscii As Integer)
    Change "many", KeyAscii
End Sub
Private Sub txtMany_Change()
    Note "  many Change " & Codes(txtMany.Text)
End Sub
Private Sub cboOne_KeyPress(KeyAscii As Integer)
    Change "combo", KeyAscii
End Sub
Private Sub cboOne_Change()
    Note "  combo Change " & Codes(cboOne.Text)
End Sub
Private Sub lstOne_KeyPress(KeyAscii As Integer)
    Change "list", KeyAscii
End Sub
Private Sub lstOne_DblClick()
    Note "  list DblClick"
End Sub
Private Sub lstOne_Click()
    Note "  list Click " & lstOne.ListIndex
End Sub
