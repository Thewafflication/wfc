VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcDockHost"
Option Explicit

' Docks the panels and toolbars of a form. Each panel is a PictureBox of the
' form with its contents, and a second one inside it, along the top, for its
' header, where this library draws the title, the tabs and the close box. The
' user drags a header to another side, beside another panel, onto one to share
' its place as a tab, or out of the window to float; and drags the splitters
' between the panels. `WfcDockTree` knows the places.

' The form lays itself out: `ArrangeBars`, then `ArrangePanels`.
Public Event Arrange()
' A panel has a new size: the form places what is in it.
Public Event PanelSized(ByVal key As String)
' The user changed the layout: the time to keep `State`.
Public Event Placed()
' The right button was released over a panel's header.
Public Event ContextMenu(ByVal key As String)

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

Private Declare Function GetCursorPos Lib "user32" (position As ScreenPoint) As Long
Private Declare Function ClientToScreen Lib "user32" ( _
    ByVal hwnd As Long, position As ScreenPoint) As Long
Private Declare Function ScreenToClient Lib "user32" ( _
    ByVal hwnd As Long, position As ScreenPoint) As Long
Private Declare Function GetAsyncKeyState Lib "user32" (ByVal key As Long) As Integer
Private Declare Function CreateWindowEx Lib "user32" Alias "CreateWindowExA" ( _
    ByVal extended As Long, ByVal className As String, ByVal title As String, _
    ByVal style As Long, ByVal x As Long, ByVal y As Long, ByVal width As Long, _
    ByVal height As Long, ByVal parent As Long, ByVal menu As Long, _
    ByVal instance As Long, ByVal data As Long) As Long
Private Declare Function DestroyWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function SetLayeredWindowAttributes Lib "user32" ( _
    ByVal hwnd As Long, ByVal key As Long, ByVal alpha As Long, _
    ByVal flags As Long) As Long
Private Declare Function SetWindowPos Lib "user32" ( _
    ByVal hwnd As Long, ByVal after As Long, ByVal x As Long, ByVal y As Long, _
    ByVal width As Long, ByVal height As Long, ByVal flags As Long) As Long
Private Declare Function UpdateWindow Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function GetDC Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal hwnd As Long, ByVal dc As Long) As Long
Private Declare Function FillRect Lib "user32" ( _
    ByVal dc As Long, area As ScreenRect, ByVal brush As Long) As Long
Private Declare Function GetSysColorBrush Lib "user32" (ByVal index As Long) As Long
Private Declare Function RedrawWindow Lib "user32" ( _
    ByVal window As Long, ByVal area As Long, ByVal region As Long, _
    ByVal flags As Long) As Long

' The height of a header, in twips.
Private Const HeaderSize As Long = 300

Private owner As Object
Private WithEvents clock As Timer
Private tree As WfcDockTree
Private panes() As WfcDockPane
Private paneCount As Long
Private strips() As WfcDockSplitter
Private stripCount As Long
Private bars() As WfcCommandBar
Private barKeys() As String
Private barCount As Long
Private standard As String
Private ready As Boolean
Private arranging As Boolean
Private settling As Boolean
Private areaX As Long           ' the panels' area at the last `ArrangePanels`
Private areaY As Long
Private areaW As Long
Private areaH As Long
Private dragKey As String
Private dragByTitle As Boolean
Private refused As Boolean      ' Esc ended a drag, and the button is still down
Private dropWhat As String
Private dropAtX As Long         ' the pointer, in pixels of the screen
Private dropAtY As Long
Private mark As Long
Private stripDragged As Long    ' 0, or 1 + the splitter's index
Private stripFrom As Long
Private stripGrab As Long

Private Sub Class_Initialize()
    Set tree = New WfcDockTree
End Sub

Public Sub Attach(ByVal form As Object, Optional ByVal gap As Long = 90)
    Set owner = form
    tree.Pixel = Screen.TwipsPerPixelX
    tree.Gap = gap
    Set clock = owner.Controls.Add("VB.Timer", "wfcDockClock")
    clock.Interval = 50
    clock.Enabled = False
