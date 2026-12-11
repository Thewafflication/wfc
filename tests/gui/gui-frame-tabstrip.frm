VERSION 5.00
Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0"; "MSCOMCTL.OCX"
Begin VB.Form Form1
   Caption         =   "Pages"
   ClientHeight    =   4000
   ClientWidth     =   6000
   Begin VB.Frame Page2
      BorderStyle     =   0  'None
      Height          =   2700
      Left            =   300
      Top             =   750
      Visible         =   0   'False
      Width           =   5400
   End
   Begin VB.Frame Page1
      BackColor       =   &H00C08040&
      BorderStyle     =   0  'None
      Height          =   2700
      Left            =   300
      Top             =   750
      Visible         =   0   'False
      Width           =   5400
      Begin VB.Label Label1
         Caption         =   "Label"
         Height          =   300
         Left            =   150
         Top             =   150
         Width           =   1500
      End
   End
   Begin MSComctlLib.TabStrip Tabs
      Height          =   3600
      Left            =   150
      Top             =   150
      Width           =   5700
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' Pages made of frames in front of a TabStrip: a frame shown during Form_Load
' paints its BackColor at once, and ZOrder decides which of the overlapping
' windows is in front (REQ-0111).
Private Type POINTAPI
    X As Long
    Y As Long
End Type
Private Declare Function GetDC Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function ReleaseDC Lib "user32" _
    (ByVal hWnd As Long, ByVal hDC As Long) As Long
Private Declare Function GetPixel Lib "gdi32" _
    (ByVal hDC As Long, ByVal X As Long, ByVal Y As Long) As Long
Private Declare Function GetSysColor Lib "user32" _
    (ByVal nIndex As Long) As Long
Private Declare Function GetWindow Lib "user32" _
    (ByVal hWnd As Long, ByVal wCmd As Long) As Long
Private Const GW_CHILD = 5
Private Const COLOR_BTNFACE = 15
Private activated As Boolean

' The color a window shows at a place, or "covered" where another window is
' in front of it.
Private Function Shown(ByVal hWnd As Long, ByVal X As Long, _
                       ByVal Y As Long) As String
    Dim dc As Long, color As Long
    DoEvents
    dc = GetDC(hWnd)
    color = GetPixel(dc, X \ Screen.TwipsPerPixelX, Y \ Screen.TwipsPerPixelY)
    ReleaseDC hWnd, dc
    Select Case color
    Case -1: Shown = "covered"
    Case GetSysColor(COLOR_BTNFACE): Shown = "face"
    Case &HC08040: Shown = "page"
    Case Else: Shown = Hex$(color)
    End Select
End Function
Private Sub Look(ByVal when As String)
    Debug.Print when; " page1 "; Shown(Page1.hWnd, 3000, 1500); _
        " page2 "; Shown(Page2.hWnd, 3000, 1500); _
        " label "; Shown(GetWindow(Page1.hWnd, GW_CHILD), 1200, 150); _
        " tabs "; Shown(Tabs.hWnd, 3000, 2000)
End Sub
Private Sub Form_Load()
    Tabs.Tabs.Clear
    Tabs.Tabs.Add , "a", "First"
    Tabs.Tabs.Add , "b", "Second"
    Page1.ZOrder 0
    Page2.ZOrder 0
    Page1.Visible = True
End Sub
Private Sub Form_Activate()
    If activated Then Exit Sub
    activated = True
    Look "shown"
    Page1.Visible = False
    Page1.Visible = True
    Look "again"
    Page2.Visible = True
    Look "both"
    Page1.ZOrder 0
    Look "page1-front"
    Page1.ZOrder 1
    Look "page1-back"
    Tabs.ZOrder 0
    Look "tabs-front"
    Tabs.ZOrder 1
    Look "tabs-back"
    Page1.ZOrder 0
    Look "page1-front"
    Unload Me
End Sub
