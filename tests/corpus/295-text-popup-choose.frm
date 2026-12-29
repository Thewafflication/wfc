VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Popup"
   ClientHeight    =   2880
   ClientWidth     =   5760
   Begin VB.CommandButton Command1
      Caption         =   "None"
      Height          =   480
      Left            =   240
      TabIndex        =   0
      Top             =   240
      Width           =   1800
   End
   Begin VB.Menu mnuPop
      Caption         =   "Pop"
      Visible         =   0   'False
      Begin VB.Menu mnuCopy
         Caption         =   "&Copy"
         Shortcut        =   ^C
      End
      Begin VB.Menu mnuLine
         Caption         =   "-"
      End
      Begin VB.Menu mnuMore
         Caption         =   "&More"
         Begin VB.Menu mnuInner
            Caption         =   "&Inner"
         End
      End
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' The text-mode host opens PopupMenu's menu at its place: Enter on the button
' opens it, C chooses its first item, whose Click runs before the
' method returns.
Private Sub Command1_Click()
    PopupMenu mnuPop, 0, 2400, 480, mnuCopy
    Command1.Caption = Command1.Caption & "."
End Sub
Private Sub mnuPop_Click()
    mnuCopy.Caption = "&Copy it"
End Sub
Private Sub mnuCopy_Click()
    Command1.Caption = "Copied"
End Sub
