VERSION 5.00
Begin VB.Form frmEvA
   Caption         =   "A"
   ClientHeight    =   2000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   LinkTopic       =   "Form1"
   ScaleHeight     =   2000
   ScaleWidth      =   4000
   StartUpPosition =   3  'Windows Default
   Begin VB.TextBox Text1
      Height          =   285
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   1500
   End
   Begin VB.TextBox Text2
      Height          =   285
      Left            =   120
      TabIndex        =   1
      Top             =   600
      Width           =   1500
   End
End
Attribute VB_Name = "frmEvA"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Initialize()
    Ev "A.Initialize"
End Sub

Private Sub Form_Load()
    Ev "A.Load"
End Sub

Private Sub Form_Resize()
    Ev "A.Resize"
End Sub

Private Sub Form_Activate()
    Ev "A.Activate"
End Sub

Private Sub Form_Deactivate()
    Ev "A.Deactivate"
End Sub

Private Sub Form_GotFocus()
    Ev "A.GotFocus"
End Sub

Private Sub Form_LostFocus()
    Ev "A.LostFocus"
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Ev "A.QueryUnload" & UnloadMode
    If CancelUnload Then Cancel = 1
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Ev "A.Unload"
End Sub

Private Sub Form_Terminate()
    Ev "A.Terminate"
End Sub

Private Sub Text1_GotFocus()
    Ev "Text1.GotFocus"
End Sub

Private Sub Text1_LostFocus()
    Ev "Text1.LostFocus"
End Sub

Private Sub Text1_Validate(Cancel As Boolean)
    Ev "Text1.Validate"
    Cancel = CancelValidate
End Sub

Private Sub Text2_GotFocus()
    Ev "Text2.GotFocus"
End Sub

Private Sub Text2_LostFocus()
    Ev "Text2.LostFocus"
End Sub

Private Sub Text2_Validate(Cancel As Boolean)
    Ev "Text2.Validate"
    Cancel = CancelValidate
End Sub
