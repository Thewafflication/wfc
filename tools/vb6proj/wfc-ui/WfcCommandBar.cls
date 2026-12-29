VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcCommandBar"
Option Explicit

' A command bar as in Word 2003: flat buttons that light up under the
' pointer, a gripper to drag it to another edge of the window or to float
' it, and a chevron with the buttons that do not fit. It draws itself in a
' PictureBox (`Attach`) and takes its mouse events. A WfcDockHost lays out
' several of them; alone, the form does it with `Place` and calls `Poll`.

' A button was pressed.
Public Event ButtonClick(ByVal Key As String)
' The bar is at another place, shown or hidden: the owner lays itself out.
Public Event Moved()
' The user let the bar go: the time to keep `State`.
Public Event Placed()
' The right button was released over the bar.
Public Event ContextMenu()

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

Private Type BarButton
    Key As String
    Tip As String
    Icon As String
    Enabled As Boolean
    Shown As Boolean
    Separator As Boolean
    At As Long
    Size As Long
    Fits As Boolean
End Type

Private Declare Function GetCursorPos Lib "user32" (position As ScreenPoint) As Long
Private Declare Function ClientToScreen Lib "user32" ( _
    ByVal hwnd As Long, position As ScreenPoint) As Long
Private Declare Function GetClientRect Lib "user32" ( _
    ByVal hwnd As Long, bounds As ScreenRect) As Long
Private Declare Function GetWindowRect Lib "user32" ( _
    ByVal hwnd As Long, bounds As ScreenRect) As Long
Private Declare Function SetParent Lib "user32" ( _
    ByVal child As Long, ByVal parent As Long) As Long
Private Declare Function GetParent Lib "user32" (ByVal child As Long) As Long
Private Declare Function SetCapture Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function ReleaseCapture Lib "user32" () As Long
Private Declare Function GetAsyncKeyState Lib "user32" (ByVal key As Long) As Integer
Private Declare Function SetOwner32 Lib "user32" Alias "SetWindowLongA" ( _
    ByVal window As Long, ByVal index As Long, ByVal owner As Long) As Long
Private Declare Function SetOwner64 Lib "user32" Alias "SetWindowLongPtrA" ( _
    ByVal window As Long, ByVal index As Long, ByVal owner As Long) As Long
Private Declare Function GetSysColor Lib "user32" (ByVal index As Long) As Long
Private Declare Function CreatePopupMenu Lib "user32" () As Long
Private Declare Function DestroyMenu Lib "user32" (ByVal menu As Long) As Long
Private Declare Function AppendMenu Lib "user32" Alias "AppendMenuA" ( _
    ByVal menu As Long, ByVal flags As Long, ByVal command As Long, _
    ByVal title As String) As Long
Private Declare Function TrackPopupMenu Lib "user32" ( _
    ByVal menu As Long, ByVal flags As Long, ByVal x As Long, ByVal y As Long, _
    ByVal reserved As Long, ByVal window As Long, ByVal area As Long) As Long
Private Declare Function GetSystemMetrics Lib "user32" (ByVal index As Long) As Long

' Sizes in twips, so that they grow with the resolution.
Private Const GripSize As Long = 150
Private Const ButtonSize As Long = 360
Private Const GapSize As Long = 120
Private Const TailSize As Long = 180
Private Const Thick As Long = 390
Private Const MenuBase As Long = 100

' The WfcDockHost, if any, and the row it has the bar in, from the edge.
Public Docks As Object
Public Row As Long

Private host As Object
Private panel As Object
Private WithEvents surface As PictureBox
Private palette As frmWfcBarFloat
Private title As String
Private buttons() As BarButton
Private count As Long
Private edge As String        ' top, bottom, left, right or float
Private lastEdge As String
Private wantedAt As Long      ' where along its edge, in twips
Private floatX As Long        ' in pixels of the screen; 0, 0 before it floated
Private floatY As Long
Private paneVisible As Boolean
Private hot As Long           ' the button under the pointer; -2 the chevron
Private pressed As Long
Private dragging As Boolean
Private dragged As Boolean
Private refused As Boolean    ' Esc ended a move by the title
Private byMouse As Boolean    ' and not by a test's script
Private grabX As Long
Private grabY As Long
Private startAt As ScreenPoint
Private overflow As Boolean
Private atRest As Boolean
Private placedX As Long       ' the last place, to draw only a change
Private placedY As Long
Private placedSize As Long
Private placedEdge As String

