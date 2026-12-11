VERSION 5.00
Begin VB.Form Form2
   Caption         =   "Other"
   ClientHeight    =   1000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   2000
   ScaleHeight     =   1000
   ScaleWidth      =   2000
   Begin VB.TextBox Text2
      Height          =   300
      Left            =   100
      TabIndex        =   0
      Top             =   100
      Width           =   1200
   End
End
Attribute VB_Name = "Form2"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Activate()
    Ev "Form2 Activate"
End Sub
Private Sub Form_Deactivate()
    Ev "Form2 Deactivate"
End Sub
Private Sub Text2_GotFocus()
    Ev "Text2 got"
End Sub
Private Sub Text2_LostFocus()
    Ev "Text2 lost"
End Sub
