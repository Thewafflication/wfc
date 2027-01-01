VERSION 5.00
Begin VB.Form frmShortcut
   Caption         =   "running"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "frmShortcut"
   ScaleHeight     =   3000
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.TextBox Text1
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   4000
   End
   Begin VB.Timer tmr
      Interval        =   300
      Left            =   4200
      Top             =   2400
   End
   Begin VB.Menu mnuEdit
      Caption         =   "&Edit"
      Begin VB.Menu mnuPaste
         Caption         =   "&Paste"
         Shortcut        =   ^V
      End
   End
End
Attribute VB_Name = "frmShortcut"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetKeyboardState Lib "user32" (pbKeyState As Byte) As Long
Private Declare Function SetKeyboardState Lib "user32" (lppbKeyState As Byte) As Long
Private Declare Function GetFocus Lib "user32" () As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long

' Ctrl+V in a text box of a form whose Edit > Paste has the Shortcut ^V
' pastes once: the menu takes the key (VB's accelerator table), its Click
' sends WM_PASTE, and the text box does not paste by itself as well. On a
' form whose menus have other shortcuts the text box pastes as usual.
' The key is posted with Ctrl down in the keyboard state, so it takes the
' path of a real keystroke without needing the foreground.
' Windows' clipboard history opens the clipboard at times of its own, and a
' text box that pastes just then gets nothing. Only then is the key sent again.
Public clicks As Long
Private stage As Long
Private tries As Long
Private saved As String
Private problems As String

Private Sub mnuPaste_Click()
    clicks = clicks + 1
    SendMessage GetFocus(), &H302, 0, 0
End Sub

Public Sub HoldCtrl(ByVal down As Boolean)
    Dim keys(255) As Byte
    GetKeyboardState keys(0)
    ' Shift or Alt held at the keyboard when the test starts would make this
    ' another shortcut.
    keys(&H10) = 0
    keys(&HA0) = 0
    keys(&HA1) = 0
    keys(&H12) = 0
    keys(&HA4) = 0
    keys(&HA5) = 0
    keys(&H11) = IIf(down, &H80, 0)
    keys(&HA2) = IIf(down, &H80, 0)
    SetKeyboardState keys(0)
End Sub

Public Sub CtrlV(ByVal target As Long)
    HoldCtrl True
    PostMessage target, &H100, &H56, &H2F0001
    PostMessage target, &H101, &H56, &HC02F0001
End Sub

Private Sub Form_Load()
    saved = Clipboard.GetText
    Clipboard.Clear
    Clipboard.SetText "ABC"
End Sub

Private Sub tmr_Timer()
    stage = stage + 1
    Select Case stage
    Case 1
        Text1.SetFocus
    Case 2
        CtrlV Text1.hWnd
    Case 4
        HoldCtrl False
        If Text1.Text = "" And clicks = 1 And tries < 3 Then
            tries = tries + 1
            clicks = 0
            stage = 1
            Exit Sub
        End If
        tries = 0
        If Text1.Text <> "ABC" Or clicks <> 1 Then problems = problems & " shortcut form: [" & Text1.Text & "] clicks " & clicks & ";"
        frmShortcutOther.Show
    Case 5
        frmShortcutOther.Text1.SetFocus
    Case 6
        CtrlV frmShortcutOther.Text1.hWnd
    Case 8
        HoldCtrl False
        If frmShortcutOther.Text1.Text = "" And frmShortcutOther.clicks = 0 And tries < 3 Then
            tries = tries + 1
            stage = 5
            Exit Sub
        End If
        If frmShortcutOther.Text1.Text <> "ABC" Or frmShortcutOther.clicks <> 0 Then problems = problems & " other form: [" & frmShortcutOther.Text1.Text & "] clicks " & frmShortcutOther.clicks & ";"
        frmShortcutOther.Hide
        Clipboard.Clear
        If saved <> "" Then Clipboard.SetText saved
        If problems = "" Then Finish "ok" Else Finish "failed:" & problems
    End Select
End Sub

' Shows the result in the caption, which the UI script reads; with a
' command line (a VB6 build of the test) also writes it to a file.
Private Sub Finish(ByVal result As String)
    tmr.Enabled = False
    Caption = result
    If Command$ <> "" Then
        Dim f As Integer
        f = FreeFile
        Open App.Path & "\" & Command$ & ".txt" For Output As #f
        Print #f, result
        Close #f
    End If
End Sub