Public Sub Attach(ByVal owner As Object, ByVal picture As PictureBox, ByVal text As String)
    Set host = owner
    Set panel = picture
    Set surface = picture
    title = text
    edge = "top"
    lastEdge = "top"
    wantedAt = 0
    hot = -1
    pressed = -1
    paneVisible = True
    panel.ScaleMode = 3
End Sub

Public Sub AddButton(ByVal key As String, ByVal tip As String, ByVal icon As String)
    ReDim Preserve buttons(0 To count)
    buttons(count).Key = key
    buttons(count).Tip = tip
    buttons(count).Icon = icon
    buttons(count).Enabled = True
    buttons(count).Shown = True
    count = count + 1
End Sub

Public Sub AddSeparator()
    ReDim Preserve buttons(0 To count)
    buttons(count).Separator = True
    buttons(count).Shown = True
    count = count + 1
End Sub

Private Function IndexOf(ByVal key As String) As Long
    Dim i As Long
    IndexOf = -1
    For i = 0 To count - 1
        If buttons(i).Key = key And Not buttons(i).Separator Then IndexOf = i
    Next i
End Function

Public Sub SetEnabled(ByVal key As String, ByVal value As Boolean)
    Dim i As Long
    i = IndexOf(key)
    If i < 0 Then Exit Sub
    If buttons(i).Enabled = value Then Exit Sub
    buttons(i).Enabled = value
    Draw
End Sub

Public Sub SetTip(ByVal key As String, ByVal value As String)
    Dim i As Long
    i = IndexOf(key)
    If i < 0 Then Exit Sub
    If buttons(i).Tip = value Then Exit Sub
    buttons(i).Tip = value
    If hot = i Then panel.ToolTipText = value
End Sub

Public Property Get Visible() As Boolean
    Visible = paneVisible
End Property

' The edge the bar takes room at; "" when it floats or is hidden.
Public Property Get DockEdge() As String
    If paneVisible And edge <> "float" Then DockEdge = edge
End Property

Public Property Get Thickness() As Long
    Thickness = Thick
End Property

' Where the bar is, for the settings: edge, place, last edge, the floating
' window's place, whether it is shown, and the buttons taken off it.
Public Property Get State() As String
    Dim i As Long, hidden As String
    For i = 0 To count - 1
        If Not buttons(i).Shown Then hidden = hidden & " " & buttons(i).Key
    Next i
    State = edge & "," & wantedAt & "," & lastEdge & "," & floatX & "," & floatY & "," & _
            IIf(paneVisible, "1", "0") & "," & Trim$(hidden)
End Property

Private Function IsEdge(ByVal text As String) As Boolean
    IsEdge = text = "top" Or text = "bottom" Or text = "left" Or text = "right"
End Function

Private Function Whole(ByVal text As String) As Long
    If IsNumeric(text) Then
        If Abs(CDbl(text)) < 100000 Then Whole = CLng(text)
    End If
End Function

Public Sub Restore(ByVal text As String)
    Dim parts() As String, i As Long
    parts = Split(text, ",")
    If UBound(parts) < 6 Then Exit Sub
    If Not IsEdge(parts(2)) Then Exit Sub
    If parts(0) <> "float" And Not IsEdge(parts(0)) Then Exit Sub
    wantedAt = Whole(parts(1))
    lastEdge = parts(2)
    floatX = Whole(parts(3))
    floatY = Whole(parts(4))
    For i = 0 To count - 1
        If Not buttons(i).Separator Then
            buttons(i).Shown = InStr(" " & parts(6) & " ", " " & buttons(i).Key & " ") = 0
        End If
    Next i
    If parts(0) = "float" Then
        If edge <> "float" Then edge = lastEdge
        FloatAt floatX, floatY
        edge = "float"
        SizePalette
    Else
        DockAt parts(0), wantedAt
        lastEdge = parts(2)
    End If
    ShowBar parts(5) <> "0"
