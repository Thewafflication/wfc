VERSION 5.00
Begin VB.Form Form1
   Caption         =   "OLE drag"
   ClientHeight    =   3600
   ClientLeft      =   3000
   ClientTop       =   3000
   ClientWidth     =   6000
   ScaleHeight     =   3600
   ScaleWidth      =   6000
   Begin VB.PictureBox Src
      Height          =   700
      Left            =   100
      Top             =   100
      Width           =   1500
   End
   Begin VB.PictureBox Pic
      Height          =   700
      Left            =   2000
      Top             =   100
      Width           =   1500
      OLEDropMode     =   1
      ScaleMode       =   3
   End
   Begin VB.TextBox Txt
      Height          =   700
      Left            =   4000
      Top             =   100
      Width           =   1500
      OLEDropMode     =   1
   End
   Begin VB.ListBox Lst
      Height          =   700
      Left            =   100
      Top             =   1000
      Width           =   1500
      MultiSelect     =   1
   End
   Begin VB.TextBox Auto
      Height          =   700
      Left            =   2000
      Top             =   1000
      Width           =   1500
      OLEDropMode     =   2
   End
   Begin VB.CommandButton Cmd
      Height          =   700
      Left            =   4000
      Top             =   1000
      Width           =   1500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' The events of OLE drags (REQ-0114). The probe that moved the real mouse
' gave the same order under Visual Basic 6.
Private StepNo As Long, Kind As Long, OverEffect As Long, DropEffect As Long
Private Sub StartDrag(Data As DataObject, Allowed As Long)
    Dim b(0 To 2) As Byte
    b(0) = 65: b(1) = 0: b(2) = 66
    Select Case Kind
    Case 1: Data.SetData "plain", 1: Allowed = 3
    Case 2: Data.SetData "plain", vbCFText: Allowed = 1
    Case 3: Data.SetData , vbCFText: Allowed = 3
    Case 4: Data.Files.Add "C:\a.txt": Data.Files.Add "C:\b.txt": Data.SetData , vbCFFiles: Allowed = 1
    Case 6: Data.SetData b, 1: Allowed = 1
    Case 12: Data.Files.Add "C:\a.txt": Allowed = 1
    End Select
End Sub
Private Sub ShowData(Data As DataObject)
    Dim i As Long, n As Long, v As Variant
    On Error Resume Next
    If Data.GetFormat(1) Then Ev "  text [" & Data.GetData(1) & "]"
    n = Data.Files.Count
    Ev "  files " & n & " err " & Err.Number & " " & Err.Description
    For i = 1 To n
        Ev "    " & Data.Files(i)
    Next
    Err.Clear
    v = Data.GetData(15)
    Ev "  get files err " & Err.Number
    Err.Clear
    v = Data.GetData(7)
    Ev "  missing err " & Err.Number & " " & Err.Description
    Err.Clear
    Data.SetData "x", 1
    Ev "  set err " & Err.Number & " " & Err.Description
End Sub
Private Sub Src_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Src Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Src_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Src SetData " & DataFormat
    Data.SetData "late text", 1
End Sub
Private Sub Src_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Ev "Src Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Src_OLECompleteDrag(Effect As Long)
    Ev "Src Complete " & Effect & " [" & Auto.Text & "] [" & Txt.Text & "]"
End Sub
Private Sub Src_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Ev "Src Over " & Effect & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Src_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Src Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    ShowData Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Pic_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Pic Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Pic_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Pic SetData " & DataFormat
    Data.SetData "late text", 1
End Sub
Private Sub Pic_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Ev "Pic Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Pic_OLECompleteDrag(Effect As Long)
    Ev "Pic Complete " & Effect & " [" & Auto.Text & "] [" & Txt.Text & "]"
End Sub
Private Sub Pic_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Ev "Pic Over " & Effect & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Pic_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Pic Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    ShowData Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Txt_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Txt Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Txt_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Txt SetData " & DataFormat
    Data.SetData "late text", 1
End Sub
Private Sub Txt_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Ev "Txt Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Txt_OLECompleteDrag(Effect As Long)
    Ev "Txt Complete " & Effect & " [" & Auto.Text & "] [" & Txt.Text & "]"
