VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcDockPane"
Option Explicit

' One panel of a WfcDockHost: its header, with the tabs of the panels that
' share its place and the close box, and its window while it floats.

Private Type ScreenPoint
    X As Long
    Y As Long
End Type

Private Type ScreenRect
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function ClientToScreen Lib "user32" ( _
    ByVal hwnd As Long, position As ScreenPoint) As Long
Private Declare Function GetWindowRect Lib "user32" ( _
    ByVal hwnd As Long, bounds As ScreenRect) As Long
Private Declare Function GetClientRect Lib "user32" ( _
    ByVal hwnd As Long, bounds As ScreenRect) As Long
Private Declare Function MonitorFromRect Lib "user32" ( _
    bounds As ScreenRect, ByVal flags As Long) As Long
Private Declare Function GetAsyncKeyState Lib "user32" (ByVal key As Long) As Integer
Private Declare Function SetCapture Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function ReleaseCapture Lib "user32" () As Long
Private Declare Function SetParent Lib "user32" ( _
    ByVal child As Long, ByVal parent As Long) As Long
Private Declare Function GetParent Lib "user32" (ByVal child As Long) As Long
Private Declare Function SetOwner32 Lib "user32" Alias "SetWindowLongA" ( _
    ByVal window As Long, ByVal index As Long, ByVal owner As Long) As Long
Private Declare Function SetOwner64 Lib "user32" Alias "SetWindowLongPtrA" ( _
    ByVal window As Long, ByVal index As Long, ByVal owner As Long) As Long
Private Declare Function RedrawWindow Lib "user32" ( _
    ByVal window As Long, ByVal area As Long, ByVal region As Long, _
    ByVal flags As Long) As Long
Private Declare Function DrawText Lib "user32" Alias "DrawTextA" ( _
    ByVal dc As Long, ByVal text As String, ByVal length As Long, _
    area As ScreenRect, ByVal flags As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" ( _
    ByVal hwnd As Long, ByVal message As Long, ByVal first As Long, _
    ByVal second As Long) As Long
Private Declare Function GetStockObject Lib "gdi32" (ByVal index As Long) As Long
Private Declare Function SelectObject Lib "gdi32" ( _
    ByVal dc As Long, ByVal thing As Long) As Long
Private Declare Function SetBkMode Lib "gdi32" ( _
    ByVal dc As Long, ByVal mode As Long) As Long
Private Declare Function SetTextColor Lib "gdi32" ( _
    ByVal dc As Long, ByVal color As Long) As Long
Private Declare Function GetSysColor Lib "user32" (ByVal index As Long) As Long

Private WithEvents header As PictureBox
Private docks As WfcDockHost
Private owner As Object
Private panel As PictureBox
Private palette As frmWfcDockFloat
Private name As String
Private title As String
Private tabs() As String        ' the panels that share the place
Private ends() As Long          ' where their tabs end, in pixels
Private closeAt As Long
Private overClose As Boolean
Private pressed As String       ' a tab's panel, or "x"
Private pressX As Long
Private pressY As Long
Private dragging As Boolean
Private byMouse As Boolean      ' and not by a test's script
Private wideFloat As Long
Private highFloat As Long
Private known As ScreenRect     ' the floating window, in pixels
Private placing As Boolean
Private placedX As Long         ' the last place in the form
Private placedY As Long
Private placedW As Long
Private placedH As Long
Private placedTabs As String

Public Sub Attach(ByVal host As WfcDockHost, ByVal form As Object, ByVal key As String, _
                  ByVal text As String, ByVal content As PictureBox, _
                  ByVal grip As PictureBox, ByVal floatWidth As Long, _
                  ByVal floatHeight As Long)
    Set docks = host
    Set owner = form
    Set panel = content
    Set header = grip
    name = key
    title = text
    wideFloat = floatWidth
    highFloat = floatHeight
    header.ScaleMode = 3
    tabs = Split(key, " ")
End Sub

Public Property Get Key() As String
    Key = name
End Property

Public Property Get Floats() As Boolean
    Floats = Not palette Is Nothing
End Property

Public Sub FloatSize(w As Long, h As Long)
    w = wideFloat
    h = highFloat
End Sub

' ---- Where the host puts it

Public Sub Place(ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long, _
                 ByVal shared As String)
    If w < 15 Or h < 15 Then Away: Exit Sub
    If x <> placedX Or y <> placedY Or w <> placedW Or h <> placedH Then
        panel.Move x, y, w, h
        placedX = x
        placedY = y
    End If
    ' Only a change is laid out and drawn again.
    If w <> placedW Or h <> placedH Or shared <> placedTabs Then
        placedW = w
        placedH = h
        placedTabs = shared
        tabs = Split(shared, " ")
        Fit
    End If
    If Not panel.Visible Then panel.Visible = True
End Sub

Public Sub Away()
    If panel.Visible Then panel.Visible = False
End Sub

Private Sub Fit()
    header.Move 0, 0, panel.ScaleWidth, docks.HeaderHeight
    DrawHeader
    docks.PanelResized name
End Sub