End Sub

Private Sub ShowBar(ByVal value As Boolean)
    paneVisible = value
    placedEdge = ""
    panel.Visible = value
    If Not palette Is Nothing Then
        If value Then palette.Show Else palette.Hide
    End If
End Sub

Public Sub SetOpen(ByVal value As Boolean)
    If paneVisible = value Then Exit Sub
    ShowBar value
    TellMoved
    TellPlaced
End Sub

Private Sub TellMoved()
    If Not Docks Is Nothing Then Docks.BarMoved
    RaiseEvent Moved
End Sub

Private Sub TellPlaced()
    If Not Docks Is Nothing Then Docks.BarPlaced
    RaiseEvent Placed
End Sub

' ---- Layout

' Where along its edge the bar is wanted, and the lengths it can have.
Public Property Get Along() As Long
    Along = wantedAt
End Property

' The host found the bar this place among the others of its row.
Public Sub SettleAt(ByVal place As Long)
    wantedAt = place
End Sub

Public Property Get IsDragged() As Boolean
    IsDragged = dragging And dragged
End Property

Public Property Get WantedLength() As Long
    WantedLength = FullLength()
End Property

Public Property Get LeastLength() As Long
    LeastLength = GripSize + TailSize + ButtonSize
    If FullLength() < LeastLength Then LeastLength = FullLength()
End Property

Private Function Upright() As Boolean
    Upright = edge = "left" Or edge = "right"
End Function

Private Function Pixels(ByVal twips As Long) As Long
    Pixels = CLng(twips / Screen.TwipsPerPixelX)
End Function

Private Function FullLength() As Long
    Dim i As Long
    FullLength = IIf(edge = "float", 45, GripSize + TailSize)
    For i = 0 To count - 1
        If buttons(i).Shown Then
            FullLength = FullLength + IIf(buttons(i).Separator, GapSize, ButtonSize)
        End If
    Next i
End Function

' Places the bar in the strip the owner keeps for it at its edge.
Public Sub Place(ByVal x As Long, ByVal y As Long, ByVal length As Long)
    Dim size As Long, at As Long
    If DockEdge = "" Or length < GripSize + TailSize Then Exit Sub
    size = FullLength()
    If size > length Then size = length
    at = wantedAt
    If at > length - size Then at = length - size
    If at < 0 Then at = 0
    If Upright() Then
        PlaceAt x, y + at, size
    Else
        PlaceAt x + at, y, size
    End If
End Sub

Public Sub PlaceAt(ByVal x As Long, ByVal y As Long, ByVal size As Long)
    If DockEdge = "" Then Exit Sub
    If x = placedX And y = placedY And size = placedSize And edge = placedEdge Then Exit Sub
    placedX = x
    placedY = y
    placedSize = size
    placedEdge = edge
    If Upright() Then
        panel.Move x, y, Thick, size
    Else
        panel.Move x, y, size, Thick
    End If
    Arrange size
End Sub

' Gives the buttons their places along `size` twips. Those that do not fit
' are left to the chevron.
Private Sub Arrange(ByVal size As Long)
    Dim i As Long, at As Long, need As Long
    at = IIf(edge = "float", 15, GripSize)
    If edge <> "float" Then size = size - TailSize
    overflow = False
    For i = 0 To count - 1
        need = IIf(buttons(i).Separator, GapSize, ButtonSize)
        buttons(i).Fits = False
        If buttons(i).Shown Then
            If at + need > size Then overflow = True
            If Not overflow Then
                buttons(i).Fits = True
                buttons(i).At = Pixels(at)
                buttons(i).Size = Pixels(at + need) - buttons(i).At
                at = at + need
            End If
        End If
    Next i
    ' No line at the end with nothing after it.
    For i = count - 1 To 0 Step -1
        If buttons(i).Fits Then
            If buttons(i).Separator Then buttons(i).Fits = False
            Exit For
        End If
    Next i
    Draw