End Sub

' Adds a panel: the PictureBox with its contents, and the one for its header.
Public Sub AddPanel(ByVal key As String, ByVal title As String, _
                    ByVal content As PictureBox, ByVal header As PictureBox, _
                    Optional ByVal minWidth As Long = 1500, _
                    Optional ByVal minHeight As Long = 1200, _
                    Optional ByVal floatWidth As Long = 3600, _
                    Optional ByVal floatHeight As Long = 4500)
    tree.AddPanel key, title, minWidth, minHeight
    ReDim Preserve panes(0 To paneCount)
    Set panes(paneCount) = New WfcDockPane
    panes(paneCount).Attach Me, owner, key, title, content, header, floatWidth, floatHeight
    paneCount = paneCount + 1
End Sub

' Adds a toolbar that `WfcCommandBar.Attach` has prepared.
Public Sub AddBar(ByVal key As String, ByVal bar As WfcCommandBar, _
                  Optional ByVal row As Long = 0)
    ReDim Preserve bars(0 To barCount)
    ReDim Preserve barKeys(0 To barCount)
    Set bars(barCount) = bar
    barKeys(barCount) = key
    bar.Row = row
    Set bar.Docks = Me
    barCount = barCount + 1
End Sub

' The places, for the first layout: DockSide, DockBeside, DockWith.
Public Property Get Places() As WfcDockTree
    Set Places = tree
End Property

' What `Reset` goes back to is the layout as it is now.
Public Sub KeepDefault()
    standard = State
End Sub

Public Sub Reset()
    If Len(standard) = 0 Then Exit Sub
    Call Restore(standard)
    Changed
End Sub

' ---- The state of panels

Private Function PaneOf(ByVal key As String) As WfcDockPane
    Dim i As Long
    For i = 0 To paneCount - 1
        If panes(i).Key = key Then Set PaneOf = panes(i)
    Next i
End Function

' Whether the user sees the panel: open and in front of its tabs.
Public Property Get IsShown(ByVal key As String) As Boolean
    IsShown = tree.IsShown(key)
End Property

Public Property Get IsOpen(ByVal key As String) As Boolean
    IsOpen = tree.IsOpen(key)
End Property

Public Property Get IsFloating(ByVal key As String) As Boolean
    IsFloating = tree.IsFloating(key)
End Property

' Opens a panel, in front of its tabs, or closes it.
Public Sub SetOpen(ByVal key As String, ByVal value As Boolean)
    If tree.IsOpen(key) = value And (tree.IsShown(key) Or Not value) Then Exit Sub
    tree.SetOpen key, value
    Changed
End Sub

' A panel that makes no sense now is away until it does.
Public Sub SetAvailable(ByVal key As String, ByVal value As Boolean)
    tree.SetAvailable key, value
End Sub

Public Property Get IsCollapsed(ByVal side As String) As Boolean
    IsCollapsed = tree.IsCollapsed(side)
End Property

Public Property Get HasSide(ByVal side As String) As Boolean
    HasSide = tree.HasSide(side)
End Property

Public Sub SetCollapsed(ByVal side As String, ByVal value As Boolean)
    If tree.IsCollapsed(side) = value Then Exit Sub
    tree.SetCollapsed side, value
    Changed
End Sub

' Floats a docked panel, or docks a floating one where it was.
Public Sub Toggle(ByVal key As String)
    Dim corner As ScreenPoint, x As Long, y As Long, w As Long, h As Long
    If tree.IsFloating(key) Then
        tree.DockAgain key
    Else
        tree.FloatBounds key, x, y, w, h
        If w <= 0 Then
            PaneOf(key).FloatSize w, h
            Call ClientToScreen(owner.hwnd, corner)
            x = corner.X * Screen.TwipsPerPixelX + 1500
            y = corner.Y * Screen.TwipsPerPixelY + 1500
        End If
        tree.Float key, x, y, w, h
    End If
    Changed
