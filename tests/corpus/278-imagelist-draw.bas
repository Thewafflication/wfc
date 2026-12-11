Attribute VB_Name = "Module1"
Option Explicit

' ListImage.Draw, ImageList.Overlay and ListImage.ExtractIcon, pixel by
' pixel. The expected output is what MSCOMCTL.OCX drew.

Private Declare Function CreateDCA Lib "gdi32" (ByVal d As String, _
    ByVal n As Long, ByVal o As Long, ByVal i As Long) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal h As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" (ByVal h As Long, _
    ByVal w As Long, ByVal x As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal h As Long, _
    ByVal o As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal h As Long, _
    ByVal x As Long, ByVal y As Long) As Long
Private Declare Function SetPixel Lib "gdi32" (ByVal h As Long, _
    ByVal x As Long, ByVal y As Long, ByVal c As Long) As Long
Private Declare Function GetSysColor Lib "user32" (ByVal i As Long) As Long

Dim dc As Long

Private Sub Clean()
    Dim x As Long, y As Long
    For y = 0 To 9
        For x = 0 To 9
            SetPixel dc, x, y, vbGreen
        Next
    Next
End Sub

Private Sub Dump(ByVal title As String)
    Dim x As Long, y As Long, s As String
    Print title
    For y = 0 To 9
        s = ""
        For x = 0 To 9
            Select Case GetPixel(dc, x, y)
            Case vbGreen: s = s & "."
            Case vbRed: s = s & "r"
            Case vbBlue: s = s & "b"
            Case vbWhite: s = s & "w"
            Case vbMagenta: s = s & "m"
            Case GetSysColor(13): s = s & "h"
            Case Else: s = s & "?"
            End Select
        Next
        Print s
    Next
    Clean
End Sub

Private Sub Show1(ByVal title As String, p As Object)
    Print title; p.Type; p.Width; p.Height
    p.Render dc, 0, 0, 8, 8, 0, p.Height, p.Width, -p.Height, ByVal 0&
    Dump title
End Sub

Sub Main()
    Dim screenDc As Long, i As Long
    screenDc = CreateDCA("DISPLAY", 0, 0, 0)
    dc = CreateCompatibleDC(screenDc)
    SelectObject dc, CreateCompatibleBitmap(screenDc, 10, 10)
    Clean
    Load Form1
    With Form1.Images1
        .ListImages.Add , "a", LoadPicture(App.Path & "\278-imagelist-draw-a.bmp")
        .ListImages.Add , "b", LoadPicture(App.Path & "\278-imagelist-draw-b.bmp")
        Print .ImageWidth; .ImageHeight; .UseMaskColor
        Show1 "a over b", .Overlay("b", "a")
        Show1 "b over a", .Overlay("a", 2)
        .ListImages("a").Draw dc
        Dump "draw"
        For i = 0 To 3
            .ListImages("a").Draw dc, 0, 0, i
            Dump "style" & i
        Next
        .ListImages("a").Draw dc, 30, 15, imlTransparent
        Dump "at 2, 1"
        Show1 "icon", .ListImages("a").ExtractIcon
        On Error Resume Next
        .ListImages("a").Draw dc, 0, 0, 4
        Print Err.Number; Err.Description
    End With
    Unload Form1
End Sub
