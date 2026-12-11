VERSION 5.00
Begin VB.Form Form1
   Caption         =   "End in Terminate"
   ClientHeight    =   1000
   ClientWidth     =   2000
   Begin VB.CommandButton cmdQuit
      Caption         =   "Quit"
      Height          =   400
      Left            =   100
      Top             =   100
      Width           =   900
   End
End
Attribute VB_Name = "Form1"
Attribute VB_PredeclaredId = True
Option Explicit
' End in Form_Terminate ends the program as it would end anyway: no error,
' and nothing after it runs.
Private Sub cmdQuit_Click()
    Print "quit"
    Unload Me
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "unload"
End Sub
Private Sub Form_Terminate()
    Debug.Print "terminate"
    End
    Debug.Print "not reached"
End Sub
