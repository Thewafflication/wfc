VERSION 5.00
Begin VB.Form frmMenuText
   Caption         =   "running"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "frmMenuText"
   ScaleHeight     =   3000
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer tmr
      Interval        =   100
      Left            =   4200
      Top             =   2400
   End
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuOpen
         Caption         =   "&Open..."
         Shortcut        =   ^O
      End
      Begin VB.Menu mnuHelp
         Caption         =   "&Help"
         Shortcut        =   {F1}
      End
      Begin VB.Menu mnuWhat
         Caption         =   "&What"
         Shortcut        =   +{F1}
      End
      Begin VB.Menu mnuRun
         Caption         =   "&Run"
         Shortcut        =   +^{F8}
      End
      Begin VB.Menu mnuCopy
         Caption         =   "&Copy"
         Shortcut        =   ^{INSERT}
      End
      Begin VB.Menu mnuPaste
         Caption         =   "&Paste"
         Shortcut        =   +{INSERT}
      End
      Begin VB.Menu mnuDelete
         Caption         =   "&Delete"
         Shortcut        =   {DEL}
      End
      Begin VB.Menu mnuUndo
         Caption         =   "&Undo"
         Shortcut        =   %{BKSP}
      End
      Begin VB.Menu mnuPlain
         Caption         =   "P&lain"
      End
   End
End
Attribute VB_Name = "frmMenuText"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Declare Function GetMenu Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function GetSubMenu Lib "user32" (ByVal hMenu As Long, ByVal nPos As Long) As Long
Private Declare Function GetMenuString Lib "user32" Alias "GetMenuStringA" (ByVal hMenu As Long, ByVal wIDItem As Long, ByVal lpString As String, ByVal nMaxCount As Long, ByVal wFlag As Long) As Long

' A menu item shows its Shortcut at the right, after a tab, with the names
' VB6 gives the keys (measured with a VB6 build of a form with these menus);
' the Caption property is without it, and a change of the caption keeps it.
Private problems As String

Private Function ItemText(ByVal position As Long) As String
    Dim buffer As String, length As Long
    buffer = String$(100, 0)
    length = GetMenuString(GetSubMenu(GetMenu(hWnd), 0), position, buffer, 100, &H400)
    ItemText = Left$(buffer, length)
End Function

Private Sub Expect(ByVal position As Long, ByVal wanted As String)
    If ItemText(position) <> wanted Then problems = problems & " " & position & " [" & ItemText(position) & "];"
End Sub

Private Sub tmr_Timer()
    tmr.Enabled = False
    Expect 0, "&Open..." & vbTab & "Ctrl+O"
    Expect 1, "&Help" & vbTab & "F1"
    Expect 2, "&What" & vbTab & "Shift+F1"
    Expect 3, "&Run" & vbTab & "Shift+Ctrl+F8"
    Expect 4, "&Copy" & vbTab & "Ctrl+Ins"
    Expect 5, "&Paste" & vbTab & "Shift+Ins"
    Expect 6, "&Delete" & vbTab & "Del"
    Expect 7, "&Undo" & vbTab & "Alt+Bksp"
    Expect 8, "P&lain"
    If mnuOpen.Caption <> "&Open..." Then problems = problems & " caption [" & mnuOpen.Caption & "];"
    mnuOpen.Caption = "&New"
    mnuHelp.Visible = False
    mnuWhat.Checked = True
    Expect 0, "&New" & vbTab & "Ctrl+O"
    Expect 1, "&What" & vbTab & "Shift+F1"
    If mnuOpen.Caption <> "&New" Then problems = problems & " new caption [" & mnuOpen.Caption & "];"
    If problems = "" Then Caption = "ok" Else Caption = "failed:" & problems
End Sub
