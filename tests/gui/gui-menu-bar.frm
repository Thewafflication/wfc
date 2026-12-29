VERSION 5.00
Begin VB.Form frmBar
   Caption         =   "running"
   ClientHeight    =   3000
   ClientLeft      =   3000
   ClientTop       =   3000
   ClientWidth     =   6000
   LinkTopic       =   "frmBar"
   ScaleHeight     =   3000
   ScaleWidth      =   6000
   Begin VB.CommandButton cmdModal
      Caption         =   "Modal"
      Height          =   375
      Left            =   120
      TabIndex        =   0
      Top             =   600
      Width           =   1215
   End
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
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuOpen
         Caption         =   "&Open..."
         Shortcut        =   ^O
      End
      Begin VB.Menu mnuOff
         Caption         =   "O&ff"
      End
      Begin VB.Menu mnuMore
         Caption         =   "&More"
         Begin VB.Menu mnuInner
            Caption         =   "&Inner"
            Index           =   0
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
   Begin VB.Menu mnuDead
      Caption         =   "&Dead"
      Enabled         =   0   'False
      Begin VB.Menu mnuAlive
         Caption         =   "Alive"
      End
   End
   Begin VB.Menu mnuEdit
      Caption         =   "&Edit"
      Begin VB.Menu mnuCut
         Caption         =   "Cu&t"
      End
      Begin VB.Menu mnuRecent
         Caption         =   "Recent"
         Index           =   0
         Visible         =   0   'False
      End
      Begin VB.Menu mnuCopy
         Caption         =   "&Copy"
      End
   End
   Begin VB.Menu mnuTrap
      Caption         =   "&Trap"
      Begin VB.Menu mnuIn
         Caption         =   "In"
      End
   End
   Begin VB.Menu mnuBare
      Caption         =   "&Bare"
   End
End
Attribute VB_Name = "frmBar"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' The menus of a menu bar as they open; what is expected was measured with a
' VB6 build of this program (modBar opens, reads and uses them).
Private problems As String, checks As Long
Private job As String
Private times As Long

Private Function Wanted() As String
    Dim s As String
    s = s & "submenu: File;388,0,0,0,0,0;[&Open...<tab>Ctrl+O:0,O&ff:3,&More:210,E&xit!:8];More;[In!:0,&Inner:0];Inner 0;|"
    s = s & "load: File;388,0,0,0,0,0;More;load 388;[In!:0,&Inner:0];|"
    s = s & "hide: File;388,0,0,0,0,0;More;hide 388;[In!:0,&Inner:0];|"
    s = s & "show: File;388,0,0,0,0,0;More;show 0;[In!:0,&Inner:0];|"
    s = s & "unload: File;388,0,0,0,0,0;More;unload 361;[In!:0,&Inner:0];|"
    s = s & "inside a call: File;388,0,0,0,0,0;|"
    s = s & "next title: File;388,0,0,0,0,0;none;Edit;[Cu&t:0,&Copy:0];|"
    s = s & "disabled: |"
    s = s & "no items: Bare;|"
    s = s & "timer: Edit;Timer;0;[Cu&t:8,Copy!:0];Copy;[&File:410,&Dead:113,Edit!:210,&Trap:110,&Bare:0]|"
    s = s & "item: Edit;item;[Cu&t:8];[&File:410,&Dead:113,Edit!:110,&Trap:110,&Bare:0]|"
    s = s & "item: Edit;item;[Cu&t:8,Copy!:0];[&File:410,&Dead:113,Edit!:210,&Trap:110,&Bare:0]|"
    s = s & "other: Edit;other;[Cu&t:8,Copy!:0];[&File:310,&Dead:113,Edit!:210,&Trap:110,&Bare:0]|"
    s = s & "other: Edit;other;[Cu&t:8,Copy!:0];[&File:410,&Dead:113,Edit!:210,&Trap:110,&Bare:0]|"
    s = s & "title: Edit;title;[Cu&t:8,Copy!:0];[&File:410,&Dead:113,Edit!:210,&Bare:0]|"
    s = s & "title: Edit;title;[Cu&t:8,Copy!:0];[&File:410,&Dead:113,Edit!:210,&Trap:110,&Bare:0]|"
    s = s & "loaded: FalseTrueTrueTrueIn!False|"
    s = s & "PopupMenu meanwhile: Edit;Popup 0;|"
    s = s & "disables itself: Trap;[In:0];In;[&File:410,&Dead:113,Edit!:310,&Trap:113,&Bare:0]|"
    s = s & "called: File;0,0,0,0,0,0;|"
    s = s & "PopupMenu: File;388,0,0,0,0,0;More;popup 0;[In!:8,&Inner:0,In!:8];Inner 0;|"
    Wanted = s
End Function

Private Sub Check(ByVal title As String)
    Dim got As String
    got = title & ": " & Trace
    If got <> Split(Wanted, "|")(checks) Then problems = problems & vbCrLf & got
    checks = checks + 1
End Sub