' Shows or moves the panel's own window; positions in twips of the screen.
Public Sub FloatAt(ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long, _
                   ByVal shown As Boolean)
    Dim made As Boolean
    tabs = Split(name, " ")
    placedW = 0
    If palette Is Nothing Then
        If Not shown Then Away: Exit Sub
        FindScreen x, y, w
        Set palette = New frmWfcDockFloat
        palette.Caption = title
        palette.Move x, y, w, h
        palette.Show
        If palette.hwnd = 0 Then
            Set palette = Nothing
            Exit Sub
        End If
        Call SetParent(panel.hwnd, palette.hwnd)
        If GetParent(panel.hwnd) <> palette.hwnd Then
            Unload palette
            Set palette = Nothing
            Exit Sub
        End If
        Set palette.Pane = Me
        If UCase$(Environ$("PROCESSOR_ARCHITECTURE")) = "X86" Then
            Call SetOwner32(palette.hwnd, -8, owner.hwnd)
        Else
            Call SetOwner64(palette.hwnd, -8, owner.hwnd)
        End If
        made = True
    ElseIf x <> InTwips(known.Left) Or y <> InTwips(known.Top) Or _
           w <> InTwips(known.Right - known.Left) Or _
           h <> InTwips(known.Bottom - known.Top) Then
        FindScreen x, y, w
        palette.Move x, y, w, h
    End If
    If palette.Visible <> shown Then
        If shown Then palette.Show Else palette.Hide
    End If
    panel.Visible = shown
    Resized
    If made Then Call RedrawWindow(palette.hwnd, 0, 0, &H185)
End Sub

Private Function InTwips(ByVal pixels As Long) As Long
    InTwips = pixels * Screen.TwipsPerPixelX
End Function

' A place saved on a screen that is gone would leave the window out of reach.
Private Sub FindScreen(x As Long, y As Long, ByVal w As Long)
    Dim bar As ScreenRect, corner As ScreenPoint
    bar.Left = x \ Screen.TwipsPerPixelX + 30
    bar.Top = y \ Screen.TwipsPerPixelY + 5
    bar.Right = (x + w) \ Screen.TwipsPerPixelX - 30
    bar.Bottom = bar.Top + 15
    If MonitorFromRect(bar, 0) <> 0 Then Exit Sub
    Call ClientToScreen(owner.hwnd, corner)
    x = InTwips(corner.X) + 600
    y = InTwips(corner.Y) + 600
End Sub

' The window has another size, or its contents are to fill it.
Public Sub Resized()
    Dim area As ScreenRect
    If palette Is Nothing Or placing Then Exit Sub
    placing = True
    If GetClientRect(palette.hwnd, area) <> 0 Then
        If area.Right > 20 And area.Bottom > 20 Then
            panel.Move 0, 0, InTwips(area.Right), InTwips(area.Bottom)
            Fit
        End If
    End If
    Call WindowMoved
    placing = False
End Sub

' Whether the window is elsewhere than it was; the host remembers its place.
Public Function WindowMoved() As Boolean
    Dim at As ScreenRect
    If palette Is Nothing Then Exit Function
    If GetWindowRect(palette.hwnd, at) = 0 Then Exit Function
    If at.Left = known.Left And at.Top = known.Top And _
       at.Right = known.Right And at.Bottom = known.Bottom Then Exit Function
    WindowMoved = at.Right - at.Left = known.Right - known.Left And _
                  at.Bottom - at.Top = known.Bottom - known.Top
    known = at
    wideFloat = InTwips(at.Right - at.Left)
    highFloat = InTwips(at.Bottom - at.Top)
    docks.FloatMoved name, InTwips(at.Left), InTwips(at.Top), wideFloat, highFloat
End Function

' The close box of the floating window.
Public Sub CloseWindow()
    docks.SetOpen name, False
End Sub

' Back into the form.
Public Sub Dock()
    Dim previous As frmWfcDockFloat
    If palette Is Nothing Then Exit Sub
    Call SetParent(panel.hwnd, owner.hwnd)
    If GetParent(panel.hwnd) <> owner.hwnd Then Exit Sub
    Set previous = palette
    Set previous.Pane = Nothing
    Set palette = Nothing
    Unload previous
End Sub

Public Sub Shutdown()
    If dragging Then Call ReleaseCapture
    dragging = False
    Dock
    Set header = Nothing
    Set panel = Nothing
    Set owner = Nothing
    Set docks = Nothing
End Sub

' ---- The header

Private Function Pixels(ByVal twips As Long) As Long
    Pixels = twips \ Screen.TwipsPerPixelX
End Function

' The width of a tab, in pixels.
Private Function TabWidth(ByVal dc As Long, ByVal text As String) As Long
    Dim area As ScreenRect
    Call DrawText(dc, text, -1, area, &HC20)
    TabWidth = area.Right + Pixels(240)
End Function