End Sub
Private Sub Txt_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Ev "Txt Over " & Effect & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Txt_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Txt Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    ShowData Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Lst_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Lst Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Lst_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Lst SetData " & DataFormat
    Data.SetData "late text", 1
End Sub
Private Sub Lst_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Ev "Lst Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Lst_OLECompleteDrag(Effect As Long)
    Ev "Lst Complete " & Effect & " [" & Auto.Text & "] [" & Txt.Text & "]"
End Sub
Private Sub Lst_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Ev "Lst Over " & Effect & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Lst_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Lst Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    ShowData Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Auto_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Auto Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Auto_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Auto SetData " & DataFormat
    Data.SetData "late text", 1
End Sub
Private Sub Auto_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Ev "Auto Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Auto_OLECompleteDrag(Effect As Long)
    Ev "Auto Complete " & Effect & " [" & Auto.Text & "] [" & Txt.Text & "]"
End Sub
Private Sub Auto_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Ev "Auto Over " & Effect & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Auto_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Auto Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    ShowData Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Cmd_Click()
    StepNo = StepNo + 1
    Select Case StepNo
    Case 1
        Ev "# text to pic"
        Kind = 1: OverEffect = -1: DropEffect = -1
    Case 2
        Ev "# text to textbox manual"
        Kind = 1: OverEffect = -1: DropEffect = -1
    Case 3
        Ev "# text to list none"
        Kind = 1: OverEffect = -1: DropEffect = -1
    Case 4
        Ev "# text to auto textbox"
        Kind = 1: OverEffect = -1: DropEffect = -1
    Case 5
        Ev "# over none"
        Kind = 1: OverEffect = 0: DropEffect = -1
    Case 6
        Ev "# over copy"
        Kind = 1: OverEffect = 1: DropEffect = -1
    Case 7
        Ev "# drop none"
        Kind = 1: OverEffect = -1: DropEffect = 0
    Case 8
        Ev "# drop move"
        Kind = 1: OverEffect = -1: DropEffect = 2
    Case 9
        Ev "# copy only"
        Kind = 2: OverEffect = -1: DropEffect = -1
    Case 10
        Ev "# late text"
        Kind = 3: OverEffect = -1: DropEffect = -1
    Case 11
        Ev "# files"
        Kind = 4: OverEffect = -1: DropEffect = -1
    Case 12
        Ev "# nothing"
        Kind = 5: OverEffect = -1: DropEffect = -1
    Case 13
        Ev "# bytes"
        Kind = 6: OverEffect = -1: DropEffect = -1
    Case 14
        Ev "# files without SetData"
        Kind = 12: OverEffect = -1: DropEffect = -1
    Case 15
        Ev "# files to auto"
        Kind = 4: OverEffect = -1: DropEffect = -1
    Case 16
        Ev "# from textbox default"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Txt.Text = "some words": Txt.SelStart = 5: Txt.SelLength = 5
    Case 17
        Ev "# from textbox auto"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Auto.Text = "some words": Auto.SelStart = 0: Auto.SelLength = 4: Auto.OLEDragMode = 1
    Case 18
        Ev "# move then manual"
        Kind = 0: OverEffect = -1: DropEffect = 2
        Auto.Text = "abcdef": Auto.SelStart = 1: Auto.SelLength = 2
    Case 19
        Ev "# auto move text"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Auto.Text = "hello world": Auto.SelStart = 2: Auto.SelLength = 3: Txt.OLEDropMode = 2: Txt.Text = ""
    Case 20
        Ev "# auto move same box"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Auto.Text = "hello world": Auto.SelStart = 2: Auto.SelLength = 3
    Case 21
        Ev "# read only"
        Kind = 1: OverEffect = -1: DropEffect = -1
        Auto.Locked = True
    Case 22
        Ev "# maxlength"
        Kind = 1: OverEffect = -1: DropEffect = -1
        Auto.Locked = False: Auto.Text = "abc": Auto.MaxLength = 5
    Case 23
        Ev "# from list auto"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Lst.AddItem "one": Lst.AddItem "two": Lst.AddItem "three": Lst.Selected(0) = True: Lst.Selected(2) = True: Lst.OLEDragMode = 1
    Case 24
        Ev "# disabled"
        Kind = 1: OverEffect = -1: DropEffect = -1
        Pic.Enabled = False
    End Select
End Sub
