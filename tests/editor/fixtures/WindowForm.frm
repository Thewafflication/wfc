VERSION 5.00
Begin VB.Form WindowForm
   BorderStyle     =   2  'Sizable
   Caption         =   "Notes"
   ClientHeight    =   2400
   ClientLeft      =   165
   ClientTop       =   735
   ClientWidth     =   4500
   LinkTopic       =   "WindowForm"
   ScaleHeight     =   2400
   ScaleWidth      =   4500
   Begin VB.CommandButton cmdClose
      Caption         =   "Close"
      Height          =   375
      Left            =   3120
      TabIndex        =   1
      Top             =   1920
      Width           =   1215
   End
   Begin VB.TextBox txtNote
      Height          =   1575
      Left            =   120
      TabIndex        =   0
      Text            =   "A note"
      Top             =   120
      Width           =   4215
   End
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuOpen
         Caption         =   "&Open..."
         Shortcut        =   ^O
      End
      Begin VB.Menu mnuRecent
         Caption         =   "&Recent"
         Begin VB.Menu mnuRecentFile
            Caption         =   "First"
            Index           =   0
         End
         Begin VB.Menu mnuRecentFile
            Caption         =   "Second"
            Index           =   1
         End
      End
      Begin VB.Menu mnuLine
         Caption         =   "-"
      End
      Begin VB.Menu mnuExit
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu mnuView
      Caption         =   "&View"
      Begin VB.Menu mnuGrid
         Caption         =   "&Grid"
         Checked         =   -1  'True
      End
      Begin VB.Menu mnuZoom
         Caption         =   "&Zoom"
         Enabled         =   0   'False
      End
   End
   Begin VB.Menu mnuHelp
      Caption         =   "&Help"
   End
   Begin VB.Menu mnuSecret
      Caption         =   "&Secret"
      Visible         =   0   'False
   End
End
Attribute VB_Name = "WindowForm"
Option Explicit

Private Sub cmdClose_Click()
    Unload Me
End Sub

Private Sub mnuExit_Click()
    Unload Me
End Sub
