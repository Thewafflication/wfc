VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Button pictures"
   Begin VB.CheckBox Check1
      Height          =   600
      Style           =   1  'Graphical
      Width           =   600
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' A graphical button shows the picture of its state: DownPicture when
' checked, DisabledPicture when disabled, and MaskColor pixels as its
' background with UseMaskColor (REQ-0120, REQ-0121).
Private Sub Form_Activate()
    Dim base As String
    base = App.Path & "\261-button-picture-states."
    Check1.Picture = LoadPicture(base & "red.bmp")
    Check1.DownPicture = LoadPicture(base & "green.bmp")
    Check1.DisabledPicture = LoadPicture(base & "blue.bmp")
    Check1.Value = vbChecked
    Check1.Enabled = False
    Check1.Enabled = True
    Check1.Value = vbUnchecked
    Check1.MaskColor = vbWhite
    Check1.UseMaskColor = True
End Sub