End Sub

' ---- Drawing

Private Function Blend(ByVal a As Long, ByVal b As Long, ByVal part As Double) As Long
    Dim r As Long, g As Long, l As Long
    r = (a And 255) + ((b And 255) - (a And 255)) * part
    g = ((a \ 256) And 255) + (((b \ 256) And 255) - ((a \ 256) And 255)) * part
    l = ((a \ 65536) And 255) + (((b \ 65536) And 255) - ((a \ 65536) And 255)) * part
    Blend = RGB(r, g, l)
End Function

' A line across the bar at `at`, from `first` to `last`.
Private Sub AcrossLine(ByVal at As Long, ByVal first As Long, ByVal last As Long, _
                       ByVal color As Long)
    If Upright() Then
        panel.Line (first, at)-(last, at), color
    Else
        panel.Line (at, first)-(at, last), color
    End If
End Sub

Public Sub Draw()
    Dim i As Long, length As Long, depth As Long, face As Long, light As Long
    Dim dark As Long, mark As Long, unit As Long, tail As Long, y As Long
    If panel Is Nothing Or Not paneVisible Then Exit Sub
    face = GetSysColor(15)
    light = Blend(face, GetSysColor(5), 0.75)
    dark = Blend(face, GetSysColor(16), 0.3)
    mark = GetSysColor(13)
    unit = Pixels(15)
    If unit < 1 Then unit = 1
    panel.DrawWidth = 1
    length = panel.ScaleWidth
    depth = panel.ScaleHeight
    If Upright() Then length = panel.ScaleHeight: depth = panel.ScaleWidth
    For i = 0 To depth - 1
        If Upright() Then
            panel.Line (i, 0)-(i, length), Blend(light, dark, i / depth)
        Else
            panel.Line (0, i)-(length, i), Blend(light, dark, i / depth)
        End If
    Next i
    If edge <> "float" Then
        For i = 5 * unit To depth - 6 * unit Step 4 * unit
            Dot 3 * unit + unit, i + unit, 2 * unit, vbWhite
            Dot 3 * unit, i, 2 * unit, Blend(dark, GetSysColor(21), 0.5)
        Next i
        tail = length - Pixels(TailSize) + 2 * unit
        For i = tail To length - 1
            AcrossLine i, 0, depth, Blend(dark, GetSysColor(16), 0.55)
        Next i
        If hot = -2 Then
            For i = tail To length - 1
                AcrossLine i, 0, depth, Blend(vbWhite, mark, 0.35)
            Next i
        End If
        If overflow Then
            Chevron tail + 2 * unit, 5 * unit, unit
            Chevron tail + 5 * unit, 5 * unit, unit
        End If
        For i = 0 To 2 * unit
            y = depth - 8 * unit + i
            If Upright() Then
                panel.Line (y, tail + 2 * unit + i)-(y, tail + 7 * unit - i), vbBlack
            Else
                panel.Line (tail + 2 * unit + i, y)-(tail + 7 * unit - i, y), vbBlack
            End If
        Next i
    End If
    For i = 0 To count - 1
        If buttons(i).Fits Then DrawButton i, depth, unit, mark, dark
    Next i
End Sub

Private Sub Dot(ByVal at As Long, ByVal across As Long, ByVal size As Long, _
                ByVal color As Long)
    If Upright() Then
        panel.Line (across, at)-(across + size - 1, at + size - 1), color, BF
    Else
        panel.Line (at, across)-(at + size - 1, across + size - 1), color, BF
    End If
End Sub

Private Sub Chevron(ByVal at As Long, ByVal across As Long, ByVal unit As Long)
    Dim i As Long, reach As Long
    For i = 0 To 4 * unit
        reach = i
        If reach > 2 * unit Then reach = 4 * unit - i
        Dot at + reach, across + i, unit, vbBlack
    Next i
