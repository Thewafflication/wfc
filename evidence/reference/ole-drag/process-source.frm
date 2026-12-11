VERSION 5.00
Begin VB.Form Form1
   BorderStyle     =   0
   ClientHeight    =   3000
   ClientLeft      =   1500
   ClientTop       =   3000
   ClientWidth     =   3000
   Begin VB.Timer T
      Interval        =   9000
   End
   Begin VB.TextBox Txt
      Height          =   500
      OLEDragMode     =   1
      Text            =   "café text"
      Width           =   2000
   End
   Begin VB.PictureBox Src
      Height          =   500
      Top             =   1000
      Width           =   2000
   End
End
Attribute VB_Name = "Form1"
Attribute VB_PredeclaredId = True
Private Type POINTAPI
    X As Long
    Y As Long
End Type
Private Type RECT
    L As Long
    T As Long
    R As Long
    B As Long
End Type
Private Declare Function SetWindowPos Lib "user32" (ByVal hwnd As Long, ByVal a As Long, ByVal X As Long, ByVal Y As Long, ByVal cx As Long, ByVal cy As Long, ByVal f As Long) As Long
Private Declare Function GetCursorPos Lib "user32" (p As POINTAPI) As Long
Private Declare Function SetCursorPos Lib "user32" (ByVal X As Long, ByVal Y As Long) As Long
Private Declare Function ClipCursor Lib "user32" (r As Any) As Long
Private Declare Sub mouse_event Lib "user32" (ByVal f As Long, ByVal dx As Long, ByVal dy As Long, ByVal d As Long, ByVal e As Long)
Private Old As POINTAPI, StepNo As Long, Beats As Long, ToX As Long, ToY As Long
Private Sub Form_Load()
    GetCursorPos Old
    StepNo = 1: Txt.SelStart = 0: Txt.SelLength = 4
    SetWindowPos Me.hwnd, -1, 100, 200, 0, 0, 1
End Sub
Private Sub Src_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    StepNo = StepNo + 1
    Src.OLEDrag
End Sub
Private Sub Src_OLEStartDrag(Data As DataObject, AllowedEffects As Long)
    Select Case StepNo
    Case 2: Data.SetData , vbCFText: AllowedEffects = 3
    Case 3: Data.Files.Add "C:\x\a.txt": Data.Files.Add "C:\x\b c.txt": Data.SetData , vbCFFiles: AllowedEffects = 1
    Case 4: Data.SetData LoadPicture(App.Path & "\q.bmp"), vbCFBitmap: AllowedEffects = 1
    End Select
End Sub
Private Sub Src_OLESetData(Data As DataObject, DataFormat As Integer)
    Ev "setdata " & DataFormat
    Data.SetData "late", 1
End Sub
Private Sub Src_OLECompleteDrag(Effect As Long)
    Ev "complete " & Effect
End Sub
Private Sub Txt_OLECompleteDrag(Effect As Long)
    Ev "complete " & Effect & " [" & Txt.Text & "]"
End Sub
Private Sub T_Timer()
    Unload Me
End Sub
