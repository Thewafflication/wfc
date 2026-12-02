VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Sample"
   ClientHeight    =   3195
   ClientWidth     =   4680
   Icon            =   "Form1.frx":0000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3195
   ScaleWidth      =   4680
   StartUpPosition =   3  'Windows Default
   Begin VB.PictureBox Picture1
      Height          =   495
      Left            =   120
      Picture         =   "Form1.frx":048A
      ScaleHeight     =   435
      ScaleWidth      =   435
      TabIndex        =   0
      Top             =   120
      Width           =   495
   End
   Begin VB.Frame Frame1
      Caption         =   "Choices"
      Height          =   2000
      Left            =   720
      TabIndex        =   1
      Top             =   120
      Width           =   3000
      Begin VB.ListBox List1
         Height          =   1035
         ItemData        =   "Form1.frx":0576
         Left            =   120
         List            =   "Form1.frx":054C
         TabIndex        =   2
         Top             =   240
         Width           =   2000
      End
      Begin VB.OptionButton Option1
         Caption         =   "One"
         Height          =   255
         Index           =   0
         Left            =   120
         TabIndex        =   3
         Top             =   1400
         Width           =   1000
      End
      Begin VB.OptionButton Option1
         Caption         =   "Two"
         Height          =   255
         Index           =   1
         Left            =   1200
         TabIndex        =   4
         Top             =   1400
         Width           =   1000
      End
   End
   Begin VB.Label Label1
      BeginProperty Font
         Name            =   "Arial"
         Size            =   9.75
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Caption         =   $"Form1.frx":0513
      Height          =   615
      Left            =   120
      TabIndex        =   5
      Top             =   2280
      Width           =   4335
   End
   Begin VB.Image Image1
      Height          =   255
      Left            =   3960
      Picture         =   "Form1.frx":04DC
      Top             =   120
      Width           =   255
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub Form_Load()
    Label1.Caption = "Begin VB.Label NotAControl"
End Sub