End Sub

Private Sub DrawButton(ByVal i As Long, ByVal depth As Long, ByVal unit As Long, _
                       ByVal mark As Long, ByVal dark As Long)
    Dim x As Long, y As Long, w As Long, h As Long, middle As Long, side As Long
    If buttons(i).Separator Then
        middle = buttons(i).At + buttons(i).Size \ 2
        AcrossLine middle, 4 * unit, depth - 4 * unit, Blend(dark, GetSysColor(16), 0.6)
        AcrossLine middle + 1, 4 * unit + 1, depth - 4 * unit + 1, vbWhite
        Exit Sub
    End If
    x = buttons(i).At
    y = 2 * unit
    w = buttons(i).Size
    h = depth - 4 * unit
    If Upright() Then x = 2 * unit: y = buttons(i).At: w = depth - 4 * unit: h = buttons(i).Size
    If buttons(i).Enabled And (hot = i Or pressed = i) Then
        panel.Line (x, y)-(x + w - 1, y + h - 1), _
            Blend(vbWhite, mark, IIf(pressed = i And hot = i, 0.55, 0.3)), BF
        panel.Line (x, y)-(x + w - 1, y + h - 1), mark, B
    End If
    side = Pixels(240)
    DrawCommandIcon panel, buttons(i).Icon, x + (w - side) \ 2, y + (h - side) \ 2, _
                    side, buttons(i).Enabled
End Sub

' ---- The mouse

' What is at a point of the bar (in its pixels): a button, -2 the chevron,
' -3 the gripper, -1 nothing.
Private Function HitTest(ByVal x As Long, ByVal y As Long) As Long
    Dim at As Long, across As Long, length As Long, depth As Long, i As Long
    HitTest = -1
    at = x: across = y
    length = panel.ScaleWidth: depth = panel.ScaleHeight
    If Upright() Then
        at = y: across = x
        length = panel.ScaleHeight: depth = panel.ScaleWidth
    End If
    If at < 0 Or across < 0 Or at >= length Or across >= depth Then Exit Function
    If edge <> "float" Then
        If at < Pixels(GripSize) Then HitTest = -3: Exit Function
        If at >= length - Pixels(TailSize) Then HitTest = -2: Exit Function
    End If
    For i = 0 To count - 1
        If buttons(i).Fits And Not buttons(i).Separator Then
            If at >= buttons(i).At And at < buttons(i).At + buttons(i).Size Then HitTest = i
        End If
    Next i
End Function

Private Sub SetHot(ByVal index As Long)
    Dim tip As String
    If index = -3 Then index = -1
    If index = hot Then Exit Sub
    hot = index
    If hot >= 0 Then tip = buttons(hot).Tip
    If hot = -2 Then tip = "Toolbar Options"
    If panel.ToolTipText <> tip Then panel.ToolTipText = tip
    Draw
End Sub

' True when the owner should call `Poll` from a timer.
Public Property Get NeedsPoll() As Boolean
    NeedsPoll = dragging Or hot <> -1 Or pressed >= 0 Or Not palette Is Nothing
End Property

Private Sub surface_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    MouseDown Button, CLng(X), CLng(Y)
    WakeDocks
End Sub

Private Sub surface_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim position As ScreenPoint
    If Not dragging Then
        SetHot HitTest(CLng(X), CLng(Y))
    ElseIf (Button And 1) = 0 Then
        ' Windows also sends such moves by itself, when windows shift.
        If byMouse Then EndDrag
    ElseIf Not byMouse Then
        position.X = X
        position.Y = Y
        If ClientToScreen(panel.hwnd, position) <> 0 Then DragTo position
    End If
    WakeDocks
End Sub

Private Sub surface_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    MouseUp Button, CLng(X), CLng(Y)
End Sub

Private Sub surface_DblClick()
    DoubleClick
    WakeDocks
End Sub

Private Sub WakeDocks()
    If Not Docks Is Nothing And NeedsPoll Then Docks.Wake
