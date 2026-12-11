VERSION 5.00
Begin VB.Form Form1
   BorderStyle     =   0
   ClientHeight    =   3000
   ClientLeft      =   6000
   ClientTop       =   3000
   ClientWidth     =   4500
   Begin VB.Timer T
      Interval        =   10000
   End
   Begin VB.TextBox Auto
      Height          =   750
      Left            =   0
      OLEDropMode     =   2
      Top             =   1500
      Width           =   4500
   End
   Begin VB.PictureBox Pic
      Height          =   1500
      Left            =   0
      OLEDropMode     =   1
      ScaleMode       =   3
      Top             =   0
      Width           =   4500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_PredeclaredId = True
Private Declare Function SetWindowPos Lib "user32" (ByVal hwnd As Long, ByVal a As Long, ByVal X As Long, ByVal Y As Long, ByVal cx As Long, ByVal cy As Long, ByVal f As Long) As Long
Private Sub Form_Load()
    SetWindowPos Me.hwnd, -1, 400, 200, 0, 0, 1
End Sub
Private Sub Pic_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    If State < 2 Then Ev "over " & Effect & " " & X & "," & Y & " " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(15)
    Effect = 1
End Sub
Private Sub Pic_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim i As Long
    Ev "drop " & Effect & " " & X & "," & Y
    If Data.GetFormat(1) Then Ev "  [" & Data.GetData(1) & "]"
    If Data.GetFormat(15) Then
        For i = 1 To Data.Files.Count
            Ev "  file " & Data.Files(i)
        Next
    End If
    If Data.GetFormat(2) Then
        Set Pic.Picture = Data.GetData(2)
        Ev "  picture " & Pic.Picture.Type & " " & Pic.Picture.Width & "x" & Pic.Picture.Height
    End If
    Effect = 1
End Sub
Private Sub T_Timer()
    Ev "end [" & Auto.Text & "]"
    Unload Me
End Sub
