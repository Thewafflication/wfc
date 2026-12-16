VERSION 5.00
Begin VB.Form HelloForm
   Caption         =   "Hello"
   ClientHeight    =   1200
   ClientLeft      =   60
   ClientTop       =   360
   ClientWidth     =   3000
   Begin VB.Timer tmrQuit
      Interval        =   3000
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "HelloForm"
Option Explicit

Private Declare Function IsWindowVisible Lib "user32" (ByVal hwnd As Long) As Long

' Records whether the window was on the screen, then ends the program.
' It stays open for three seconds, so that a test sees the editor's run mode on
' a busy machine.
Private Sub tmrQuit_Timer()
    Dim f As Integer
    tmrQuit.Enabled = False
    f = FreeFile
    Open App.Path & "\shown.txt" For Output As #f
    Print #f, "visible " & CStr(IsWindowVisible(Me.hwnd) <> 0)
    Close #f
    Debug.Print "Hello says goodbye"
    Unload Me
End Sub
