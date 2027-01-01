Attribute VB_Name = "modBorder"
Option Explicit
' The edges of controls with a BorderStyle, as the designer sets them and after
' a change: window styles, client sizes and where a text box puts its text. The
' same program was compiled with Visual Basic 6.
Public Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Declare Function GetClientRect Lib "user32" (ByVal h As Long, r As RECT) As Long
Private Declare Function GetWindowRect Lib "user32" (ByVal h As Long, r As RECT) As Long
Private Declare Function GetWindowLong Lib "user32" Alias "GetWindowLongA" (ByVal h As Long, ByVal index As Long) As Long
Private Declare Function SendMessageRect Lib "user32" Alias "SendMessageA" (ByVal h As Long, ByVal msg As Long, ByVal w As Long, r As RECT) As Long
Private Declare Function GetDCEx Lib "user32" (ByVal h As Long, ByVal region As Long, ByVal flags As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal h As Long, ByVal dc As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal dc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Sub Sleep Lib "kernel32" (ByVal milliseconds As Long)
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal dc As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" (ByVal dc As Long, ByVal wide As Long, ByVal high As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal dc As Long, ByVal item As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal item As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal dc As Long) As Long
Private Declare Function BitBlt Lib "gdi32" (ByVal into As Long, ByVal x As Long, ByVal y As Long, ByVal wide As Long, ByVal high As Long, ByVal from As Long, ByVal fromX As Long, ByVal fromY As Long, ByVal how As Long) As Long
Private Const EM_GETRECT As Long = &HB2
Private Const DCX_CACHE As Long = 2
Private copyDc As Long

Public Sub Note(ByVal text As String)
    Dim file As Integer, path As String
    path = Environ$("WFC_PROBE_LOG")
    If path = "" Then path = App.Path & "\gui-border.txt"
    file = FreeFile
    Open path For Append As #file
    Print #file, text
    Close #file
End Sub

Public Sub Edge(ByVal label As String, ByVal h As Long, ByVal value As Integer)
    Dim r As RECT, text As String
    text = "  " & label & " " & value & ":"
    If (GetWindowLong(h, -20) And &H200&) <> 0 Then text = text & " sunken"
    If (GetWindowLong(h, -16) And &H800000) <> 0 Then text = text & " line"
    GetWindowRect h, r
    text = text & " " & (r.Right - r.Left) & "x" & (r.Bottom - r.Top)
    GetClientRect h, r
    Note text & " inside " & r.Right & "x" & r.Bottom
End Sub

' The same with the left and top of the text.
Public Sub TextEdge(ByVal label As String, ByVal h As Long, ByVal value As Integer)
    Dim r As RECT
    Edge label, h, value
    SendMessageRect h, EM_GETRECT, 0, r
    Note "    text at " & r.Left & "," & r.Top
End Sub

' An OLE container without an object has no window of its own in Visual Basic 6:
' the colors of the form, with what lies on it, from its left edge on.
Public Sub Seen(ByVal label As String, ByVal h As Long, ByVal x As Long, ByVal y As Long, ByVal value As Integer)
    Dim dc As Long, i As Long, color As Long, tries As Long, text As String
    ' A window that has just appeared cannot be read now and then (-1).
    Do
        text = ""
        dc = GetDCEx(h, 0, DCX_CACHE)
        For i = 0 To 3
            color = GetPixel(dc, x + i, y)
            If color = -1 Then Exit For
            text = text & " " & Hex$(color)
        Next
        ReleaseDC h, dc
        tries = tries + 1
        If color <> -1 Or tries = 100 Then Exit Do
        DoEvents
        Sleep 10
    Loop
    Note "  " & label & " " & value & ":" & text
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

' The colors from the left edge on, up to the right edge, from the top edge on
' and up to the bottom edge; the lines cross where no text is.
Public Sub Sides(ByVal label As String, ByVal x As Long, ByVal y As Long, ByVal wide As Long, ByVal high As Long, ByVal value As Integer)
    Note "  " & label & " " & value & ": " & wide & "x" & high
    Note "   " & Row(x, y + high - 5, 1, 0) & " ..." & Row(x + wide - 4, y + high - 5, 1, 0)
    Note "   " & Row(x + wide - 5, y, 0, 1) & " ..." & Row(x + wide - 5, y + high - 4, 0, 1)
End Sub

Private Function Row(ByVal x As Long, ByVal y As Long, ByVal dx As Long, ByVal dy As Long) As String
    Dim i As Long, text As String
    For i = 0 To 3
        text = text & " " & Hex$(GetPixel(copyDc, x + i * dx, y + i * dy))
    Next
    Row = text
End Function

' Where the red text of a label starts, from its corner.
Public Sub FindRed(ByVal x As Long, ByVal y As Long)
    Dim i As Long, j As Long, first As Long, top As Long
    first = 999
    For j = 0 To 11
        For i = 0 To 11
            If GetPixel(copyDc, x + i, y + j) = vbRed Then
                If first = 999 Then top = j
                If i < first Then first = i
            End If
        Next
    Next
    If first < 999 Then Note "    text at " & first & "," & top
End Sub

Public Sub Settle()
    Dim i As Integer
    For i = 1 To 20
        DoEvents
    Next
End Sub

Public Sub Main()
    Note "--- shown"
    frmBorder.Show
    Settle
    frmBorder.Report
    Note "--- changed"
    frmBorder.Change 1, 0
    Settle
    frmBorder.Report
    Note "--- changed back"
    frmBorder.Change 0, 1
    Settle
    frmBorder.Report
    Note "--- flat"
    frmBorder.Flatten 0
    Settle
    frmBorder.ReportFlat
    Note "--- not flat"
    frmBorder.Flatten 1
    Settle
    frmBorder.ReportFlat
    Note "--- refused"
    frmBorder.Refuse
    Unload frmBorder
    Note "--- end"
End Sub
