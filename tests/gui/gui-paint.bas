Attribute VB_Name = "modPaint"
Option Explicit
' When Paint comes, and for what part: each step writes the events it raised,
' with the clip box of the surface (the part that has to be painted). The same
' program was compiled with Visual Basic 6.
Public Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type
Private Declare Function GetClipBox Lib "gdi32" (ByVal dc As Long, r As RECT) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal dc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function GetDC Lib "user32" (ByVal h As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal h As Long, ByVal dc As Long) As Long
Private Declare Function GetTickCount Lib "kernel32" () As Long
Public Declare Function InvalidateRect Lib "user32" (ByVal h As Long, r As RECT, ByVal e As Long) As Long
Public Declare Function UpdateWindow Lib "user32" (ByVal h As Long) As Long

Public Sub Note(ByVal text As String)
    Dim file As Integer, path As String
    path = Environ$("WFC_PROBE_LOG")
    If path = "" Then path = App.Path & "\gui-paint.txt"
    file = FreeFile
    Open path For Append As #file
    Print #file, text
    Close #file
End Sub

Public Function Box(ByVal dc As Long) As String
    Dim r As RECT
    GetClipBox dc, r
    Box = r.Left & "," & r.Top & "-" & r.Right & "," & r.Bottom
End Function

' The colors on the screen at pairs of pixels.
Public Function Seen(ByVal h As Long, ParamArray at() As Variant) As String
    Dim dc As Long, i As Long
    dc = GetDC(h)
    For i = 0 To UBound(at) Step 2
        Seen = Seen & " " & Hex$(GetPixel(dc, CLng(at(i)), CLng(at(i + 1))))
    Next
    ReleaseDC h, dc
End Function

Public Sub Settle()
    Dim finish As Long
    Note "  ."
    finish = GetTickCount() + 60
    Do While GetTickCount() < finish
        DoEvents
    Loop
End Sub

