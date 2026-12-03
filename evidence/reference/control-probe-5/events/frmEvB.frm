VERSION 5.00
Begin VB.Form frmEvB
   Caption         =   "B"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Form1"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   StartUpPosition =   3  'Windows Default
End
Attribute VB_Name = "frmEvB"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Initialize()
    Ev "B.Initialize"
End Sub

Private Sub Form_Load()
    Ev "B.Load"
End Sub

Private Sub Form_Resize()
    Ev "B.Resize"
End Sub

Private Sub Form_Activate()
    Ev "B.Activate"
End Sub

Private Sub Form_Deactivate()
    Ev "B.Deactivate"
End Sub

Private Sub Form_GotFocus()
    Ev "B.GotFocus"
End Sub

Private Sub Form_LostFocus()
    Ev "B.LostFocus"
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Ev "B.QueryUnload" & UnloadMode
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Ev "B.Unload"
End Sub

Private Sub Form_Terminate()
    Ev "B.Terminate"
End Sub
