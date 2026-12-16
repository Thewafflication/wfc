VERSION 5.00
Begin VB.Form frmComboDrop
   Caption         =   "running"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "frmComboDrop"
   ScaleHeight     =   3000
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.ComboBox Combo1
      Height          =   315
      Left            =   120
      Style           =   2  'Dropdown List
      TabIndex        =   0
      Top             =   120
      Width           =   2000
   End
   Begin VB.ComboBox Combo2
      Height          =   315
      Left            =   120
      Style           =   2  'Dropdown List
      TabIndex        =   1
      Top             =   600
      Width           =   2000
   End
   Begin VB.ComboBox Combo3
      Height          =   5000
      Left            =   120
      Style           =   2  'Dropdown List
      TabIndex        =   2
      Top             =   1080
      Width           =   2000
   End
   Begin VB.Timer tmr
      Interval        =   300
      Left            =   4200
      Top             =   2400
   End
End
Attribute VB_Name = "frmComboDrop"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' A drop-down combo box opens a list of at least eight rows (fewer when it
' has fewer items, more when its Height leaves room), whatever its Height:
' VB6 draws Combo1 (Height 315, 20 items) 8 rows, Combo2 (315, 3 items)
' 3 rows and Combo3 (Height 5000, 20 items) 20 rows.
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function FindWindowEx Lib "user32" Alias "FindWindowExA" (ByVal hWndParent As Long, ByVal hWndChildAfter As Long, ByVal lpszClass As String, ByVal lpszWindow As String) As Long
Private Declare Function IsWindowVisible Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function GetClientRect Lib "user32" (ByVal hWnd As Long, lpRect As Any) As Long
Private Declare Function GetWindowThreadProcessId Lib "user32" (ByVal hWnd As Long, lpdwProcessId As Long) As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long
Private stage As Long
Private problems As String
Private tries As Long

' Rows the open list of this program shows in full, -1 for no open list.
Private Function OpenRows() As Long
    Dim h As Long, process As Long, area(3) As Long, item As Long
    OpenRows = -1
    Do
        h = FindWindowEx(0, h, "ComboLBox", vbNullString)
        If h = 0 Then Exit Function
        GetWindowThreadProcessId h, process
        If process = GetCurrentProcessId() And IsWindowVisible(h) <> 0 Then
            GetClientRect h, area(0)
            item = SendMessage(h, &H1A1, 0, 0)
            If item > 0 Then OpenRows = area(3) \ item
            Exit Function
        End If
    Loop
End Function

' Checks the open list of c and closes it. A list closes by itself when another
' program is activated: then it is opened again, ten times at most, and the
' result is False.
Private Function Check(c As ComboBox, ByVal wanted As Long) As Boolean
    Dim rows As Long
    rows = OpenRows()
    If rows = -1 And tries < 10 Then
        tries = tries + 1
        SendMessage c.hWnd, &H14F, 0, 0
        SendMessage c.hWnd, &H14F, 1, 0
        Exit Function
    End If
    SendMessage c.hWnd, &H14F, 0, 0
    If rows <> wanted Then problems = problems & " " & c.Name & " " & rows & " rows, not " & wanted & ";"
    tries = 0
    Check = True
End Function

Private Sub Form_Load()
    Dim k As Long
    For k = 1 To 20
        Combo1.AddItem "Item " & k
        Combo3.AddItem "Item " & k
    Next
    Combo2.AddItem "First"
    Combo2.AddItem "Second"
    Combo2.AddItem "Third"
    Combo1.ListIndex = 0
    Combo2.ListIndex = 0
    Combo3.ListIndex = 0
End Sub

Private Sub tmr_Timer()
    Select Case stage
    Case 0
        SendMessage Combo1.hWnd, &H14F, 1, 0
    Case 1
        If Not Check(Combo1, 8) Then Exit Sub
        SendMessage Combo2.hWnd, &H14F, 1, 0
    Case 2
        If Not Check(Combo2, 3) Then Exit Sub
        SendMessage Combo3.hWnd, &H14F, 1, 0
    Case 3
        If Not Check(Combo3, 20) Then Exit Sub
        If problems = "" Then Finish "ok" Else Finish "failed:" & problems
    End Select
    stage = stage + 1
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