Public Sub Main()
    Dim r As RECT
    Note "--- load"
    Load frmPaint
    Settle
    Note "--- show"
    frmPaint.Show
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 5, 5, 15, 45, 150, 150)
    Note "--- hide, show"
    frmPaint.Hide
    Settle
    frmPaint.Show
    Settle
    Note "--- refresh"
    frmPaint.Refresh
    Settle
    Note "--- refresh the picture boxes and the control"
    frmPaint.picOff.Refresh
    Note "  next"
    frmPaint.picOn.Refresh
    Note "  next"
    frmPaint.Uc.Poke
    Settle
    Note "--- a label refreshed"
    frmPaint.lblOne.Refresh
    Settle
    Note "--- wider"
    frmPaint.Width = frmPaint.Width + 300
    Settle
    Note "--- narrower"
    frmPaint.Width = frmPaint.Width - 300
    Settle
    Note "--- taller and wider"
    frmPaint.Move frmPaint.Left, frmPaint.Top, frmPaint.Width + 300, frmPaint.Height + 300
    Settle
    Note "--- moved"
    frmPaint.Left = frmPaint.Left + 600
    Settle
    Note "--- picture box wider"
    frmPaint.picOff.Width = frmPaint.picOff.Width + 20
    Settle
    Note "--- picture box moved"
    frmPaint.picOff.Top = frmPaint.picOff.Top + 10
    Settle
    Note "--- picture box hidden, shown"
    frmPaint.picOff.Visible = False
    Settle
    frmPaint.picOff.Visible = True
    Settle
    Note "--- control wider"
    frmPaint.Uc.Width = frmPaint.Uc.Width + 10
    Settle
    Note "--- a part invalid"
    r.Left = 10: r.Top = 20: r.Right = 30: r.Bottom = 50
    InvalidateRect frmPaint.hWnd, r, 1
    Settle
    Note "--- drawn outside Paint, then another part invalid"
    frmPaint.Line (0, 0)-(8, 8), vbRed, BF
    InvalidateRect frmPaint.hWnd, r, 1
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 3, 3)
    Note "--- the same, drawn inside that part, not erased"
    frmPaint.Line (10, 20)-(29, 49), vbRed, BF
    InvalidateRect frmPaint.hWnd, r, 0
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 15, 25)
    Note "--- the shape"
    Note "pixels" & Seen(frmPaint.hWnd, 205, 105)
    Note "--- two parts invalid, updated at once"
    InvalidateRect frmPaint.hWnd, r, 1
    r.Left = 50: r.Right = 60
    InvalidateRect frmPaint.hWnd, r, 0
    UpdateWindow frmPaint.hWnd
    Settle
    Note "--- drawn, outside Paint"
    frmPaint.Line (0, 0)-(8, 8), vbRed, BF
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 3, 3)
    Note "--- refresh takes the drawing away"
    frmPaint.Refresh
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 3, 3)
    Note "--- Cls"
    frmPaint.Cls
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 110, 110)
    Note "--- BackColor"
    frmPaint.BackColor = &HC0FFC0
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 3, 3, 110, 110)
    Note "--- ForeColor"
    frmPaint.ForeColor = vbBlue
    Settle
    Note "--- a shape moved"
    frmPaint.shpOne.Left = frmPaint.shpOne.Left + 5
    Settle
    Note "--- a shape recolored"
    frmPaint.shpOne.BackColor = &H808080
    Settle
    Note "--- a shape hidden"
    frmPaint.shpOne.Visible = False
    Settle
    frmPaint.shpOne.Visible = True
    Settle
    Note "--- label moved"
    frmPaint.lblOne.Left = frmPaint.lblOne.Left + 5
    Settle
    Note "--- label caption"
    frmPaint.lblOne.Caption = "two"
    Settle
    Note "--- minimized"
    frmPaint.WindowState = vbMinimized
    Settle
    Note "--- restored"
    frmPaint.WindowState = vbNormal
    Settle
    Note "--- AutoRedraw on"
    frmPaint.AutoRedraw = True
    Settle
    Note "--- refresh"
    frmPaint.Refresh
    Settle
    Note "--- wider"
    frmPaint.Width = frmPaint.Width + 300
    Settle
    Note "--- a part invalid"
    InvalidateRect frmPaint.hWnd, r, 1
    Settle
    Note "--- AutoRedraw off"
    frmPaint.AutoRedraw = False
    Settle
    Note "--- refresh inside Paint"
    frmPaint.Nested = 2
    frmPaint.Refresh
    Settle
    Note "--- drawing outside the part"
    frmPaint.Fill = True
    r.Left = 10: r.Top = 20: r.Right = 30: r.Bottom = 50
    InvalidateRect frmPaint.hWnd, r, 1
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, 15, 25, 35, 25, 3, 3)
    Note "--- over a shape: in Paint"
    frmPaint.Refresh
    Settle
    Note "pixels" & Seen(frmPaint.hWnd, frmPaint.shpOne.Left + 5, frmPaint.shpOne.Top + 5)
    Note "--- over it: outside"
    frmPaint.Line (0, 0)-(300, 300), vbYellow, BF
    Note "pixels" & Seen(frmPaint.hWnd, frmPaint.shpOne.Left + 5, frmPaint.shpOne.Top + 5)
    Settle
    Note "--- unload"
    Unload frmPaint
    Settle
    Note "--- shown by Show alone, drawn in Load"
    frmCanvas.Show
    Note "shown"
    Settle
    Note "pixels" & Seen(frmCanvas.hWnd, 5, 5, 50, 50)
    Unload frmCanvas
    Settle
    Note "--- the same with AutoRedraw"
    Load frmCanvas
    frmCanvas.AutoRedraw = True
    frmCanvas.Line (0, 0)-(20, 20), vbRed, BF
    frmCanvas.Show
    Settle
    Note "pixels" & Seen(frmCanvas.hWnd, 5, 5, 50, 50)
    Unload frmCanvas
    Note "--- ClipControls off"
    frmClip.Show
    Settle
    Note "pixels" & Seen(frmClip.hWnd, 5, 5, 50, 50, 110, 50)
    Note "--- a part invalid"
    frmClip.Fill = True
    r.Left = 90: r.Top = 20: r.Right = 105: r.Bottom = 50
    InvalidateRect frmClip.hWnd, r, 1
    Settle
    Note "pixels" & Seen(frmClip.hWnd, 95, 25, 5, 5, 102, 45, 110, 45)
    Note "--- refresh"
    frmClip.Refresh
    Settle
    Note "pixels" & Seen(frmClip.hWnd, 95, 25, 5, 5, 102, 45, 110, 45)
    Note "--- wider"
    frmClip.Fill = False
    frmClip.Width = frmClip.Width + 300
    Settle
    Note "pixels" & Seen(frmClip.hWnd, 95, 25, 210, 25)
    Note "--- shape moved"
    frmClip.shpIn.Left = frmClip.shpIn.Left + 5
    Settle
    Note "--- shape recolored"
    frmClip.shpIn.BackColor = vbRed
    Settle
    Unload frmClip
    Settle
    Note "--- modal"
    frmCanvas.Modal = True
    frmCanvas.Show vbModal
    Note "--- end"
End Sub
