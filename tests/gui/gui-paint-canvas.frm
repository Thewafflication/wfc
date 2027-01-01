VERSION 5.00
Begin VB.Form frmCanvas 
   BackColor       =   &H00FFFFFF&
   Caption         =   "canvas"
   ClientHeight    =   1500
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   3000
   ScaleHeight     =   100
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   200
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer tmrClose 
      Enabled         =   0   'False
      Interval        =   100
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "frmCanvas"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Modal As Boolean

Private Sub Form_Load()
    Note "  canvas Load"
    Line (0, 0)-(20, 20), vbBlue, BF
End Sub
Private Sub Form_Activate()
    If Modal Then tmrClose.Enabled = True
End Sub
Private Sub Form_Resize()
    Note "  canvas Resize"
End Sub
Private Sub Form_Paint()
    Note "  canvas Paint " & Box(hDC)
    Line (40, 40)-(60, 60), vbGreen, BF
End Sub
Private Sub tmrClose_Timer()
    Note "  canvas Timer"
    Unload Me
End Sub
