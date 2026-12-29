VERSION 5.00
Begin VB.Form frmModal
   Caption         =   "modal"
   ClientHeight    =   1500
   ClientLeft      =   3600
   ClientTop       =   3600
   ClientWidth     =   3000
   LinkTopic       =   "frmModal"
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer tmr
      Interval        =   50
      Left            =   0
      Top             =   0
   End
   Begin VB.Menu mnuAsk
      Caption         =   "&Ask"
      Begin VB.Menu mnuClose
         Caption         =   "&Close"
      End
   End
End
Attribute VB_Name = "frmModal"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' The menu bar of a modal form; ok when that of the form behind it was too.

Private Sub tmr_Timer()
    tmr.Enabled = False
    StartDrive
    OpenMenu Me.hWnd, "a", "?DE"
    EndDrive
    If Trace <> "Ask;[Close!:0];Close;" Then
        Caption = "failed: " & Trace
    Else
        Caption = frmBar.Caption
    End If
End Sub
Private Sub mnuAsk_Click()
    Trace = Trace & "Ask;"
    mnuClose.Caption = "Close!"
End Sub
Private Sub mnuClose_Click()
    Trace = Trace & "Close;"
End Sub