Private Sub tmr_Timer()
    Dim part As Variant
    tmr.Enabled = False
    StartDrive

    OpenMenu Me.hWnd, "f", "?DDR?E"
    Check "submenu"

    For Each part In Array("load", "hide", "show", "unload")
        job = part
        OpenMenu Me.hWnd, "f", "DDR?XX"
        Check job
    Next
    job = ""
    mnuGone.Visible = False
    OpenMenu Me.hWnd, "f", "X", True
    Check "inside a call"

    OpenMenu Me.hWnd, "f", "R?R?X"
    Check "next title"

    OpenMenu Me.hWnd, "d", "?X"
    Check "disabled"

    OpenMenu Me.hWnd, "b", "?X"
    Check "no items"

    ' Timers run while a menu is open; what they change shows in it.
    job = "change": times = 0
    tmrOther.Enabled = True
    OpenMenu Me.hWnd, "e", ".....?DDDE"
    tmrOther.Enabled = False
    Trace = Trace & Bar(Me.hWnd)
    Check "timer"

    ' So do items and titles that are shown or hidden.
    For Each part In Array("item", "item", "other", "other", "title", "title")
        job = part
        tmrOther.Enabled = True
        OpenMenu Me.hWnd, "e", ".....?X"
        tmrOther.Enabled = False
        Trace = Trace & Bar(Me.hWnd)
        Check job
    Next

    Trace = ""
    Load mnuRecent(1)
    Trace = Trace & mnuRecent(1).Visible
    mnuRecent(0).Visible = True
    Load mnuRecent(2)
    Trace = Trace & mnuRecent(2).Visible
    mnuRecent(0).Visible = False
    mnuInner(0).Checked = True
    Load mnuInner(3)
    Trace = Trace & mnuInner(3).Visible & mnuInner(3).Checked & mnuInner(3).Caption
    mnuInner(0).Visible = False
    Load mnuInner(4)
    Trace = Trace & mnuInner(4).Visible
    Check "loaded"

    job = "popup"
    tmrOther.Enabled = True
    OpenMenu Me.hWnd, "e", ".....X"
    tmrOther.Enabled = False
    Check "PopupMenu meanwhile"

    ' A Click that disables its own title.
    OpenMenu Me.hWnd, "t", "?DE"
    Trace = Trace & Bar(Me.hWnd)
    Check "disables itself"

    ' Called by the program, a Click may do so.
    Trace = ""
    mnuFile_Click
    Check "called"
    Trace = ""
    mnuGone.Visible = False
    OpenPopup Me, mnuFile, "DDDR?E"
    Check "PopupMenu"

    EndDrive
    If problems = "" Then Caption = "ok" Else Caption = "failed:" & problems
End Sub

Private Sub cmdModal_Click()
    frmModal.Show vbModal
End Sub

Private Sub tmrOther_Timer()
    times = times + 1
    Select Case job
    Case "change"
        If Not IsOpen() Then Exit Sub
        tmrOther.Enabled = False
        Trace = Trace & "Timer;"
        mnuCut.Checked = True
        mnuCopy.Caption = "Copy!"
        mnuEdit.Caption = "Edit!"
        On Error Resume Next
        mnuAlive.Visible = True
        Trace = Trace & Err.Number & ";"
    Case "item", "other", "title"
        If Not IsOpen() Then Exit Sub
        tmrOther.Enabled = False
        If job = "item" Then mnuCopy.Visible = Not mnuCopy.Visible
        If job = "other" Then mnuOff.Visible = Not mnuOff.Visible
        If job = "title" Then mnuTrap.Visible = Not mnuTrap.Visible
        Trace = Trace & job & ";"
    Case "popup"
        If Not IsOpen() Then Exit Sub
        tmrOther.Enabled = False
        On Error Resume Next
        PopupMenu mnuFile, 0, 300, 600
        Trace = Trace & "Popup " & Err.Number & ";"
    End Select
End Sub

Private Sub mnuFile_Click()
    Trace = Trace & "File;"
    mnuExit.Caption = "E&xit!"
    mnuExit.Checked = True
    mnuOff.Enabled = False
    ' An item of the menu that opens cannot be shown or hidden.
    On Error Resume Next
    mnuGone.Visible = True
    Trace = Trace & Err.Number: Err.Clear
    mnuExit.Visible = True
    Trace = Trace & "," & Err.Number: Err.Clear
    mnuInner(0).Visible = True
    Trace = Trace & "," & Err.Number: Err.Clear
    mnuFile.Visible = True
    Trace = Trace & "," & Err.Number: Err.Clear
    mnuCopy.Visible = False
    Trace = Trace & "," & Err.Number: Err.Clear
    mnuCopy.Visible = True
    If mnuInner.Count = 1 Then Load mnuInner(1)
    Trace = Trace & "," & Err.Number & ";": Err.Clear
End Sub
Private Sub mnuMore_Click()
    Trace = Trace & "More;"
    mnuInner(0).Caption = "In!"
    On Error Resume Next
    Select Case job
    Case "load": Load mnuInner(2)
    Case "unload": Unload mnuInner(1)
    Case "hide": mnuInner(1).Visible = False
    Case "show": mnuInner(1).Visible = True
    End Select
    If job <> "" Then Trace = Trace & job & " " & Err.Number & ";": Err.Clear
End Sub
Private Sub mnuInner_Click(Index As Integer)
    Trace = Trace & "Inner " & Index & ";"
End Sub
Private Sub mnuDead_Click()
    Trace = Trace & "Dead;"
End Sub
Private Sub mnuEdit_Click()
    Trace = Trace & "Edit;"
End Sub
Private Sub mnuCut_Click()
    Trace = Trace & "Cut;"
End Sub
Private Sub mnuCopy_Click()
    Trace = Trace & "Copy;"
End Sub
Private Sub mnuTrap_Click()
    Trace = Trace & "Trap;"
    mnuTrap.Enabled = False
End Sub
Private Sub mnuIn_Click()
    Trace = Trace & "In;"
End Sub
Private Sub mnuBare_Click()
    Trace = Trace & "Bare;"
End Sub
