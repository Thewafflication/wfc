VERSION 5.00
Begin VB.Form frmFormIcon
   Caption         =   "running"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   Icon            =   "gui-form-icon.frx":0000
   LinkTopic       =   "frmFormIcon"
   ScaleHeight     =   3000
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin VB.Timer tmr
      Interval        =   300
      Left            =   4200
      Top             =   2400
   End
End
Attribute VB_Name = "frmFormIcon"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' The form's Icon (the .frx holds a blue square with a white E) is the
' window's large icon, as VB6 sets it: the title bar shows it.
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetDC Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal hWnd As Long, ByVal hdc As Long) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" (ByVal hdc As Long, ByVal nWidth As Long, ByVal nHeight As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal hdc As Long, ByVal hObject As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function PatBlt Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long, ByVal nWidth As Long, ByVal nHeight As Long, ByVal dwRop As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function DrawIconEx Lib "user32" (ByVal hdc As Long, ByVal xLeft As Long, ByVal yTop As Long, ByVal hIcon As Long, ByVal cxWidth As Long, ByVal cyWidth As Long, ByVal istepIfAniCur As Long, ByVal hbrFlickerFreeDraw As Long, ByVal diFlags As Long) As Long

' What an icon looks like: "blue E", "none" or its two sample colors.
Private Function Look(ByVal hIcon As Long) As String
    Dim screen As Long, dc As Long, bmp As Long, old As Long
    Dim corner As Long, stroke As Long
    If hIcon = 0 Then Look = "none": Exit Function
    screen = GetDC(0)
    dc = CreateCompatibleDC(screen)
    bmp = CreateCompatibleBitmap(screen, 32, 32)
    old = SelectObject(dc, bmp)
    PatBlt dc, 0, 0, 32, 32, &HFF0062
    DrawIconEx dc, 0, 0, hIcon, 32, 32, 0, 0, 3
    corner = GetPixel(dc, 1, 1)
    stroke = GetPixel(dc, 5, 5)
    SelectObject dc, old
    DeleteObject bmp
    DeleteDC dc
    ReleaseDC 0, screen
    If corner = &HFF0000 And stroke = &HFFFFFF Then
        Look = "blue E"
    Else
        Look = Hex$(corner) & "/" & Hex$(stroke)
    End If
End Function

Private Sub tmr_Timer()
    Dim big As String
    big = Look(SendMessage(hWnd, &H7F, 1, 0))
    If big = "blue E" Then
        Finish "ok"
    Else
        Finish "large icon: " & big
    End If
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
