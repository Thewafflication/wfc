VERSION 5.00
Begin VB.Form B
   Caption         =   "B"
   Begin VB.CommandButton Go
      Caption = "Go"
      Height = 300
      Width = 900
   End
End
Attribute VB_Name = "B"
Public Got As String
Private Sub Go_Click()
    Got = ReadIt(App.Path & "\348-modal-file-read.txt")
    Hide
End Sub
