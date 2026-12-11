VERSION 5.00
Begin VB.UserControl Meter
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   1200
   ScaleWidth      =   2400
End
Attribute VB_Name = "Meter"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Event Changed(ByVal s As String)
Public Event Ask(ByVal s As String, Cancel As Boolean, Count As Long)
Private Sub Tell(ByVal s As String)
    Ev s & " " & EventsFrozen
    RaiseEvent Changed(s)
End Sub
Public Sub Go()
    Dim c As Boolean, n As Long
    Tell "go"
    n = 5
    RaiseEvent Ask("text", c, n)
    Ev "asked " & c & " " & n
End Sub
Private Sub UserControl_Initialize()
    Ev "initialize"
    RaiseEvent Changed("initialize")
End Sub
Private Sub UserControl_Resize()
    If Width > 0 Then Tell "resize"
End Sub
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    Tell "read"
End Sub
Private Sub UserControl_Show()
    Tell "show"
End Sub
Private Sub UserControl_Hide()
    Tell "hide"
End Sub
Private Sub UserControl_Terminate()
    Ev "terminate"
    RaiseEvent Changed("terminate")
End Sub
