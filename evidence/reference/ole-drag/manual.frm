VERSION 5.00
Begin VB.Form Form1
   Caption         =   "OleProbe"
   ClientHeight    =   3600
   ClientLeft      =   3000
   ClientTop       =   3000
   ClientWidth     =   6000
   OLEDropMode     =   1
   ScaleHeight     =   3600
   ScaleWidth      =   6000
   Begin VB.Timer Timer1
      Interval        =   150
      Left            =   5500
      Top             =   3000
   End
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
   End
   Begin VB.TextBox Auto
      Height          =   700
      Left            =   2000
      Top             =   1000
      Width           =   1500
      OLEDropMode     =   2
   End
   Begin VB.PictureBox AutoPic
      Height          =   700
      Left            =   4000
      Top             =   1000
      Width           =   1500
      OLEDropMode     =   2
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Type POINTAPI
    X As Long
    Y As Long
End Type
Private Declare Function GetCursorPos Lib "user32" (p As POINTAPI) As Long
Private Declare Function SetCursorPos Lib "user32" (ByVal X As Long, ByVal Y As Long) As Long
Private Declare Function ClientToScreen Lib "user32" (ByVal hwnd As Long, p As POINTAPI) As Long
Private Declare Function SetWindowPos Lib "user32" (ByVal hwnd As Long, ByVal a As Long, ByVal X As Long, ByVal Y As Long, ByVal cx As Long, ByVal cy As Long, ByVal f As Long) As Long
Private Declare Sub mouse_event Lib "user32" (ByVal f As Long, ByVal dx As Long, ByVal dy As Long, ByVal d As Long, ByVal e As Long)
Private Type RECT
    L As Long
    T As Long
    R As Long
    B As Long
End Type
Private Declare Function GetWindowRect Lib "user32" (ByVal hwnd As Long, r As RECT) As Long
Private Declare Function ClipCursor Lib "user32" (r As Any) As Long
Private Old As POINTAPI, Beats As Long, Last As String
Private StepNo As Long, Kind As Long, OverEffect As Long, DropEffect As Long
Private Sub Aim(c As Object)
    Dim p As POINTAPI
    p.X = 20: p.Y = 10
    If c Is Me Then p.X = 150: p.Y = 200
    ClientToScreen c.hwnd, p
    Dim w As RECT
    GetWindowRect Me.hwnd, w
    ClipCursor w
    SetCursorPos p.X, p.Y
    Beats = 0
    mouse_event 2, 0, 0, 0, 0
End Sub
Private Sub Beat(ByVal s As String)
    If s <> Last Then Ev s
    Last = s
    If InStr(s, "Feedback") Then
        Beats = Beats + 1
        If Beats = 3 Then mouse_event 4, 0, 0, 0, 0
        If Beats > 200 Then Ev "stuck": End
    End If
End Sub
Private Sub StartDrag(Data As DataObject, Allowed As Long)
    Dim b(0 To 2) As Byte
    On Error Resume Next
    b(0) = 65: b(1) = 0: b(2) = 66
    Select Case Kind
    Case 1: Data.SetData "plain", 1: Allowed = 3
    Case 2: Data.SetData "plain", vbCFText: Allowed = 1
    Case 3: Data.SetData , vbCFText: Allowed = 3
    Case 4: Data.Files.Add App.Path & "\a.txt": Data.Files.Add App.Path & "\b.txt": Data.SetData , vbCFFiles: Allowed = 1
    Case 6: Data.SetData b, 1: Allowed = 1
    Case 7: Data.SetData LoadPicture(App.Path & "\p.bmp"), vbCFBitmap: Allowed = 1
    Case 8: Data.SetData "plain", 1: Data.SetData "rich", vbCFRTF: Allowed = 1
    Case 9: Data.SetData b, 600: Allowed = 1
    Case 10: Data.SetData "moved", 1: Allowed = 2
    End Select
    If Err.Number Then Ev "  start err " & Err.Number & " " & Err.Description