End Sub

Private Sub Changed()
    If Not ready Then Exit Sub
    RaiseEvent Arrange
    RaiseEvent Placed
    ' Panels that moved leave the form's own ground behind.
    Call RedrawWindow(owner.hwnd, 0, 0, &H185)
End Sub

' ---- The layout as text: the panels, then each toolbar

Public Property Get State() As String
    Dim i As Long
    State = tree.State
    For i = 0 To barCount - 1
        State = State & "|" & barKeys(i) & "/" & bars(i).Row & "/" & bars(i).State
    Next i
End Property

' Takes a layout from `State`. A damaged one changes nothing and gives False.
Public Function Restore(ByVal text As String) As Boolean
    Dim parts() As String, bar() As String, i As Long, j As Long
    parts = Split(text, "|")
    If UBound(parts) < 0 Then Exit Function
    If Not tree.Restore(parts(0)) Then Exit Function
    Restore = True
    For i = 1 To UBound(parts)
        bar = Split(parts(i), "/")
        If UBound(bar) = 2 Then
            For j = 0 To barCount - 1
                If barKeys(j) = bar(0) Then
                    If Len(bar(1)) = 1 And IsNumeric(bar(1)) Then bars(j).Row = CLng(bar(1))
                    bars(j).Restore bar(2)
                End If
            Next j
        End If
    Next i
End Function

' ---- Laying out

' Places the toolbars at the edges of an area, which is then what is left.
Public Sub ArrangeBars(x As Long, y As Long, w As Long, h As Long)
    Dim depth As Long
    TidyRows "top"
    TidyRows "bottom"
    TidyRows "left"
    TidyRows "right"
    depth = EdgeDepth("top")
    PlaceRows "top", x, y, w
    y = y + depth
    h = h - depth
    depth = EdgeDepth("bottom")
    PlaceRows "bottom", x, y + h - depth, w
    h = h - depth
    depth = EdgeDepth("left")
    PlaceRows "left", x, y, h
    x = x + depth
    w = w - depth
    depth = EdgeDepth("right")
    PlaceRows "right", x + w - depth, y, h
    w = w - depth
End Sub

Private Function RowsAt(ByVal edge As String) As Long
    Dim i As Long
    For i = 0 To barCount - 1
        If bars(i).DockEdge = edge And bars(i).Row >= RowsAt Then RowsAt = bars(i).Row + 1
    Next i
End Function

' What the toolbars take of an edge.
Public Function EdgeDepth(ByVal edge As String) As Long
    If barCount > 0 Then EdgeDepth = RowsAt(edge) * bars(0).Thickness
End Function

' What the other toolbars take of it.
Public Function DepthWithout(ByVal bar As WfcCommandBar, ByVal edge As String) As Long
    Dim i As Long, rows As Long
    For i = 0 To barCount - 1
        If Not bars(i) Is bar And bars(i).DockEdge = edge And bars(i).Row >= rows Then
            rows = bars(i).Row + 1
        End If
    Next i
    DepthWithout = rows * bar.Thickness
End Function

' Numbers the rows of an edge 0, 1, 2 without holes.
Private Sub TidyRows(ByVal edge As String)
    Dim row As Long, i As Long, used As Boolean, last As Long
    last = RowsAt(edge) - 1
    For row = last To 0 Step -1
        used = False
        For i = 0 To barCount - 1
            If bars(i).DockEdge = edge And bars(i).Row = row Then used = True
        Next i
        If Not used Then
            For i = 0 To barCount - 1
                If bars(i).DockEdge = edge And bars(i).Row > row Then bars(i).Row = bars(i).Row - 1
            Next i
        End If
    Next row
End Sub