End Sub

Private Sub MouseDown(ByVal button As Integer, ByVal x As Long, ByVal y As Long)
    Dim at As Long
    If button <> 1 Then Exit Sub
    at = HitTest(x, y)
    If at = -3 Then
        startAt.X = x
        startAt.Y = y
        If ClientToScreen(panel.hwnd, startAt) = 0 Then Exit Sub
        dragging = True
        dragged = False
        byMouse = GetAsyncKeyState(1) < 0
        If Not Docks Is Nothing Then Docks.BarGrabbed
        grabX = x
        grabY = y
        Call SetCapture(panel.hwnd)
    ElseIf at = -2 Then
        OptionsMenu
    ElseIf at >= 0 Then
        SetHot at
        pressed = at
        Draw
    End If
End Sub

Private Sub MouseUp(ByVal button As Integer, ByVal x As Long, ByVal y As Long)
    Dim was As Long, position As ScreenPoint
    If button = 2 Then
        RaiseEvent ContextMenu
        Exit Sub
    End If
    If dragging Then
        ' A quick drag can be ahead of the clock.
        If byMouse Then
            If GetCursorPos(position) <> 0 Then DragTo position
        End If
        EndDrag
        Exit Sub
    End If
    was = pressed
    pressed = -1
    If was < 0 Then Exit Sub
    SetHot HitTest(x, y)
    Draw
    If hot = was And buttons(was).Enabled Then RaiseEvent ButtonClick(buttons(was).Key)
End Sub

' The gripper's double click floats the bar where it floated last.
Private Sub DoubleClick()
    Dim bounds As ScreenRect
    If HitTest(grabX, grabY) <> -3 Then Exit Sub
    dragging = False
    Call ReleaseCapture
    If floatX = 0 And floatY = 0 Then
        If GetWindowRect(host.hwnd, bounds) = 0 Then Exit Sub
        floatX = bounds.Left + Pixels(1500)
        floatY = bounds.Top + Pixels(1500)
    End If
    Float floatX, floatY
    TellPlaced
End Sub

Public Sub Poll()
    Dim position As ScreenPoint, corner As ScreenPoint, bounds As ScreenRect
    If GetCursorPos(position) = 0 Then Exit Sub
    If dragging Then
        If byMouse Then DragTo position
        Exit Sub
    End If
    If hot <> -1 And pressed < 0 Then
        If ClientToScreen(panel.hwnd, corner) <> 0 Then
            SetHot HitTest(position.X - corner.X, position.Y - corner.Y)
        End If
    End If
    If palette Is Nothing Or Not paneVisible Then Exit Sub
    ' The floating window was moved by its title: near an edge it docks.
    If GetAsyncKeyState(27) < 0 Then refused = True
    If GetWindowRect(palette.hwnd, bounds) = 0 Then Exit Sub
    If bounds.Left <> floatX Or bounds.Top <> floatY Then
        If atRest And GetAsyncKeyState(27) >= 0 Then refused = False
        atRest = False
        floatX = bounds.Left
        floatY = bounds.Top
    ElseIf Not atRest And GetAsyncKeyState(1) >= 0 Then
        atRest = True
        grabX = 0: grabY = 0
        If Not refused And Len(EdgeAt(position)) > 0 Then Follow position
        refused = False
        TellPlaced
    End If
End Sub

Private Sub DragTo(position As ScreenPoint)
    If Not dragged Then
        dragged = Abs(position.X - startAt.X) + Abs(position.Y - startAt.Y) > 5
    End If
    If dragged Then Follow position
End Sub

Private Sub EndDrag()
    If dragged And Not Docks Is Nothing Then Docks.BarGrabbed
    dragging = False
    Call ReleaseCapture
    If dragged Then TellPlaced
End Sub

