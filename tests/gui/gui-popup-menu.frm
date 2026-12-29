VERSION 5.00
Begin VB.Form frmPopup
   Caption         =   "running"
   ClientHeight    =   3000
   ClientLeft      =   3000
   ClientTop       =   3000
   ClientWidth     =   6000
   LinkTopic       =   "frmPopup"
   ScaleHeight     =   3000
   ScaleWidth      =   6000
   Begin VB.Timer tmrOther
      Enabled         =   0   'False
      Interval        =   40
      Left            =   600
      Top             =   0
   End
   Begin VB.Timer tmr
      Interval        =   100
      Left            =   0
      Top             =   0
   End
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuOpen
         Caption         =   "&Open..."
         Shortcut        =   ^O
      End
      Begin VB.Menu mnuOff
         Caption         =   "O&ff"
         Enabled         =   0   'False
      End
      Begin VB.Menu mnuLine
         Caption         =   "-"
      End
      Begin VB.Menu mnuMore
         Caption         =   "&More"
         Begin VB.Menu mnuInner
            Caption         =   "&Inner"
            Index           =   0
         End
         Begin VB.Menu mnuInner
            Caption         =   "&Second"
            Checked         =   -1  'True
            Index           =   1
         End
      End
      Begin VB.Menu mnuGone
         Caption         =   "Gone"
         Visible         =   0   'False
      End
      Begin VB.Menu mnuExit
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu mnuPop
      Caption         =   "Pop"
      Visible         =   0   'False
      Begin VB.Menu mnuRun
         Caption         =   "&Run"
         Shortcut        =   +^{F8}
      End
      Begin VB.Menu mnuNest
         Caption         =   "&Nest"
      End
   End
   Begin VB.Menu mnuDead
      Caption         =   "Dead"
      Enabled         =   0   'False
      Begin VB.Menu mnuAlive
         Caption         =   "Alive"
      End
   End
   Begin VB.Menu mnuBare
      Caption         =   "Bare"
   End
End
Attribute VB_Name = "frmPopup"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' PopupMenu in a real window; what is expected was measured with a VB6 build
' of the same calls. The menus are read and used by an API timer
' (modPopup), which runs while a menu is open.
Private problems As String
Private title As String

Private Sub Begin(ByVal name As String, ByVal keys As String)
    title = name
    Trace = ""
    Plan keys
End Sub

Private Sub Check(ByVal wanted As String)
    Dim got As String
    got = Trace & "back " & Err.Number
    Err.Clear
    EndPlan
    If got <> wanted Then problems = problems & vbCrLf & title & ": [" & got & "] not [" & wanted & "];"
End Sub

Private Sub tmr_Timer()
    Const FileItems = "&Open...<tab>Ctrl+O:0,O&ff:3,:803,&More:210,E&xit!:8;"
    Const PopItems = "&Run<tab>Shift+Ctrl+F8:0,&Nest:0;"
    Dim nothingAtAll As Object
    tmr.Enabled = False
    StartDrive Me.hWnd
    On Error Resume Next

    Begin "choose", "DE"
    PopupMenu mnuPop, 0, 300, 600
    Check "Pop;at 20,40 default -1;" & PopItems & "Run;back 0"

    Begin "escape", "X"
    PopupMenu Menu:=mnuPop, Y:=600, X:=1500, DefaultMenu:=mnuNest
    Check "Pop;at 100,40 default 1;" & PopItems & "back 0"

    Begin "submenu", "DDDRDE"
    PopupMenu mnuFile, vbPopupMenuRightButton, 300, 600
    Check "File;at 20,40 default -1;" & FileItems & "More;In!:80,&Second:8;Inner 1;back 0"

    Begin "right", "X"
    PopupMenu mnuFile, vbPopupMenuRightAlign, 4500, 600, mnuOpen
    Check "File;to 300,40 default 0;" & FileItems & "back 0"

    Begin "scale", "X"
    ScaleLeft = 10: ScaleTop = 20: ScaleWidth = 100: ScaleHeight = 50
    PopupMenu mnuPop, 0, 15, 30
    ScaleMode = vbTwips
    Check "Pop;at 20,40 default -1;" & PopItems & "back 0"

    Begin "submenu itself", "DE"
    PopupMenu mnuMore, 0, 300, 600
    Check "More;at 20,40 default -1;In!:0,&Second:8;Inner 0;back 0"

    Begin "disabled", "DE"
    PopupMenu mnuDead, , 300, 600
    Check "at 20,40 default -1;Alive:0;Alive;back 0"

    ' Another menu while one is up, or while its item's Click runs: nothing.
    Begin "nested", "DDE"
    PopupMenu mnuPop, 0, 300, 600
    Check "Pop;at 20,40 default -1;" & PopItems & "Nest 0;back 0"

    ' A Timer runs while the menu is open.
    Begin "timer", "...X"
    tmrOther.Enabled = True
    PopupMenu mnuPop, 0, 300, 600
    tmrOther.Enabled = False
    Trace = Replace(Trace, "Timer open;", "", , 1)
    If InStr(Trace, "Timer") > 0 Or Len(Trace) = 0 Then problems = problems & " timer [" & Trace & "];"
    Check "Pop;at 20,40 default -1;" & PopItems & "back 0"

    Begin "no items", "X"
    PopupMenu mnuBare, 0, 300, 600
    Check "back 428"
    Begin "an item", "X"
    PopupMenu mnuRun, 0, 300, 600
    Check "back 428"
    Begin "nothing", "X"
    PopupMenu nothingAtAll, 0, 300, 600
    Check "back 427"
    Begin "default elsewhere", "X"
    PopupMenu mnuFile, 0, 300, 600, mnuRun
    Check "back 490"
    Begin "default submenu", "X"
    PopupMenu mnuFile, 0, 300, 600, mnuMore
    Check "back 490"
    Begin "default hidden", "X"
    PopupMenu mnuFile, 0, 300, 600, mnuGone
    Check "back 490"
    Begin "flags", "X"
    PopupMenu mnuFile, "x", 300, 600
    Check "back 13"

    EndDrive
    If problems = "" Then Caption = "ok" Else Caption = "failed:" & problems
End Sub

Private Sub tmrOther_Timer()
    tmrOther.Enabled = False
    If IsOpen() Then Trace = Trace & "Timer open;" Else Trace = Trace & "Timer closed;"
End Sub

Private Sub mnuFile_Click()
    Trace = Trace & "File;"
    mnuExit.Caption = "E&xit!"
    mnuExit.Checked = True
End Sub
Private Sub mnuMore_Click()
    Trace = Trace & "More;"
    mnuInner(0).Caption = "In!"
End Sub
Private Sub mnuInner_Click(Index As Integer)
    Trace = Trace & "Inner " & Index & ";"
End Sub
Private Sub mnuPop_Click()
    Trace = Trace & "Pop;"
End Sub
Private Sub mnuRun_Click()
    Trace = Trace & "Run;"
End Sub
Private Sub mnuNest_Click()
    On Error Resume Next
    PopupMenu mnuFile, 0, 300, 600
    Trace = Trace & "Nest " & Err.Number & ";"
End Sub
Private Sub mnuDead_Click()
    Trace = Trace & "Dead;"
End Sub
Private Sub mnuAlive_Click()
    Trace = Trace & "Alive;"
End Sub