' Whether a bar goes before another one of its row. One that is dragged does
' while its start is before the other's middle.
Private Function GoesBefore(ByVal bar As WfcCommandBar, ByVal other As WfcCommandBar) As Boolean
    If bar.IsDragged Then
        GoesBefore = bar.Along < other.Along + other.WantedLength \ 2
    ElseIf other.IsDragged Then
        GoesBefore = bar.Along + bar.WantedLength \ 2 <= other.Along
    Else
        GoesBefore = bar.Along < other.Along
    End If
End Function

Private Sub PlaceRows(ByVal edge As String, ByVal x As Long, ByVal y As Long, _
                      ByVal length As Long)
    Dim row As Long, i As Long, j As Long, n As Long, k As Long, total As Long
    Dim ids() As Long, sizes() As Long, at() As Long, least As Long, limit As Long
    If barCount = 0 Then Exit Sub
    For row = 0 To RowsAt(edge) - 1
        ReDim ids(0 To barCount)
        ReDim sizes(0 To barCount)
        ReDim at(0 To barCount)
        n = 0
        total = 0
        ' In the order of the places wanted.
        For i = 0 To barCount - 1
            If bars(i).DockEdge = edge And bars(i).Row = row Then
                j = n
                Do While j > 0
                    If Not GoesBefore(bars(i), bars(ids(j - 1))) Then Exit Do
                    ids(j) = ids(j - 1)
                    j = j - 1
                Loop
                ids(j) = i
                n = n + 1
            End If
        Next i
        For i = 0 To n - 1
            sizes(i) = bars(ids(i)).WantedLength
            total = total + sizes(i)
        Next i
        ' Too long together: the last ones leave buttons to their chevrons.
        For i = n - 1 To 0 Step -1
            least = bars(ids(i)).LeastLength
            If total > length And sizes(i) > least Then
                k = total - length
                If k > sizes(i) - least Then k = sizes(i) - least
                sizes(i) = sizes(i) - k
                total = total - k
            End If
        Next i
        limit = 0
        For i = 0 To n - 1
            at(i) = bars(ids(i)).Along
            If at(i) < limit Then at(i) = limit
            limit = at(i) + sizes(i)
        Next i
        limit = length
        For i = n - 1 To 0 Step -1
            If at(i) > limit - sizes(i) Then at(i) = limit - sizes(i)
            limit = at(i)
        Next i
        For i = 0 To n - 1
            If settling Then bars(ids(i)).SettleAt at(i)
            k = row * bars(0).Thickness
            If edge = "left" Or edge = "right" Then
                bars(ids(i)).PlaceAt x + k, y + at(i), sizes(i)
            Else
                bars(ids(i)).PlaceAt x + at(i), y + k, sizes(i)
            End If
        Next i
    Next row
End Sub

' The row a toolbar goes to when it is dragged to an edge, `across` twips
' into the window. Beyond the last row it gets a new one, and so it does
' outside the window, before the first.
Public Sub ChooseRow(ByVal bar As WfcCommandBar, ByVal edge As String, ByVal across As Long)
    Dim i As Long, alone As Boolean, row As Long, rows As Long, was As Long
    rows = RowsAt(edge)
    was = -1
    If bar.DockEdge = edge Then was = bar.Row
    alone = was >= 0
    For i = 0 To barCount - 1
        If Not bars(i) Is bar And bars(i).DockEdge = edge And bars(i).Row = was Then alone = False
    Next i
    row = Int(across / bar.Thickness)
    If edge = "bottom" Or edge = "right" Then row = rows - 1 - row
    If row > rows Then row = rows
    If row = rows And alone And was = rows - 1 Then row = was
    If row < 0 Then
        row = 0
        If was = 0 And alone Then Exit Sub
        For i = 0 To barCount - 1
            If bars(i).DockEdge = edge Then bars(i).Row = bars(i).Row + 1
        Next i
    End If
    bar.Row = row
End Sub

' For the toolbars: one moved, one was let go, one wants the clock.
Public Sub BarMoved()
    If ready Then RaiseEvent Arrange
End Sub

' The toolbars of a row want the places they have now.
Public Sub BarGrabbed()
    settling = True
    RaiseEvent Arrange
    settling = False
