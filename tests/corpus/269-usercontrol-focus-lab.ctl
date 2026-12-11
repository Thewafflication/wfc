VERSION 5.00
Begin VB.UserControl Lab
   AccessKeys      =   "l"
   CanGetFocus     =   0   'False
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   900
   ScaleWidth      =   1800
End
Attribute VB_Name = "Lab"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private Sub Note(ByVal s As String)
    Ev "  " & Ambient.DisplayName & " " & s
End Sub
Private Sub UserControl_AccessKeyPress(KeyAscii As Integer)
    Note "AccessKeyPress " & KeyAscii
End Sub
Private Sub UserControl_AmbientChanged(PropertyName As String)
    Note "AmbientChanged " & PropertyName & " " & Ambient.DisplayAsDefault
End Sub
Private Sub UserControl_EnterFocus()
    Note "EnterFocus"
End Sub
Private Sub UserControl_ExitFocus()
    Note "ExitFocus"
End Sub
Private Sub UserControl_GotFocus()
    Note "GotFocus"
End Sub
Private Sub UserControl_LostFocus()
    Note "LostFocus"
End Sub
