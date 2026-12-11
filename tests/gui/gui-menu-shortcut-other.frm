VERSION 5.00
Begin VB.Form frmShortcutOther
   Caption         =   "Other"
   ClientHeight    =   1200
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "frmShortcutOther"
   ScaleHeight     =   1200
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.TextBox Text1
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   4000
   End
   Begin VB.Menu mnuEdit
      Caption         =   "&Edit"
      Begin VB.Menu mnuBold
         Caption         =   "&Bold"
         Shortcut        =   ^B
      End
   End
End
Attribute VB_Name = "frmShortcutOther"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Its menu has a shortcut, but not Ctrl+V: the text box pastes by itself.
Public clicks As Long

Private Sub mnuBold_Click()
    clicks = clicks + 1
End Sub