End Sub

Public Sub BarPlaced()
    If ready Then RaiseEvent Placed
End Sub

Public Sub Wake()
    If Not clock Is Nothing Then clock.Enabled = True
End Sub

' Places the panels and splitters in an area. `CentreBounds` is then the part
' for the form's own controls.
Public Sub ArrangePanels(ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long)
    Dim i As Long, n As Long, a As Long, b As Long, c As Long, d As Long, key As String
    If arranging Or owner Is Nothing Then Exit Sub
    arranging = True
    areaX = x
    areaY = y
    areaW = w
    areaH = h
    tree.Arrange x, y, w, h
    For i = 0 To paneCount - 1
        key = panes(i).Key
        If tree.IsFloating(key) Then
            tree.FloatBounds key, a, b, c, d
            panes(i).FloatAt a, b, c, d, tree.IsShown(key)
        Else
            panes(i).Dock
            If tree.IsShown(key) Then
                tree.PanelBounds key, a, b, c, d
                panes(i).Place a, b, c, d, tree.TabsOf(key)
            Else
                panes(i).Away
            End If
        End If
    Next i
    n = tree.SplitterTotal
    Do While stripCount < n
        ReDim Preserve strips(0 To stripCount)
        Set strips(stripCount) = New WfcDockSplitter
        strips(stripCount).Attach Me, stripCount, _
            owner.Controls.Add("VB.PictureBox", "wfcSplitter" & stripCount)
        stripCount = stripCount + 1
    Loop
    For i = 0 To stripCount - 1
        If i < n Then
            tree.SplitterBounds i, a, b, c, d
            strips(i).Place a, b, c, d, tree.SplitsAcross(i)
        Else
            strips(i).Away
        End If
    Next i
    arranging = False
    ready = True
    If NeedsClock() Then clock.Enabled = True
End Sub

Public Sub CentreBounds(x As Long, y As Long, w As Long, h As Long)
    tree.CentreBounds x, y, w, h
End Sub

Public Property Get HeaderHeight() As Long
    HeaderHeight = HeaderSize
End Property

Public Function TitleOf(ByVal key As String) As String
    TitleOf = tree.TitleOf(key)
End Function

' ---- For the panels

Public Sub PanelResized(ByVal key As String)
    RaiseEvent PanelSized(key)
End Sub

Public Sub PanelMenu(ByVal key As String)
    RaiseEvent ContextMenu(key)
End Sub

Public Sub BringForward(ByVal key As String)
    If tree.IsShown(key) Then Exit Sub
    tree.Activate key
    Changed
End Sub

' A floating window has another place or size.
Public Sub FloatMoved(ByVal key As String, ByVal x As Long, ByVal y As Long, _
                      ByVal w As Long, ByVal h As Long)
    If tree.IsFloating(key) Then tree.Float key, x, y, w, h
End Sub

' ---- Dragging a panel. The pointer is in pixels of the screen.

Public Property Get Dragging() As Boolean
    Dragging = Len(dragKey) > 0
End Property

Public Sub BeginDrag(ByVal key As String, ByVal byTitle As Boolean)
    dragKey = key
    dragByTitle = byTitle
    dropWhat = "stay"
    Wake
End Sub

