VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Window state"
End
Attribute VB_Name = "Form1"
Option Explicit
' FormWindowStateConstants: vbNormal, vbMinimized and vbMaximized resolve
' under Option Explicit, and a form's WindowState takes and returns them.
Private Sub Form_Load()
    Debug.Print vbNormal; vbMinimized; vbMaximized
    Me.WindowState = vbMinimized
    Debug.Print Me.WindowState = vbMinimized
    Me.WindowState = vbMaximized
    Debug.Print Me.WindowState
    Me.WindowState = vbNormal
    Debug.Print Me.WindowState
    Unload Me
End Sub
