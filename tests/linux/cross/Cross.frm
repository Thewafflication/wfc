VERSION 5.00
Begin VB.Form Cross
   Caption         =   "Cross"
   ClientHeight    =   1500
   ClientWidth     =   3000
   Begin VB.Timer Timer1
      Interval        =   50
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "Cross"
Option Explicit

Private Sub Timer1_Timer()
    Say "form " & ScaleWidth & " " & ScaleHeight
    Unload Me
End Sub