Public Sub DragTo(ByVal x As Long, ByVal y As Long)
    Dim at As ScreenPoint, corner As ScreenPoint, w As Long, h As Long, i As Long
    Dim words() As String, a As Long, b As Long, c As Long, d As Long, px As Long, py As Long
    If Len(dragKey) = 0 Then Exit Sub
    dropAtX = x
    dropAtY = y
    at.X = x
    at.Y = y
    px = Screen.TwipsPerPixelX
    py = Screen.TwipsPerPixelY
    Call ScreenToClient(owner.hwnd, at)
    dropWhat = tree.DropAt(dragKey, at.X * px, at.Y * py, HeaderSize)
    If GetAsyncKeyState(17) < 0 Then dropWhat = ""
    words = Split(dropWhat & " ", " ")
    If words(0) = "with" Then
        ' Onto a tab: before it.
        tree.PanelBounds words(1), a, b, c, d
        If at.Y * py < b + HeaderSize Then
            For i = 0 To paneCount - 1
                If panes(i).Key = words(1) Then
                    words(0) = panes(i).TabAt(at.X - a \ px)
                    If Len(words(0)) > 0 And words(0) <> words(1) Then
                        dropWhat = dropWhat & " " & words(0)
                    ElseIf words(0) = words(1) And InStr(" " & tree.TabsOf(words(1)) & " ", _
                                                         " " & dragKey & " ") = 0 Then
                        dropWhat = dropWhat & " " & words(0)
                    End If
                End If
            Next i
        ElseIf InStr(" " & tree.TabsOf(words(1)) & " ", " " & dragKey & " ") > 0 Then
            dropWhat = "stay"
        End If
    End If
    If Len(dropWhat) = 0 Then
        If dragByTitle Then HideMark: Exit Sub
        PaneOf(dragKey).FloatSize w, h
        ShowMark x - 600 \ px, y - 150 \ py, w \ px, h \ py
    Else
        Call ClientToScreen(owner.hwnd, corner)
        ShowMark corner.X + tree.DropX \ px, corner.Y + tree.DropY \ py, _
                 tree.DropW \ px, tree.DropH \ py
    End If
End Sub

' What letting the panel go now does; for the panel's `Tag`.
Public Property Get DropTarget() As String
    If Len(dragKey) > 0 Then DropTarget = IIf(Len(dropWhat) = 0, "float", dropWhat)
End Property

Public Sub EndDrag(ByVal accept As Boolean)
    Dim key As String, w As Long, h As Long
    key = dragKey
    dragKey = ""
    HideMark
    If Len(key) = 0 Or Not accept Or dropWhat = "stay" Then Exit Sub
    If Len(dropWhat) > 0 Then
        tree.Drop key, dropWhat
    ElseIf Not dragByTitle Then
        PaneOf(key).FloatSize w, h
        tree.Float key, dropAtX * Screen.TwipsPerPixelX - 600, _
                   dropAtY * Screen.TwipsPerPixelY - 150, w, h
    End If
    Changed
End Sub

' The place a panel or splitter would take, as a see-through sheet above everything.
Private Sub ShowMark(ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long)
    Dim dc As Long, area As ScreenRect
    If mark = 0 Then
        mark = CreateWindowEx(&H80800A0, "STATIC", "", &H80000000, x, y, w, h, _
                              owner.hwnd, 0, 0, 0)
        If mark = 0 Then Exit Sub
        Call SetLayeredWindowAttributes(mark, 0, 90, 2)
    End If
    Call SetWindowPos(mark, 0, x, y, w, h, &H50)
    Call UpdateWindow(mark)
    area.Right = w
    area.Bottom = h
    dc = GetDC(mark)
    Call FillRect(dc, area, GetSysColorBrush(13))
    Call ReleaseDC(mark, dc)
End Sub

Private Sub HideMark()
    If mark <> 0 Then Call DestroyWindow(mark)
    mark = 0
End Sub

' ---- Dragging a splitter

Public Sub BeginSplit(ByVal index As Long, ByVal x As Long, ByVal y As Long)
    stripDragged = index + 1
    stripFrom = StripPlace(index)
    stripGrab = IIf(tree.SplitsAcross(index), x * Screen.TwipsPerPixelX, _
                                              y * Screen.TwipsPerPixelY)
    Wake
End Sub

Private Function StripPlace(ByVal index As Long) As Long
    Dim x As Long, y As Long, w As Long, h As Long
    tree.SplitterBounds index, x, y, w, h
    StripPlace = IIf(tree.SplitsAcross(index), x, y)
End Function

