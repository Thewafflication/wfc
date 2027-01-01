VERSION 5.00
Begin VB.Form frmPaint 
   BackColor       =   &H00FFFFFF&
   Caption         =   "paint"
   ClientHeight    =   3600
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   4500
   ScaleHeight     =   240
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   300
   StartUpPosition =   3  'Windows Default
   Begin guipaint.PaintBox Uc 
      Height          =   450
      Left            =   3000
      TabIndex        =   2
      Top             =   150
      Width           =   600
   End
   Begin VB.PictureBox picOff 
      BorderStyle     =   0  'None
      Height          =   450
      Left            =   900
      ScaleHeight     =   30
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   40
      TabIndex        =   0
      Top             =   900
      Width           =   600
   End
   Begin VB.PictureBox picOn 
      AutoRedraw      =   -1  'True
      BorderStyle     =   0  'None
      Height          =   450
      Left            =   1800
      ScaleHeight     =   30
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   40
      TabIndex        =   1
      Top             =   900
      Width           =   600
   End
   Begin VB.Label lblOne 
      BackColor       =   &H00FF00FF&
      Caption         =   "one"
      Height          =   300
      Left            =   3000
      TabIndex        =   3
      Top             =   900
      Width           =   600
   End
   Begin VB.Shape shpOne 
      BackColor       =   &H00808000&
      BackStyle       =   1  'Opaque
      BorderColor     =   &H00808000&
      Height          =   300
      Left            =   3000
      Top             =   1500
      Width           =   600
   End
End
Attribute VB_Name = "frmPaint"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Nested As Integer
Public Fill As Boolean

Private Sub Form_Load()
    Note "  Load"
End Sub
Private Sub Form_Resize()
    Note "  Resize " & ScaleWidth & "x" & ScaleHeight
End Sub
Private Sub Form_Paint()
    Note "  Paint " & Box(hDC)
    If Nested > 0 Then
        Nested = Nested - 1
        Me.Refresh
        Note "  nested done"
    End If
    If Fill Then
        Line (0, 0)-(300, 300), vbCyan, BF
    Else
        Line (100, 100)-(120, 120), vbGreen, BF
    End If
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Note "  Unload"
End Sub
Private Sub picOff_Paint()
    Note "  picOff Paint " & Box(picOff.hDC)
End Sub
Private Sub picOff_Resize()
    Note "  picOff Resize"
End Sub
Private Sub picOn_Paint()
    Note "  picOn Paint " & Box(picOn.hDC)
End Sub