End Sub
Private Sub Show_Data(Data As DataObject)
    Dim v As Variant, f As Variant, i As Long
    On Error Resume Next
    For Each f In Array(1, 2, 3, 8, 9, 13, 14, 15, vbCFRTF, 600)
        If Data.GetFormat(f) Then
            Err.Clear
            v = Empty
            v = Data.GetData(f)
            Ev "  has " & f & " " & TypeName(v) & " err " & Err.Number
            If VarType(v) = vbString Then Ev "    [" & v & "]"
            If VarType(v) = vbArray + vbByte Then Ev "    " & LBound(v) & ".." & UBound(v) & " " & v(0) & " " & v(UBound(v))
        End If
    Next
    Err.Clear
    i = 0
    i = Data.Files.Count
    Ev "  files " & i & " err " & Err.Number & " " & Err.Description
    Dim k As Long
    For k = 1 To i
        Ev "    " & Mid$(Data.Files(k), InStrRev(Data.Files(k), "\"))
    Next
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
    If DataFormat = 1 Then Data.SetData "late text", 1 Else Data.SetData "late other", DataFormat
End Sub
Private Sub Src_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Beat "Src Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Src_OLECompleteDrag(Effect As Long)
    Ev "Src Complete " & Effect
End Sub
Private Sub Src_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Beat "Src Over " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(8) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Src_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Src Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    Show_Data Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Pic_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Pic Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Pic_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Pic SetData " & DataFormat
    If DataFormat = 1 Then Data.SetData "late text", 1 Else Data.SetData "late other", DataFormat
End Sub
Private Sub Pic_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Beat "Pic Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Pic_OLECompleteDrag(Effect As Long)
    Ev "Pic Complete " & Effect
End Sub
Private Sub Pic_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Beat "Pic Over " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(8) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Pic_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Pic Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    Show_Data Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Txt_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Txt Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Txt_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Txt SetData " & DataFormat
    If DataFormat = 1 Then Data.SetData "late text", 1 Else Data.SetData "late other", DataFormat
End Sub
Private Sub Txt_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Beat "Txt Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Txt_OLECompleteDrag(Effect As Long)
    Ev "Txt Complete " & Effect
End Sub
Private Sub Txt_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Beat "Txt Over " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(8) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Txt_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Txt Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    Show_Data Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Lst_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Lst Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Lst_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Lst SetData " & DataFormat
    If DataFormat = 1 Then Data.SetData "late text", 1 Else Data.SetData "late other", DataFormat
End Sub
Private Sub Lst_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Beat "Lst Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Lst_OLECompleteDrag(Effect As Long)
    Ev "Lst Complete " & Effect
End Sub
Private Sub Lst_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Beat "Lst Over " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(8) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Lst_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Lst Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    Show_Data Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Auto_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Auto Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Auto_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Auto SetData " & DataFormat
    If DataFormat = 1 Then Data.SetData "late text", 1 Else Data.SetData "late other", DataFormat
End Sub
Private Sub Auto_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Beat "Auto Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Auto_OLECompleteDrag(Effect As Long)
    Ev "Auto Complete " & Effect
End Sub
Private Sub Auto_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Beat "Auto Over " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(8) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Auto_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Auto Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    Show_Data Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub AutoPic_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "AutoPic Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub AutoPic_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "AutoPic SetData " & DataFormat
    If DataFormat = 1 Then Data.SetData "late text", 1 Else Data.SetData "late other", DataFormat
End Sub
Private Sub AutoPic_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Beat "AutoPic Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub AutoPic_OLECompleteDrag(Effect As Long)
    Ev "AutoPic Complete " & Effect
End Sub
Private Sub AutoPic_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Beat "AutoPic Over " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(8) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub AutoPic_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "AutoPic Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    Show_Data Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Form_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Ev "Form Start " & AllowedEffects & " text " & Data.GetFormat(1) & " files " & Data.GetFormat(15)
    StartDrag Data, AllowedEffects
End Sub
Private Sub Form_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "Form SetData " & DataFormat
    If DataFormat = 1 Then Data.SetData "late text", 1 Else Data.SetData "late other", DataFormat
End Sub
Private Sub Form_OLEGiveFeedback(Effect As Long, DefaultCursors As Boolean)
    Beat "Form Feedback " & Effect & " " & DefaultCursors
End Sub
Private Sub Form_OLECompleteDrag(Effect As Long)
    Ev "Form Complete " & Effect
End Sub
Private Sub Form_OLEDragOver(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single, State As Integer)
    Beat "Form Over " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y) & " state " & State & " " & Data.GetFormat(1) & Data.GetFormat(2) & Data.GetFormat(8) & Data.GetFormat(15)
    If OverEffect >= 0 Then Effect = OverEffect
End Sub
Private Sub Form_OLEDragDrop(Data As DataObject, Effect As Long, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Ev "Form Drop " & Effect & " b" & Button & " s" & Shift & " " & CLng(X) & "," & CLng(Y)
    Show_Data Data
    If DropEffect >= 0 Then Effect = DropEffect
End Sub
Private Sub Form_Load()
    GetCursorPos Old
    SetWindowPos Me.hwnd, -1, 0, 0, 0, 0, 3
End Sub
Private Sub Timer1_Timer()
    On Error GoTo bad
    Timer1.Enabled = False
    StepNo = StepNo + 1
    Select Case StepNo
    Case 1
        Ev "# text to pic"
        Kind = 1: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 2
        Ev "# text to textbox manual"
        Kind = 1: OverEffect = -1: DropEffect = -1
        
        Aim Txt
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 3
        Ev "# text to list none"
        Kind = 1: OverEffect = -1: DropEffect = -1
        Lst.OLEDropMode = 0
        Aim Lst
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 4
        Ev "# text to auto textbox"
        Kind = 1: OverEffect = -1: DropEffect = -1
        
        Aim Auto
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 5
        Ev "# over none"
        Kind = 1: OverEffect = 0: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 6
        Ev "# over copy"
        Kind = 1: OverEffect = 1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 7
        Ev "# over move"
        Kind = 1: OverEffect = 2: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 8
        Ev "# drop none"
        Kind = 1: OverEffect = -1: DropEffect = 0
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 9
        Ev "# drop move"
        Kind = 1: OverEffect = -1: DropEffect = 2
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 10
        Ev "# copy only"
        Kind = 2: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 11
        Ev "# late text"
        Kind = 3: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 12
        Ev "# files"
        Kind = 4: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 13
        Ev "# nothing"
        Kind = 5: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 14
        Ev "# bytes"
        Kind = 6: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 15
        Ev "# picture"
        Kind = 7: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 16
        Ev "# picture to auto"
        Kind = 7: OverEffect = -1: DropEffect = -1
        
        Aim AutoPic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 17
        Ev "# two formats"
        Kind = 8: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 18
        Ev "# custom"
        Kind = 9: OverEffect = -1: DropEffect = -1
        
        Aim Pic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 19
        Ev "# move to auto text"
        Kind = 10: OverEffect = -1: DropEffect = -1
        
        Aim Auto
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 20
        Ev "# text to auto pic"
        Kind = 1: OverEffect = -1: DropEffect = -1
        
        Aim AutoPic
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 21
        Ev "# files to auto"
        Kind = 4: OverEffect = -1: DropEffect = -1
        
        Aim Auto
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 22
        Ev "# from textbox default"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Txt.Text = "some words": Txt.SelStart = 5: Txt.SelLength = 5
        Aim Pic
        Last = ""
        Txt.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 23
        Ev "# from textbox auto"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Auto.Text = "some words": Auto.SelStart = 0: Auto.SelLength = 4: Auto.OLEDragMode = 1
        Aim Pic
        Last = ""
        Auto.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 24
        Ev "# from textbox auto to self"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Auto.SelStart = 0: Auto.SelLength = 4
        Aim Auto
        Last = ""
        Auto.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 25
        Ev "# from list auto"
        Kind = 0: OverEffect = -1: DropEffect = -1
        Lst.AddItem "one": Lst.ListIndex = 0: Lst.OLEDragMode = 1
        Aim Pic
        Last = ""
        Lst.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 26
        Ev "# from pic auto"
        Kind = 0: OverEffect = -1: DropEffect = -1
        AutoPic.OLEDragMode = 1
        Aim Pic
        Last = ""
        AutoPic.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case 27
        Ev "# to form"
        Kind = 1: OverEffect = -1: DropEffect = -1
        
        Aim Me
        Last = ""
        Src.OLEDrag
        mouse_event 4, 0, 0, 0, 0
        ClipCursor ByVal 0&
        Ev "returned [" & Txt.Text & "] [" & Auto.Text & "] " & AutoPic.Picture.Type
    Case Else
        SetCursorPos Old.X, Old.Y
        Unload Me
        Exit Sub
    End Select
    Timer1.Enabled = True
    Exit Sub
bad:
    Ev "error " & Err.Number & " " & Err.Description
    Timer1.Enabled = True
End Sub
