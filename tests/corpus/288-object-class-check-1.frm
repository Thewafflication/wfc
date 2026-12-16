VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   3090
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4680
   LinkTopic       =   "Form1"
   ScaleHeight     =   3090
   ScaleWidth      =   4680
   Begin VB.TextBox Text1 
      Height          =   375
      Left            =   0
      TabIndex        =   0
      Top             =   0
      Width           =   1000
   End
   Begin VB.Label Label1 
      Caption         =   "L"
      Height          =   375
      Left            =   0
      TabIndex        =   1
      Top             =   600
      Width           =   1000
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Mark As Long
Public Sub Pass()
    FromForm Me, Me
End Sub
Public Sub PassOther()
    Dim o As Object
    Set o = Form2
    FromForm o, Me
End Sub
