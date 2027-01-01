VERSION 5.00
Begin VB.UserControl PaintBox 
   ClientHeight    =   450
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   600
   ScaleHeight     =   30
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   40
End
Attribute VB_Name = "PaintBox"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Sub Poke()
    UserControl.Refresh
    Note "  poked"
End Sub
Private Sub UserControl_Paint()
    Note "  Uc Paint " & Box(UserControl.hDC)
End Sub
Private Sub UserControl_Resize()
    Note "  Uc Resize"
End Sub
