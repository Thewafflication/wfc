Attribute VB_Name = "modFrame"
Option Explicit
' Frames without a border, the scale of what lies in a frame, and where the
' mouse is in a control, on a form that is scaled in pixels. The same program was
' compiled with Visual Basic 6.
Public Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Declare Function GetWindowRect Lib "user32" (ByVal h As Long, r As RECT) As Long
Private Declare Function MapWindowPoints Lib "user32" (ByVal from As Long, ByVal into As Long, r As RECT, ByVal count As Long) As Long
Private Declare Function GetWindow Lib "user32" (ByVal h As Long, ByVal how As Long) As Long
Private Declare Function IsWindowVisible Lib "user32" (ByVal h As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal h As Long, ByVal msg As Long, ByVal w As Long, ByVal l As Long) As Long
Private Declare Function GetDCEx Lib "user32" (ByVal h As Long, ByVal region As Long, ByVal flags As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal h As Long, ByVal dc As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal dc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal dc As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" (ByVal dc As Long, ByVal wide As Long, ByVal high As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal dc As Long, ByVal item As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal item As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal dc As Long) As Long
Private Declare Function BitBlt Lib "gdi32" (ByVal into As Long, ByVal x As Long, ByVal y As Long, ByVal wide As Long, ByVal high As Long, ByVal from As Long, ByVal fromX As Long, ByVal fromY As Long, ByVal how As Long) As Long
Private Declare Sub Sleep Lib "kernel32" (ByVal milliseconds As Long)
Private Const DCX_CACHE As Long = 2
Private copyDc As Long

Public Sub Note(ByVal text As String)
    Dim file As Integer, path As String
    path = Environ$("WFC_PROBE_LOG")
    If path = "" Then path = App.Path & "\gui-frame.txt"
    file = FreeFile
    Open path For Append As #file
    Print #file, text
    Close #file
End Sub

Public Sub Settle()
    Dim i As Integer
    For i = 1 To 20
        DoEvents
    Next
End Sub

' The left button at a point of the form, for the innermost window there.
Public Sub Press(ByVal label As String, ByVal h As Long, ByVal x As Long, ByVal y As Long)
    Dim r As RECT, at As Long, child As Long, p As RECT, where As Long
    Note "  " & label
    p.Left = x
    p.Top = y
    MapWindowPoints h, 0, p, 1
    at = h
    child = GetWindow(at, 5)
    Do While child <> 0
        GetWindowRect child, r
        If IsWindowVisible(child) <> 0 And p.Left >= r.Left And p.Left < r.Right And p.Top >= r.Top And p.Top < r.Bottom Then
            at = child
            child = GetWindow(at, 5)
        Else
            child = GetWindow(child, 2)
        End If
    Loop
    MapWindowPoints 0, at, p, 1
    where = p.Top * &H10000 Or (p.Left And &HFFFF&)
    SendMessage at, &H200, 0, where
    Settle
    SendMessage at, &H201, 1, where
    SendMessage at, &H202, 0, where
    Settle
End Sub

' A copy of what the form shows: reading the screen pixel by pixel is slow.
Public Sub Look(ByVal h As Long, ByVal wide As Long, ByVal high As Long)
    Dim dc As Long, bitmap As Long, tries As Long
    dc = GetDCEx(h, 0, DCX_CACHE)
    Do While GetPixel(dc, 0, 0) = -1 And tries < 100
        ReleaseDC h, dc
        DoEvents
        Sleep 10
        tries = tries + 1
        dc = GetDCEx(h, 0, DCX_CACHE)
    Loop
    If copyDc <> 0 Then DeleteDC copyDc
    copyDc = CreateCompatibleDC(dc)
    bitmap = CreateCompatibleBitmap(dc, wide, high)
    DeleteObject SelectObject(copyDc, bitmap)
    BitBlt copyDc, 0, 0, wide, high, dc, 0, 0, vbSrcCopy
    ReleaseDC h, dc
End Sub

' The colors along a line of that copy, each with how often it comes.
Public Sub Along(ByVal label As String, ByVal x As Long, ByVal y As Long, ByVal dx As Long, ByVal dy As Long, ByVal count As Long)
    Dim i As Long, color As Long, last As Long, times As Long, text As String
    For i = 0 To count - 1
        color = GetPixel(copyDc, x + i * dx, y + i * dy)
        If i > 0 And color <> last Then
            text = text & " " & Hex$(last) & "*" & times
            times = 0
        End If
        last = color
        times = times + 1
    Next
    Note "  " & label & ":" & text & " " & Hex$(last) & "*" & times
End Sub

Public Sub Main()
    frmFrame.Show
    Settle
    Note "--- lines"
    frmFrame.Lines
    Note "--- changed"
    frmFrame.Change 1, 0
    Settle
    frmFrame.Lines
    Note "--- changed back"
    frmFrame.Change 0, 1
    Settle
    frmFrame.Lines
    Note "--- places"
    frmFrame.Places
    Note "--- mouse"
    frmFrame.Presses
    Unload frmFrame
    Note "--- end"
End Sub