' The edge of the owner a point is at; "" when it is at none, or when Ctrl
' keeps the bar from docking.
Private Function EdgeAt(position As ScreenPoint) As String
    Dim corner As ScreenPoint, area As ScreenRect, reach As Long
    Dim x As Long, y As Long
    If GetAsyncKeyState(17) < 0 Then Exit Function
    If ClientToScreen(host.hwnd, corner) = 0 Then Exit Function
    If GetClientRect(host.hwnd, area) = 0 Then Exit Function
    reach = Pixels(Thick)
    x = position.X - corner.X
    y = position.Y - corner.Y
    If x < -reach Or y < -reach Or x > area.Right + reach Or y > area.Bottom + reach Then
        Exit Function
    End If
    If y <= reach + Taken("top") Then
        EdgeAt = "top"
    ElseIf y >= area.Bottom - 2 * reach - Taken("bottom") Then
        EdgeAt = "bottom"
    ElseIf x <= reach + Taken("left") Then
        EdgeAt = "left"
    ElseIf x >= area.Right - reach - Taken("right") Then
        EdgeAt = "right"
    End If
End Function

' What the other bars take of an edge, in pixels: past them there is room for
' a row of its own.
Private Function Taken(ByVal at As String) As Long
    If Not Docks Is Nothing Then Taken = Pixels(Docks.DepthWithout(Me, at))
End Function

' The bar goes with the pointer: along an edge, to another one, or floating.
Private Sub Follow(position As ScreenPoint)
    Dim wanted As String, corner As ScreenPoint, place As Long, was As Long
    Dim area As ScreenRect, across As Long
    wanted = EdgeAt(position)
    If wanted = "" Then
        Float position.X - Pixels(GripSize), position.Y - Pixels(GripSize)
        Exit Sub
    End If
    Call ClientToScreen(host.hwnd, corner)
    If wanted = "left" Or wanted = "right" Then
        place = (position.Y - corner.Y) * Screen.TwipsPerPixelY - Thick
    Else
        place = (position.X - corner.X) * Screen.TwipsPerPixelX - GripSize \ 2
    End If
    If place < 0 Then place = 0
    was = Row
    If Not Docks Is Nothing And GetClientRect(host.hwnd, area) <> 0 Then
        Select Case wanted
        Case "top": across = position.Y - corner.Y
        Case "bottom": across = area.Bottom + corner.Y - position.Y
        Case "left": across = position.X - corner.X
        Case "right": across = area.Right + corner.X - position.X
        End Select
        Docks.ChooseRow Me, wanted, across * Screen.TwipsPerPixelY
    End If
    If wanted = edge And place = wantedAt And Row = was Then Exit Sub
    DockAt wanted, place
End Sub

Public Sub DockAt(ByVal wanted As String, ByVal place As Long)
    Dim previous As frmWfcBarFloat
    If Not IsEdge(wanted) Then Exit Sub
    If Not palette Is Nothing Then
        Set previous = palette
        Call SetParent(panel.hwnd, host.hwnd)
        If GetParent(panel.hwnd) <> host.hwnd Then Exit Sub
        Set previous.Bar = Nothing
        Set palette = Nothing
        Unload previous
        If dragging Then Call SetCapture(panel.hwnd)
    End If
    edge = wanted
    lastEdge = wanted
    placedEdge = ""
    wantedAt = place
    TellMoved
End Sub

Public Sub Float(ByVal x As Long, ByVal y As Long)
    If Not palette Is Nothing And x = floatX And y = floatY Then Exit Sub
    FloatAt x, y
    If palette Is Nothing Then Exit Sub
    If edge <> "float" Then
        edge = "float"
        SizePalette
        TellMoved
        If dragging Then Call SetCapture(panel.hwnd)
    End If
End Sub