Private Sub DrawHeader()
    Dim i As Long, x As Long, w As Long, h As Long, room As Long, wanted As Long
    Dim n As Long, area As ScreenRect, front As Boolean, unit As Long, dc As Long
    Dim font As Long, previous As Long, widths() As Long
    w = header.ScaleWidth
    h = header.ScaleHeight
    unit = Pixels(15)
    If unit < 1 Then unit = 1
    n = UBound(tabs) + 1
    ReDim ends(0 To n)
    closeAt = w - Pixels(270)
    header.Cls
    ReDim widths(0 To n)
    font = SendMessage(header.hwnd, &H31, 0, 0)
    If font = 0 Then font = GetStockObject(17)
    dc = header.hDC
    previous = SelectObject(dc, font)
    For i = 0 To n - 1
        widths(i) = TabWidth(dc, docks.TitleOf(tabs(i)))
        wanted = wanted + widths(i)
    Next i
    Call SelectObject(dc, previous)
    room = closeAt - 2 * unit
    For i = 0 To n - 1
        w = widths(i)
        If wanted > room Then w = CLng(CDbl(w) * room / wanted)
        front = tabs(i) = name
        If n > 1 Then
            If front Then
                header.Line (x, unit)-(x + w - 1, h - 1), GetSysColor(5), BF
                header.Line (x, unit)-(x + w - 1, 2 * unit), GetSysColor(13), BF
            Else
                header.Line (x + w - 1, 4 * unit)-(x + w - 1, h - 4 * unit), GetSysColor(16)
            End If
        End If
        area.Left = x + Pixels(105)
        area.Right = x + w - Pixels(30)
        area.Top = unit
        area.Bottom = h
        dc = header.hDC
        previous = SelectObject(dc, font)
        Call SetBkMode(dc, 1)
        Call SetTextColor(dc, IIf(front And n > 1, GetSysColor(8), &H402010))
        Call DrawText(dc, docks.TitleOf(tabs(i)), -1, area, &H8824)
        Call SelectObject(dc, previous)
        x = x + w
        ends(i) = x
    Next i
    x = closeAt + Pixels(75)
    w = Pixels(105)
    If overClose Then
        header.Line (closeAt, 2 * unit)-(closeAt + Pixels(255), h - 3 * unit), GetSysColor(5), BF
    End If
    For i = 0 To unit
        header.Line (x + i, (h - w) \ 2)-(x + i + w, (h - w) \ 2 + w), &H402010
        header.Line (x + i + w - 1, (h - w) \ 2)-(x + i - 1, (h - w) \ 2 + w), &H402010
    Next i
    header.Refresh
End Sub

' The panel whose tab is at a place of the header, "x" for the close box.
Public Function TabAt(ByVal x As Long) As String
    Dim i As Long
    If x >= closeAt Then TabAt = "x": Exit Function
    For i = UBound(tabs) To 0 Step -1
        If x < ends(i) And x >= 0 Then TabAt = tabs(i)
    Next i
End Function

Private Sub header_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button <> 1 Then Exit Sub
    pressed = TabAt(CLng(X))
    If Len(pressed) = 0 Then pressed = name
    byMouse = GetAsyncKeyState(1) < 0
    pressX = X
    pressY = Y
End Sub

Private Sub header_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim at As ScreenPoint, over As Boolean
    over = X >= closeAt And Y >= 0 And X < header.ScaleWidth And Y < header.ScaleHeight And _
           Not dragging
    If over <> overClose Then
        overClose = over
        header.ToolTipText = IIf(over, "Close", "")
        DrawHeader
    End If
    If (Button And 1) = 0 Then
        ' Windows also sends such moves by itself, when windows shift.
        If Len(pressed) > 0 And Not byMouse Then Exit Sub
        If dragging Then StopDrag False
        pressed = ""
        Exit Sub
    End If
    If Len(pressed) = 0 Or pressed = "x" Then Exit Sub
    If Not dragging Then
        If Abs(X - pressX) + Abs(Y - pressY) < 6 Then Exit Sub
        dragging = True
        Call SetCapture(header.hwnd)
        docks.BeginDrag pressed, False
    ElseIf Not docks.Dragging Then
        ' Esc ended it.
        StopDrag False
        Exit Sub
    End If
    at.X = X
    at.Y = Y
    Call ClientToScreen(header.hwnd, at)
    docks.DragTo at.X, at.Y
    header.Tag = docks.DropTarget
End Sub

Private Sub StopDrag(ByVal accept As Boolean)
    dragging = False
    pressed = ""
    header.Tag = ""
    Call ReleaseCapture
    docks.EndDrag accept
End Sub

Private Sub header_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim was As String
    If Button = 2 Then docks.PanelMenu name: Exit Sub
    If dragging Then StopDrag True: Exit Sub
    was = pressed
    pressed = ""
    If was = "x" Then
        overClose = False
        If TabAt(CLng(X)) = "x" Then docks.SetOpen name, False
    ElseIf Len(was) > 0 Then
        docks.BringForward was
    End If
End Sub

Private Sub header_KeyDown(KeyCode As Integer, Shift As Integer)
    If KeyCode = 27 And dragging Then StopDrag False
End Sub

Private Sub header_DblClick()
    If pressX >= closeAt Then Exit Sub
    pressed = ""
    docks.Toggle name
End Sub
