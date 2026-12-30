VERSION 5.00
Begin VB.Form A
   Caption         =   "A"
   Begin VB.CommandButton Go
      Caption = "Go"
      Height = 300
      Width = 900
   End
End
Attribute VB_Name = "A"
Private Sub Go_Click()
    Tag = Tag & "|" & ReadIt(App.Path & "\348-modal-file-read.txt")
    B.Show vbModal, Me
    Tag = Tag & "|" & ReadIt(App.Path & "\348-modal-file-read.txt")
    Tag = Tag & "|" & B.Got
End Sub