Public Sub SplitTo(ByVal x As Long, ByVal y As Long)
    Dim index As Long, at As Long, corner As ScreenPoint
    Dim a As Long, b As Long, c As Long, d As Long
    If stripDragged = 0 Then Exit Sub
    index = stripDragged - 1
    at = IIf(tree.SplitsAcross(index), x * Screen.TwipsPerPixelX, _
                                       y * Screen.TwipsPerPixelY)
    tree.MoveSplitter index, stripFrom + at - stripGrab - StripPlace(index)
    ' Laying the form out takes too long to do for each step of the pointer: a
    ' line shows the place until the button is let go.
    Call ClientToScreen(owner.hwnd, corner)
    tree.SplitterBounds index, a, b, c, d
    ShowMark corner.X + a \ Screen.TwipsPerPixelX, corner.Y + b \ Screen.TwipsPerPixelY, _
             c \ Screen.TwipsPerPixelX, d \ Screen.TwipsPerPixelY
End Sub

' Where the splitter that is dragged would go; for its `Tag`.
Public Property Get SplitTarget() As Long
    If stripDragged > 0 Then SplitTarget = StripPlace(stripDragged - 1)
End Property

Public Sub EndSplit(ByVal accept As Boolean)
    Dim index As Long
    If stripDragged = 0 Then Exit Sub
    index = stripDragged - 1
    If Not accept Then tree.MoveSplitter index, stripFrom - StripPlace(index)
    stripDragged = 0
    HideMark
    If Not accept Or StripPlace(index) = stripFrom Then Exit Sub
    RaiseEvent Arrange
    RaiseEvent Placed
End Sub

' A double click on the edge of a side puts the side away.
Public Sub CollapseAt(ByVal index As Long)
    If Len(tree.SideOfSplitter(index)) > 0 Then SetCollapsed tree.SideOfSplitter(index), True
End Sub

' ---- The clock: Esc, toolbars and floating windows moved by their titles

Private Function NeedsClock() As Boolean
    Dim i As Long
    NeedsClock = Len(dragKey) > 0 Or stripDragged > 0
    For i = 0 To barCount - 1
        If bars(i).NeedsPoll Then NeedsClock = True
    Next i
    For i = 0 To paneCount - 1
        If panes(i).Floats Then NeedsClock = True
    Next i
End Function

Private Sub clock_Timer()
    Dim i As Long, held As Boolean, position As ScreenPoint
    If owner Is Nothing Then Exit Sub
    held = GetAsyncKeyState(1) < 0
    If Not held Then refused = False
    If GetAsyncKeyState(27) < 0 Then
        ' Windows puts a window back that its title moved: no new drag.
        If held Then refused = True
        EndDrag False
        EndSplit False
    End If
    For i = 0 To barCount - 1
        bars(i).Poll
    Next i
    For i = 0 To paneCount - 1
        If panes(i).Floats Then
            If panes(i).WindowMoved() Then
                If held And Len(dragKey) = 0 And Not refused Then BeginDrag panes(i).Key, True
                If Not held And Len(dragKey) = 0 Then RaiseEvent Placed
            End If
        End If
    Next i
    If Len(dragKey) > 0 And dragByTitle Then
        If held Then
            If GetCursorPos(position) <> 0 Then DragTo position.X, position.Y
        Else
            EndDrag True
        End If
    End If
    clock.Enabled = NeedsClock()
End Sub

' Before the form unloads: floating windows go, and nothing calls it again.
Public Sub Shutdown()
    Dim i As Long
    If owner Is Nothing Then Exit Sub
    ready = False
    clock.Enabled = False
    HideMark
    For i = 0 To paneCount - 1
        panes(i).Shutdown
    Next i
    For i = 0 To stripCount - 1
        strips(i).Shutdown
    Next i
    For i = 0 To barCount - 1
        Set bars(i).Docks = Nothing
        bars(i).Shutdown
        Set bars(i) = Nothing
    Next i
    barCount = 0
    paneCount = 0
    stripCount = 0
    Set clock = Nothing
    Set owner = Nothing
End Sub
