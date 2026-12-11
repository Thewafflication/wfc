VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Options"
   ClientHeight    =   3000
   ClientWidth     =   5000
   Begin VB.OptionButton Outside
      Caption         =   "Outside"
      Left            =   120
      Top             =   2400
      Value           =   -1  'True
   End
   Begin VB.CommandButton cmdQuit
      Caption         =   "Quit"
      Left            =   2500
      Top             =   2400
   End
   Begin VB.Frame Frame1
      Height          =   1500
      Left            =   120
      Top             =   120
      Width           =   2200
      Begin VB.OptionButton Option1
         Caption         =   "A"
         Index           =   0
         Left            =   120
         Top             =   300
      End
      Begin VB.OptionButton Option1
         Caption         =   "B"
         Index           =   1
         Left            =   120
         Top             =   600
         Value           =   -1  'True
      End
      Begin VB.OptionButton Other
         Caption         =   "C"
         Left            =   120
         Top             =   900
      End
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' Code that selects an option button clears the others in its container, as a
' click does (REQ-0121): before the Click, and with no Click of the cleared.
Private Sub ShowAll(ByVal when As String)
    Debug.Print when; Option1(0).Value; Option1(1).Value; Other.Value; _
        Outside.Value
End Sub
Private Sub Form_Load()
    ShowAll "design "
    Option1(0).Value = True
    ShowAll "code A "
    Other.Value = True
    ShowAll "code C "
    Option1(1) = True
    ShowAll "default member B "
End Sub
Private Sub Option1_Click(Index As Integer)
    ShowAll "click" & Str$(Index) & " "
End Sub
Private Sub Other_Click()
    ShowAll "click C "
End Sub
Private Sub Outside_Click()
    ShowAll "click outside "
End Sub
Private Sub cmdQuit_Click()
    Unload Me
End Sub
