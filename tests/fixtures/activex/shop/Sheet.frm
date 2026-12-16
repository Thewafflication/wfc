VERSION 5.00
Begin VB.Form Sheet 
   Caption         =   "Sheet"
   ClientHeight    =   1200
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3600
   LinkTopic       =   "Sheet"
   ScaleHeight     =   1200
   ScaleWidth      =   3600
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer Timer1 
      Interval        =   50
      Left            =   120
      Top             =   120
   End
   Begin VB.Label Label1 
      Caption         =   "This window closes itself."
      Height          =   255
      Left            =   720
      TabIndex        =   0
      Top             =   240
      Width           =   2400
   End
End
Attribute VB_Name = "Sheet"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Answer As String
Private Sub Timer1_Timer()
    Answer = Label1.Caption
    Timer1.Enabled = False
    Me.Hide
End Sub
