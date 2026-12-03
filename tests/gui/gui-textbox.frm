VERSION 5.00
Begin VB.Form Form1
   Caption         =   "TextBox options"
   ClientHeight    =   2000
   ClientWidth     =   3000
   Begin VB.TextBox Text1
      Height          =   300
      Left            =   120
      Top             =   120
      Width           =   2000
      HideSelection   =   0   'False
   End
   Begin VB.TextBox Text2
      Height          =   300
      Left            =   120
      Top             =   600
      Width           =   2000
      PasswordChar    =   "*"
      MaxLength       =   4
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' The Win32 host applies a TextBox's options and selection (REQ-0118):
' SelText replaces the selection in the window, with a Change event, and
' the options reach a live window (TC-MP0004-win32-host checks the edit).
Private Sub Form_Load()
    Show
    Text1.Text = "hello world"
    Text1.SelStart = 6
    Text1.SelLength = 5
    Debug.Print "seltext "; Text1.SelText
    Text1.SelText = "there"
    Debug.Print "text "; Text1.Text; " selstart"; Text1.SelStart; _
        " sellength"; Text1.SelLength
    Text1.SelStart = 0
    Text1.SelLength = 100
    Debug.Print "all "; Text1.SelLength; " "; Text1.SelText
    Text2.PasswordChar = ""
    Text2.MaxLength = 0
    Text2.Locked = True
    Debug.Print "options "; Text2.MaxLength; Text2.Locked
    Unload Me
End Sub
Private Sub Text1_Change()
    Debug.Print "change "; Text1.Text
End Sub
