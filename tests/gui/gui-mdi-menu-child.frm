VERSION 5.00
Begin VB.Form frmChild
   Caption         =   "one"
   ClientHeight    =   1500
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   3000
   LinkTopic       =   "frmChild"
   MDIChild        =   -1  'True
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.Timer tmrOther
      Enabled         =   0   'False
      Interval        =   20
      Left            =   600
      Top             =   0
   End
   Begin VB.Timer tmr
      Interval        =   100
      Left            =   0
      Top             =   0
   End
   Begin VB.Menu mnuWindow
      Caption         =   "&Window"
      WindowList      =   -1  'True
      Begin VB.Menu mnuTile
         Caption         =   "&Tile"
      End
   End
   Begin VB.Menu mnuHelp
      Caption         =   "&Help"
      Begin VB.Menu mnuAbout
         Caption         =   "&About"
      End
   End
End
Attribute VB_Name = "frmChild"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' The menus of an MDI child on the bar of its MDI form, as they open; what is
' expected was measured with a VB6 build of this program.
Private problems As String, checks As Long

Private Function Wanted() As String
    Dim s As String
    s = s & "window list: Window;[Tile!:0,:803,&1 one:8];|"
    s = s & "next title: Window;Help;[About!:0];About;|"
    s = s & "timer: Window;Timer;[Tile!:8,:803,&1 two:8];|"
    s = s & "maximized: Window;[Tile!:8,:803,&1 two:8];[:914,&Window:310,&Help:110,:104,:104,:104]|"
    s = s & "its own: Main;[New!:0];New;|"
    Wanted = s
End Function

Private Sub Check(ByVal title As String)
    Dim got As String
    got = title & ": " & Trace
    If got <> Split(Wanted, "|")(checks) Then problems = problems & vbCrLf & got
    checks = checks + 1
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    StartDrive

    OpenMenu mdiMain.hWnd, "w", "?DE"
    Check "window list"

    OpenMenu mdiMain.hWnd, "w", "R?DE"
    Check "next title"

    tmrOther.Enabled = True
    OpenMenu mdiMain.hWnd, "w", ".....?X"
    tmrOther.Enabled = False
    Check "timer"

    WindowState = vbMaximized
    OpenMenu mdiMain.hWnd, "w", "?DE"
    Trace = Trace & Bar(mdiMain.hWnd)
    Check "maximized"
    WindowState = vbNormal

    Hide
    OpenMenu mdiMain.hWnd, "m", "?DE"
    Check "its own"

    EndDrive
    If problems = "" Then mdiMain.Caption = "ok" Else mdiMain.Caption = "failed:" & problems
End Sub

Private Sub tmrOther_Timer()
    If Not IsOpen() Then Exit Sub
    tmrOther.Enabled = False
    Trace = Trace & "Timer;"
    Caption = "two"
    mnuTile.Checked = True
End Sub

Private Sub mnuWindow_Click()
    Trace = Trace & "Window;"
    mnuTile.Caption = "Tile!"
End Sub
Private Sub mnuTile_Click()
    Trace = Trace & "Tile;"
End Sub
Private Sub mnuHelp_Click()
    Trace = Trace & "Help;"
    mnuAbout.Caption = "About!"
End Sub
Private Sub mnuAbout_Click()
    Trace = Trace & "About;"
End Sub