Private Sub FloatAt(ByVal x As Long, ByVal y As Long)
    ' A place saved on a screen that is gone would leave the bar out of reach.
    If x > GetSystemMetrics(76) + GetSystemMetrics(78) - 40 Then x = GetSystemMetrics(76) + 80
    If y > GetSystemMetrics(77) + GetSystemMetrics(79) - 40 Then y = GetSystemMetrics(77) + 80
    If x < GetSystemMetrics(76) - 40 Then x = GetSystemMetrics(76) + 80
    If y < GetSystemMetrics(77) Then y = GetSystemMetrics(77) + 80
    floatX = x
    floatY = y
    placedEdge = ""
    atRest = True
    If palette Is Nothing Then
        Set palette = New frmWfcBarFloat
        palette.Caption = title
        palette.Move x * Screen.TwipsPerPixelX, y * Screen.TwipsPerPixelY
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
        Set palette.Bar = Me
        If UCase$(Environ$("PROCESSOR_ARCHITECTURE")) = "X86" Then
            Call SetOwner32(palette.hwnd, -8, host.hwnd)
        Else
            Call SetOwner64(palette.hwnd, -8, host.hwnd)
        End If
        SizePalette
    Else
        palette.Move x * Screen.TwipsPerPixelX, y * Screen.TwipsPerPixelY
    End If
End Sub

Private Sub SizePalette()
    Dim was As String, size As Long, outer As ScreenRect, inner As ScreenRect
    If palette Is Nothing Then Exit Sub
    was = edge
    edge = "float"
    size = FullLength()
    If GetWindowRect(palette.hwnd, outer) <> 0 And _
       GetClientRect(palette.hwnd, inner) <> 0 Then
        palette.Width = size + (outer.Right - outer.Left - inner.Right) * Screen.TwipsPerPixelX
        palette.Height = Thick + (outer.Bottom - outer.Top - inner.Bottom) * Screen.TwipsPerPixelY
    End If
    panel.Move 0, 0, size, Thick
    Arrange size
    edge = was
End Sub

' The chevron's menu: the buttons that do not fit, and which buttons the bar
' has.
Private Sub OptionsMenu()
    Dim menu As Long, choices As Long, i As Long, corner As ScreenPoint, chosen As Long
    Dim hidden As Long
    If ClientToScreen(panel.hwnd, corner) = 0 Then Exit Sub
    menu = CreatePopupMenu()
    choices = CreatePopupMenu()
    If menu = 0 Or choices = 0 Then Exit Sub
    For i = 0 To count - 1
        If Not buttons(i).Separator Then
            If buttons(i).Shown And Not buttons(i).Fits Then
                Call AppendMenu(menu, IIf(buttons(i).Enabled, 0, 1), MenuBase + i, buttons(i).Tip)
                hidden = hidden + 1
            End If
            Call AppendMenu(choices, IIf(buttons(i).Shown, 8, 0), 2 * MenuBase + i, buttons(i).Tip)
        End If
    Next i
    If hidden > 0 Then Call AppendMenu(menu, &H800, 0, "")
    Call AppendMenu(menu, &H10, choices, "&Add or Remove Buttons")
    If Upright() Then
        corner.X = corner.X + panel.ScaleWidth
        corner.Y = corner.Y + panel.ScaleHeight - Pixels(TailSize)
    Else
        corner.X = corner.X + panel.ScaleWidth - Pixels(TailSize)
        corner.Y = corner.Y + panel.ScaleHeight
    End If
    chosen = TrackPopupMenu(menu, &H100, corner.X, corner.Y, 0, host.hwnd, 0)
    Call DestroyMenu(menu)
    SetHot -1
    If chosen >= 2 * MenuBase Then
        i = chosen - 2 * MenuBase
        buttons(i).Shown = Not buttons(i).Shown
        placedEdge = ""
        TellMoved
        TellPlaced
    ElseIf chosen >= MenuBase Then
        RaiseEvent ButtonClick(buttons(chosen - MenuBase).Key)
    End If
End Sub

Public Sub Shutdown()
    Dim previous As frmWfcBarFloat
    If dragging Then Call ReleaseCapture
    dragging = False
    If Not palette Is Nothing Then
        Set previous = palette
        Call SetParent(panel.hwnd, host.hwnd)
        Set previous.Bar = Nothing
        Set palette = Nothing
        Unload previous
    End If
    Set panel = Nothing
    Set surface = Nothing
    Set host = Nothing
    Set Docks = Nothing
End Sub
