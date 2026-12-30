VERSION 5.00
Begin VB.MDIForm Frame
   Caption         =   "mdicap"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Frame"
   Begin VB.PictureBox Bar
      Align           =   1  'Align Top
      Height          =   900
      Left            =   0
      ScaleHeight     =   840
      ScaleWidth      =   5940
      TabIndex        =   0
      Top             =   0
      Width           =   6000
      Begin FormMembers.Sized Held
         Height          =   600
         Left            =   0
         TabIndex        =   1
         Top             =   0
         Width           =   900
      End
   End
   Begin VB.Menu mnuFile
      Caption         =   "File"
   End
End
Attribute VB_Name = "Frame"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public Property Get Mark() As String
    Mark = "shared by frame"
End Property

Public Sub Counts()
    Say "mdi " & Count & " " & Me.Count & " " & Controls.Count
    Held.ParentNames
    Held.Change 600, 600
End Sub
