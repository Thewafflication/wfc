VERSION 5.00
Begin VB.Form frmClip 
   BackColor       =   &H00FFFFFF&
   Caption         =   "clip"
   ClipControls    =   0   'False
   ClientHeight    =   1500
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   3000
   ScaleHeight     =   100
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   200
   StartUpPosition =   3  'Windows Default
   Begin VB.Shape shpIn 
      BackColor       =   &H00808000&
      BackStyle       =   1  'Opaque
      BorderColor     =   &H00808000&
      Height          =   300
      Left            =   1500
      Top             =   600
      Width           =   300
   End
   Begin VB.Timer tmrClose 
      Enabled         =   0   'False
      Interval        =   100
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "frmClip"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Modal As Boolean
Public Fill As Boolean

Private Sub Form_Load()
    Note "  clip Load"
    Line (0, 0)-(20, 20), vbBlue, BF
End Sub
Private Sub Form_Resize()
    Note "  clip Resize"
End Sub
Private Sub Form_Paint()
    Note "  clip Paint " & Box(hDC)
    If Fill Then Line (0, 0)-(300, 300), vbCyan, BF
    Line (40, 40)-(60, 60), vbGreen, BF
End Sub
Private Sub tmrClose_Timer()
    Note "  clip Timer"
    Unload Me
End Sub
