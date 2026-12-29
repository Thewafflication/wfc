VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcDockTree"
Option Explicit

' Where the panels of a window go: a tree of rows and columns whose leaves are
' groups of panels that share a place as tabs, and one centre, the owner's own
' area, which takes the room the others leave. It only counts: it knows no
' windows, so it can be tested without any. Sizes are in twips.
'
' A panel that is closed, floating or unavailable keeps its place in the tree
' and takes no room.

Private Const RowNode As Long = 1
Private Const ColumnNode As Long = 2
Private Const GroupNode As Long = 3
Private Const CentreNode As Long = 4

Private Type TreeNode
    Kind As Long            ' 0: not used
    Size As Long            ' the size wanted along the parent's direction
    Parent As Long
    First As Long
    Following As Long
    Panels As String        ' "+files+watches+"
    Active As String
    X As Long
    Y As Long
    W As Long
    H As Long
    Shown As Boolean
End Type

Private Type PanelInfo
    Key As String
    Title As String
    MinWidth As Long
    MinHeight As Long
    Open As Boolean
    Available As Boolean
    Floating As Boolean
    X As Long
    Y As Long
    W As Long
    H As Long
End Type

Private Type SplitterInfo
    Before As Long
    After As Long
    X As Long
    Y As Long
    W As Long
    H As Long
End Type

' The size of one pixel, the gap between panels, and the least the centre has.
Public Pixel As Long
Public Gap As Long
Public CentreMinWidth As Long
Public CentreMinHeight As Long

' Where a panel dropped at the point last asked for (`DropAt`) would go.
Public DropX As Long
Public DropY As Long
Public DropW As Long
Public DropH As Long

Private nodes() As TreeNode
Private nodeCount As Long
Private root As Long
Private panels() As PanelInfo
Private panelCount As Long
Private splitters() As SplitterInfo
Private splitterCount As Long
Private collapsed As String     ' "+left+bottom+"
Private areaX As Long
Private areaY As Long
Private areaW As Long
Private areaH As Long

Private Sub Class_Initialize()
    Pixel = 15
    Gap = 90
    CentreMinWidth = 2400
    CentreMinHeight = 1500
    Clear
End Sub

Private Sub Clear()
    nodeCount = 0
    ReDim nodes(0 To 0)
    root = NewNode(CentreNode, 0)
    collapsed = "+"
End Sub

' ---- Nodes

Private Function NewNode(ByVal kind As Long, ByVal size As Long) As Long
    Dim i As Long, blank As TreeNode
    For i = 1 To nodeCount
        If nodes(i).Kind = 0 Then Exit For
    Next i
    If i > nodeCount Then
        nodeCount = i
        ReDim Preserve nodes(0 To nodeCount)
    End If
    nodes(i) = blank
    nodes(i).Kind = kind
    nodes(i).Size = size
    If kind = GroupNode Then nodes(i).Panels = "+"
    NewNode = i
End Function

Private Sub AddAfter(ByVal parent As Long, ByVal previous As Long, ByVal node As Long)
    nodes(node).Parent = parent
    If previous = 0 Then
        nodes(node).Following = nodes(parent).First
        nodes(parent).First = node
    Else
        nodes(node).Following = nodes(previous).Following
        nodes(previous).Following = node
    End If
End Sub

Private Function PreviousOf(ByVal node As Long) As Long
    Dim at As Long
    If nodes(node).Parent = 0 Then Exit Function
    at = nodes(nodes(node).Parent).First
    Do While at <> node
        PreviousOf = at
        at = nodes(at).Following
    Loop
End Function

Private Sub Detach(ByVal node As Long)
    Dim previous As Long, parent As Long
    parent = nodes(node).Parent
    If parent = 0 Then Exit Sub
    previous = PreviousOf(node)
    If previous = 0 Then
        nodes(parent).First = nodes(node).Following
    Else
        nodes(previous).Following = nodes(node).Following
    End If
    nodes(node).Parent = 0
    nodes(node).Following = 0
End Sub

' Puts another node in a node's place.
Private Sub PutInPlaceOf(ByVal node As Long, ByVal other As Long)
    Dim previous As Long, parent As Long
    parent = nodes(node).Parent
    previous = PreviousOf(node)
    nodes(other).Size = nodes(node).Size
    If parent = 0 Then
        root = other
        nodes(other).Parent = 0
        nodes(other).Following = 0
    Else
        Detach node
        AddAfter parent, previous, other
    End If
End Sub

Private Function HoldsCentre(ByVal node As Long) As Boolean
    Dim at As Long
    If nodes(node).Kind = CentreNode Then HoldsCentre = True: Exit Function
    at = nodes(node).First
    Do While at <> 0
        If HoldsCentre(at) Then HoldsCentre = True: Exit Function
        at = nodes(at).Following
    Loop
End Function

' Takes out empty groups, splits of one, and splits inside one of their kind.
Private Sub Tidy(ByVal node As Long)
    Dim at As Long, after As Long, child As Long, previous As Long, size As Long
    If nodes(node).Kind > ColumnNode Then Exit Sub
    at = nodes(node).First
    Do While at <> 0
        after = nodes(at).Following
        Tidy at
        at = after
    Loop
    at = nodes(node).First
    Do While at <> 0
        after = nodes(at).Following
        If nodes(at).Kind = GroupNode And nodes(at).Panels = "+" Then
            Detach at
            nodes(at).Kind = 0
        ElseIf nodes(at).Kind = nodes(node).Kind Then
            previous = at
            Do While nodes(at).First <> 0
                child = nodes(at).First
                Detach child
                AddAfter node, previous, child
                previous = child
            Loop
            Detach at
            nodes(at).Kind = 0
        End If
        at = after
    Loop
    child = nodes(node).First
    If child = 0 Then Exit Sub
    If nodes(child).Following = 0 Then
        size = nodes(node).Size
        Detach child
        PutInPlaceOf node, child
        nodes(child).Size = size
        nodes(node).Kind = 0
    End If
End Sub

' ---- Panels

Public Sub AddPanel(ByVal key As String, ByVal title As String, _
                    Optional ByVal minWidth As Long = 1500, _
                    Optional ByVal minHeight As Long = 1200)
    ReDim Preserve panels(0 To panelCount)
    panels(panelCount).Key = key
    panels(panelCount).Title = title
    panels(panelCount).MinWidth = minWidth
    panels(panelCount).MinHeight = minHeight
    panels(panelCount).Open = True
    panels(panelCount).Available = True
    panelCount = panelCount + 1
End Sub

Public Property Get Count() As Long
    Count = panelCount
End Property

Public Property Get KeyAt(ByVal index As Long) As String
    KeyAt = panels(index).Key
End Property

Private Function PanelIndex(ByVal key As String) As Long
    Dim i As Long
    PanelIndex = -1
    For i = 0 To panelCount - 1
        If panels(i).Key = key Then PanelIndex = i: Exit Function
    Next i
End Function

Public Function TitleOf(ByVal key As String) As String
    If PanelIndex(key) >= 0 Then TitleOf = panels(PanelIndex(key)).Title
End Function

Private Function GroupOf(ByVal key As String) As Long
    Dim i As Long
    For i = 1 To nodeCount
        If nodes(i).Kind = GroupNode Then
            If InStr(nodes(i).Panels, "+" & key & "+") > 0 Then GroupOf = i: Exit Function
        End If
    Next i
End Function

Private Function TakesRoom(ByVal index As Long) As Boolean
    TakesRoom = panels(index).Open And panels(index).Available And _
                Not panels(index).Floating
End Function

Public Property Get IsOpen(ByVal key As String) As Boolean
    If PanelIndex(key) >= 0 Then IsOpen = panels(PanelIndex(key)).Open
End Property

Public Property Get IsFloating(ByVal key As String) As Boolean
    If PanelIndex(key) >= 0 Then IsFloating = panels(PanelIndex(key)).Floating
End Property

' Whether the user can see the panel: open, and in front of its tabs.
Public Property Get IsShown(ByVal key As String) As Boolean
    Dim i As Long, group As Long
    i = PanelIndex(key)
    If i < 0 Then Exit Property
    If panels(i).Floating Then
        IsShown = panels(i).Open And panels(i).Available
    ElseIf TakesRoom(i) Then
        group = GroupOf(key)
        If group <> 0 Then IsShown = GroupShown(group) And FrontOf(group) = key
    End If
End Property

' A panel that makes no sense now takes no room, but stays open for later.
Public Sub SetAvailable(ByVal key As String, ByVal value As Boolean)
    If PanelIndex(key) >= 0 Then panels(PanelIndex(key)).Available = value
End Sub

Public Sub SetOpen(ByVal key As String, ByVal value As Boolean)
    Dim i As Long
    i = PanelIndex(key)
    If i < 0 Then Exit Sub
    panels(i).Open = value
    If value And Not panels(i).Floating Then Activate key
End Sub

' Brings the panel in front of its tabs, on a side that is not collapsed.
Public Sub Activate(ByVal key As String)
    Dim group As Long
    group = GroupOf(key)
    If group = 0 Then Exit Sub
    nodes(group).Active = key
    SetCollapsed SideOf(group), False
End Sub

Private Function PanelsIn(ByVal group As Long) As String()
    PanelsIn = Split(Mid$(nodes(group).Panels, 2, Len(nodes(group).Panels) - 2), "+")
End Function

Private Function FrontOf(ByVal group As Long) As String
    Dim keys() As String, i As Long
    If nodes(group).Panels = "+" Then Exit Function
    keys = PanelsIn(group)
    For i = 0 To UBound(keys)
        If TakesRoom(PanelIndex(keys(i))) Then
            If Len(FrontOf) = 0 Or keys(i) = nodes(group).Active Then FrontOf = keys(i)
        End If
    Next i
End Function

' The panels that share a panel's place now, in the order of their tabs.
Public Function TabsOf(ByVal key As String) As String
    Dim keys() As String, i As Long, group As Long
    group = GroupOf(key)
    If group = 0 Then Exit Function
    If IsFloating(key) Then TabsOf = key: Exit Function
    keys = PanelsIn(group)
    For i = 0 To UBound(keys)
        If TakesRoom(PanelIndex(keys(i))) Then
            If Len(TabsOf) > 0 Then TabsOf = TabsOf & " "
            TabsOf = TabsOf & keys(i)
        End If
    Next i
End Function

' ---- Sides

' The side of the centre a node is on.
Private Function SideOf(ByVal node As Long) As String
    Dim parent As Long, at As Long, before As Boolean
    parent = nodes(node).Parent
    Do While parent <> 0
        If HoldsCentre(parent) And Not HoldsCentre(node) Then
            before = True
            at = nodes(parent).First
            Do While at <> node
                If HoldsCentre(at) Then before = False
                at = nodes(at).Following
            Loop
            If nodes(parent).Kind = RowNode Then
                SideOf = IIf(before, "left", "right")
            Else
                SideOf = IIf(before, "top", "bottom")
            End If
            Exit Function
        End If
        node = parent
        parent = nodes(node).Parent
    Loop
End Function

Public Function SideOfPanel(ByVal key As String) As String
    If GroupOf(key) <> 0 Then SideOfPanel = SideOf(GroupOf(key))
End Function

Public Property Get IsCollapsed(ByVal side As String) As Boolean
    IsCollapsed = InStr(collapsed, "+" & side & "+") > 0
End Property

Public Sub SetCollapsed(ByVal side As String, ByVal value As Boolean)
    If Len(side) = 0 Or IsCollapsed(side) = value Then Exit Sub
    If value Then
        collapsed = collapsed & side & "+"
    Else
        collapsed = Replace(collapsed, "+" & side & "+", "+")
    End If
End Sub

' Whether a side has panels that show when it is not collapsed.
Public Property Get HasSide(ByVal side As String) As Boolean
    Dim i As Long
    For i = 1 To nodeCount
        If nodes(i).Kind = GroupNode Then
            If Len(FrontOf(i)) > 0 And SideOf(i) = side Then HasSide = True: Exit Property
        End If
    Next i
End Property

Private Function GroupShown(ByVal group As Long) As Boolean
    If Len(FrontOf(group)) > 0 Then GroupShown = Not IsCollapsed(SideOf(group))
End Function

' ---- Moving panels

Private Sub TakeOut(ByVal key As String)
    Dim group As Long
    group = GroupOf(key)
    If group = 0 Then Exit Sub
    nodes(group).Panels = Replace(nodes(group).Panels, "+" & key & "+", "+")
    If nodes(group).Active = key Then nodes(group).Active = ""
End Sub

Private Function ExtentOf(ByVal node As Long, ByVal kind As Long) As Long
    ExtentOf = IIf(kind = RowNode, nodes(node).W, nodes(node).H)
End Function

' Puts a node beside another one: left, right, above or below.
Private Sub PutBeside(ByVal node As Long, ByVal target As Long, ByVal where As String, _
                      ByVal size As Long)
    Dim kind As Long, before As Boolean, split As Long, half As Long
    kind = IIf(where = "left" Or where = "right", RowNode, ColumnNode)
    before = where = "left" Or where = "above"
    half = (ExtentOf(target, kind) - Gap) \ 2
    If half < 600 Then half = 600
    split = nodes(target).Parent
    If split <> 0 Then
        If nodes(split).Kind <> kind Then split = 0
    End If
    If split = 0 Then
        split = NewNode(kind, 0)
        PutInPlaceOf target, split
        AddAfter split, 0, target
        nodes(target).Size = ExtentOf(target, kind)
    End If
    If size <= 0 Then size = half
    nodes(node).Size = size
    If Not HoldsCentre(target) And ExtentOf(target, kind) > 0 Then nodes(target).Size = half
    AddAfter split, IIf(before, PreviousOf(target), target), node
End Sub

Private Function GroupFor(ByVal key As String) As Long
    GroupFor = NewNode(GroupNode, 0)
    nodes(GroupFor).Panels = "+" & key & "+"
    nodes(GroupFor).Active = key
End Function

Private Sub Settle(ByVal key As String)
    Dim i As Long
    i = PanelIndex(key)
    panels(i).Floating = False
    panels(i).Open = True
    Tidy root
    Activate key
End Sub

Private Function KindOfWhere(ByVal where As String) As String
    Select Case where
    Case "top": KindOfWhere = "above"
    Case "bottom": KindOfWhere = "below"
    Case Else: KindOfWhere = where
    End Select
End Function

' Docks a panel along a whole side: left, right, top or bottom.
Public Sub DockSide(ByVal key As String, ByVal side As String, _
                    Optional ByVal size As Long = 0)
    If PanelIndex(key) < 0 Then Exit Sub
    If size <= 0 Then size = IIf(side = "left" Or side = "right", 3000, 2400)
    TakeOut key
    PutBeside GroupFor(key), root, KindOfWhere(side), size
    Settle key
End Sub

' Docks a panel beside another one, or beside the centre (other = "").
Public Sub DockBeside(ByVal key As String, ByVal other As String, _
                      ByVal where As String, Optional ByVal size As Long = 0)
    Dim target As Long, i As Long
    If PanelIndex(key) < 0 Then Exit Sub
    If Len(other) = 0 Then
        For i = 1 To nodeCount
            If nodes(i).Kind = CentreNode Then target = i
        Next i
        If size <= 0 Then size = IIf(where = "left" Or where = "right", 3000, 2400)
    Else
        target = GroupOf(other)
    End If
    If target = 0 Then Exit Sub
    If nodes(target).Panels = "+" & key & "+" Then Settle key: Exit Sub
    TakeOut key
    PutBeside GroupFor(key), target, KindOfWhere(where), size
    Settle key
End Sub

' Adds a panel to another one's tabs, before the tab `ahead` if that is given.
Public Sub DockWith(ByVal key As String, ByVal other As String, _
                    Optional ByVal ahead As String = "")
    Dim group As Long
    group = GroupOf(other)
    If PanelIndex(key) < 0 Or group = 0 Then Exit Sub
    If ahead = key Then Settle key: Exit Sub
    If GroupOf(key) <> group Or nodes(group).Panels <> "+" & key & "+" Then
        TakeOut key
        If Len(ahead) > 0 And InStr(nodes(group).Panels, "+" & ahead & "+") > 0 Then
            nodes(group).Panels = Replace(nodes(group).Panels, "+" & ahead & "+", _
                                          "+" & key & "+" & ahead & "+")
        Else
            nodes(group).Panels = nodes(group).Panels & key & "+"
        End If
    End If
    Settle key
End Sub

' The panel leaves for a window of its own. Its place in the tree stays, for
' when it comes back.
Public Sub Float(ByVal key As String, ByVal x As Long, ByVal y As Long, _
                 ByVal w As Long, ByVal h As Long)
    Dim i As Long
    i = PanelIndex(key)
    If i < 0 Then Exit Sub
    panels(i).Floating = True
    panels(i).Open = True
    panels(i).X = x
    panels(i).Y = y
    panels(i).W = w
    panels(i).H = h
End Sub

Public Sub DockAgain(ByVal key As String)
    If PanelIndex(key) >= 0 Then Settle key
End Sub

Public Sub FloatBounds(ByVal key As String, x As Long, y As Long, w As Long, h As Long)
    Dim i As Long
    i = PanelIndex(key)
    If i < 0 Then Exit Sub
    x = panels(i).X
    y = panels(i).Y
    w = panels(i).W
    h = panels(i).H
End Sub

' ---- Rectangles

Private Function MinOf(ByVal node As Long, ByVal kind As Long) As Long
    Dim at As Long, keys() As String, i As Long, need As Long, n As Long
    Select Case nodes(node).Kind
    Case CentreNode
        MinOf = IIf(kind = RowNode, CentreMinWidth, CentreMinHeight)
    Case GroupNode
        keys = PanelsIn(node)
        For i = 0 To UBound(keys)
            n = PanelIndex(keys(i))
            If TakesRoom(n) Then
                need = IIf(kind = RowNode, panels(n).MinWidth, panels(n).MinHeight)
                If need > MinOf Then MinOf = need
            End If
        Next i
    Case Else
        at = nodes(node).First
        Do While at <> 0
            If nodes(at).Shown Then
                need = MinOf(at, kind)
                If nodes(node).Kind = kind Then
                    If n > 0 Then MinOf = MinOf + Gap
                    MinOf = MinOf + need
                    n = n + 1
                ElseIf need > MinOf Then
                    MinOf = need
                End If
            End If
            at = nodes(at).Following
        Loop
    End Select
End Function

Private Function MarkShown(ByVal node As Long) As Boolean
    Dim at As Long
    Select Case nodes(node).Kind
    Case CentreNode: MarkShown = True
    Case GroupNode: MarkShown = GroupShown(node)
    Case Else
        at = nodes(node).First
        Do While at <> 0
            If MarkShown(at) Then MarkShown = True
            at = nodes(at).Following
        Loop
    End Select
    nodes(node).Shown = MarkShown
End Function

Private Function OnPixel(ByVal size As Double) As Long
    OnPixel = Int(size / Pixel + 0.5) * Pixel
End Function

' Computes every place for this area of the window.
Public Sub Arrange(ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long)
    areaX = x
    areaY = y
    areaW = w
    areaH = h
    splitterCount = 0
    ReDim splitters(0 To nodeCount)
    Call MarkShown(root)
    Lay root, x, y, w, h
End Sub

Private Sub Lay(ByVal node As Long, ByVal x As Long, ByVal y As Long, _
                ByVal w As Long, ByVal h As Long)
    Dim at As Long, n As Long, i As Long, kind As Long, room As Long, total As Double
    Dim least As Double, spare As Double, centre As Long, place As Long, share As Double
    Dim ids() As Long, sizes() As Double, mins() As Double, across As Boolean
    nodes(node).X = x
    nodes(node).Y = y
    nodes(node).W = w
    nodes(node).H = h
    kind = nodes(node).Kind
    If kind > ColumnNode Then Exit Sub
    across = kind = RowNode
    ReDim ids(0 To nodeCount)
    ReDim sizes(0 To nodeCount)
    ReDim mins(0 To nodeCount)
    centre = -1
    at = nodes(node).First
    Do While at <> 0
        If nodes(at).Shown Then
            ids(n) = at
            mins(n) = MinOf(at, kind)
            sizes(n) = nodes(at).Size
            If sizes(n) < mins(n) Then sizes(n) = mins(n)
            If HoldsCentre(at) Then centre = n: sizes(n) = 0
            least = least + mins(n)
            total = total + sizes(n)
            n = n + 1
        End If
        at = nodes(at).Following
    Loop
    If n = 0 Then Exit Sub
    room = IIf(across, w, h) - Gap * (n - 1)
    If room < n * Pixel Then room = n * Pixel
    If least >= room Then
        ' Too small for all: each gives way by the same share.
        For i = 0 To n - 1
            sizes(i) = mins(i) * room / IIf(least > 0, least, 1)
        Next i
    ElseIf centre >= 0 Then
        ' The centre has what is left; the others shrink for its least size.
        spare = room - mins(centre)
        If total > spare Then
            share = (spare - (least - mins(centre))) / (total - (least - mins(centre)))
            total = 0
            For i = 0 To n - 1
                If i <> centre Then
                    sizes(i) = mins(i) + (sizes(i) - mins(i)) * share
                    total = total + sizes(i)
                End If
            Next i
        End If
        sizes(centre) = room - total
    Else
        ' No centre here: all share the room by what they want.
        share = (room - least) / IIf(total > least, total - least, 1)
        For i = 0 To n - 1
            If total > least Then
                sizes(i) = mins(i) + (sizes(i) - mins(i)) * share
            Else
                sizes(i) = mins(i) + (room - least) / n
            End If
        Next i
    End If
    total = 0
    For i = 0 To n - 1
        place = OnPixel(total) + i * Gap
        total = total + sizes(i)
        room = OnPixel(total) + i * Gap - place
        If i = n - 1 Then room = IIf(across, w, h) - place
        If across Then
            Lay ids(i), x + place, y, room, h
        Else
            Lay ids(i), x, y + place, w, room
        End If
        If i > 0 Then
            splitters(splitterCount).Before = ids(i - 1)
            splitters(splitterCount).After = ids(i)
            splitters(splitterCount).X = IIf(across, x + place - Gap, x)
            splitters(splitterCount).Y = IIf(across, y, y + place - Gap)
            splitters(splitterCount).W = IIf(across, Gap, w)
            splitters(splitterCount).H = IIf(across, h, Gap)
            splitterCount = splitterCount + 1
        End If
    Next i
End Sub

Public Sub CentreBounds(x As Long, y As Long, w As Long, h As Long)
    Dim i As Long
    For i = 1 To nodeCount
        If nodes(i).Kind = CentreNode Then Bounds i, x, y, w, h
    Next i
End Sub

Public Sub PanelBounds(ByVal key As String, x As Long, y As Long, w As Long, h As Long)
    If GroupOf(key) <> 0 Then Bounds GroupOf(key), x, y, w, h
End Sub

Private Sub Bounds(ByVal node As Long, x As Long, y As Long, w As Long, h As Long)
    x = nodes(node).X
    y = nodes(node).Y
    w = nodes(node).W
    h = nodes(node).H
End Sub

' ---- Splitters

' The splitter at a point, or -1.
Public Function SplitterAt(ByVal x As Long, ByVal y As Long) As Long
    Dim i As Long
    SplitterAt = -1
    For i = 0 To splitterCount - 1
        If x >= splitters(i).X And x < splitters(i).X + splitters(i).W And _
           y >= splitters(i).Y And y < splitters(i).Y + splitters(i).H Then SplitterAt = i
    Next i
End Function

Public Property Get SplitsAcross(ByVal index As Long) As Boolean
    SplitsAcross = nodes(nodes(splitters(index).Before).Parent).Kind = RowNode
End Property

Public Property Get SplitterTotal() As Long
    SplitterTotal = splitterCount
End Property

Public Sub SplitterBounds(ByVal index As Long, x As Long, y As Long, w As Long, h As Long)
    x = splitters(index).X
    y = splitters(index).Y
    w = splitters(index).W
    h = splitters(index).H
End Sub

' The side of the centre a splitter is the edge of; "" when it is none.
Public Function SideOfSplitter(ByVal index As Long) As String
    If index < 0 Or index >= splitterCount Then Exit Function
    If HoldsCentre(splitters(index).Before) Then
        SideOfSplitter = SideOf(splitters(index).After)
    ElseIf HoldsCentre(splitters(index).After) Then
        SideOfSplitter = SideOf(splitters(index).Before)
    End If
End Function

' Gives a panel at least this height, where its place has one to change.
Public Sub WantHeight(ByVal key As String, ByVal height As Long)
    Dim node As Long
    node = GroupOf(key)
    Do While node <> 0
        If nodes(node).Parent = 0 Then Exit Sub
        If nodes(nodes(node).Parent).Kind = ColumnNode Then Exit Do
        node = nodes(node).Parent
    Loop
    If node = 0 Then Exit Sub
    If nodes(node).Size < height Then nodes(node).Size = height
End Sub

' Moves a splitter by `delta` as far as both sides keep their least size, and
' lays the area out again. The splitter keeps its index.
Public Sub MoveSplitter(ByVal index As Long, ByVal delta As Long)
    Dim before As Long, after As Long, kind As Long, at As Long, low As Long, high As Long
    If index < 0 Or index >= splitterCount Then Exit Sub
    before = splitters(index).Before
    after = splitters(index).After
    kind = nodes(nodes(before).Parent).Kind
    low = MinOf(before, kind) - ExtentOf(before, kind)
    high = ExtentOf(after, kind) - MinOf(after, kind)
    If low > 0 Then low = 0
    If high < 0 Then high = 0
    If delta < low Then delta = low
    If delta > high Then delta = high
    at = nodes(nodes(before).Parent).First
    Do While at <> 0
        If nodes(at).Shown Then nodes(at).Size = ExtentOf(at, kind)
        at = nodes(at).Following
    Loop
    nodes(before).Size = nodes(before).Size + delta
    nodes(after).Size = nodes(after).Size - delta
    Arrange areaX, areaY, areaW, areaH
End Sub

' ---- Dropping

' What a panel dropped at a point does, for `Drop`: "side left",
' "beside <panel> above", "beside . left" (the centre), "with <panel>
' [<ahead>]", "stay" on its own place, or "" for nothing, which floats it. DropX to DropH are the place
' to highlight. `header` is the height of a group's row of tabs.
Public Function DropAt(ByVal key As String, ByVal x As Long, ByVal y As Long, _
                       ByVal header As Long) As String
    Dim i As Long, group As Long, side As String, other As String, reach As Long
    Dim keys() As String, half As Long
    DropW = 0
    If x < areaX Or y < areaY Or x >= areaX + areaW Or y >= areaY + areaH Then Exit Function
    reach = 300
    If x < areaX + reach Then
        side = "left"
    ElseIf x >= areaX + areaW - reach Then
        side = "right"
    ElseIf y >= areaY + areaH - reach Then
        side = "bottom"
    End If
    If Len(side) > 0 Then
        DropAt = "side " & side
        MarkPart areaX, areaY, areaW, areaH, side, 4
        Exit Function
    End If
    For i = 1 To nodeCount
        If nodes(i).Kind >= GroupNode Then
            If nodes(i).Shown Or nodes(i).Kind = CentreNode Then
                If x >= nodes(i).X And x < nodes(i).X + nodes(i).W And _
                   y >= nodes(i).Y And y < nodes(i).Y + nodes(i).H Then group = i
            End If
        End If
    Next i
    If group = 0 Then Exit Function
    If nodes(group).Kind = CentreNode Then
        side = PartAt(group, x, y, 0)
        If Len(side) = 0 Then Exit Function
        DropAt = "beside . " & side
        MarkPart nodes(group).X, nodes(group).Y, nodes(group).W, nodes(group).H, side, 3
        Exit Function
    End If
    other = FrontOf(group)
    If y >= nodes(group).Y + header Then side = PartAt(group, x, y, header)
    If Len(side) = 0 Then
        DropAt = "with " & other
        MarkPart nodes(group).X, nodes(group).Y, nodes(group).W, nodes(group).H, "", 1
        If TabsOf(other) = key Then DropAt = "stay"
        Exit Function
    End If
    ' Alone in its group, a panel is beside itself already.
    If TabsOf(other) = key Then
        DropAt = "stay"
        MarkPart nodes(group).X, nodes(group).Y, nodes(group).W, nodes(group).H, "", 1
        Exit Function
    End If
    If other = key Then
        keys = Split(TabsOf(other), " ")
        other = IIf(keys(0) = key, keys(1), keys(0))
    End If
    DropAt = "beside " & other & " " & side
    MarkPart nodes(group).X, nodes(group).Y, nodes(group).W, nodes(group).H, side, 2
End Function

Private Function PartAt(ByVal node As Long, ByVal x As Long, ByVal y As Long, _
                        ByVal header As Long) As String
    Dim across As Double, down As Double, best As Double
    If nodes(node).W < 1 Or nodes(node).H <= header Then Exit Function
    across = (x - nodes(node).X) / nodes(node).W
    down = (y - nodes(node).Y - header) / (nodes(node).H - header)
    best = 0.25
    If across < best Then best = across: PartAt = "left"
    If 1 - across < best Then best = 1 - across: PartAt = "right"
    If down < best Then best = down: PartAt = "above"
    If 1 - down < best Then PartAt = "below"
End Function

Private Sub MarkPart(ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long, _
                     ByVal side As String, ByVal part As Long)
    DropX = x
    DropY = y
    DropW = w
    DropH = h
    Select Case KindOfWhere(side)
    Case "left": DropW = w \ part
    Case "right": DropW = w \ part: DropX = x + w - DropW
    Case "above": DropH = h \ part
    Case "below": DropH = h \ part: DropY = y + h - DropH
    End Select
End Sub

Public Sub Drop(ByVal key As String, ByVal what As String)
    Dim words() As String, size As Long, x As Long, y As Long, w As Long, h As Long
    words = Split(what, " ")
    If UBound(words) < 1 Then Exit Sub
    Select Case words(0)
    Case "side"
        size = IIf(words(1) = "left" Or words(1) = "right", areaW, areaH) \ 4
        DockSide key, words(1), OnPixel(size)
    Case "beside"
        If words(1) = "." Then
            CentreBounds x, y, w, h
            size = IIf(words(2) = "left" Or words(2) = "right", w, h) \ 3
            DockBeside key, "", words(2), OnPixel(size)
        Else
            DockBeside key, words(1), words(2)
        End If
    Case "with"
        If UBound(words) > 1 Then
            DockWith key, words(1), words(2)
        Else
            DockWith key, words(1)
        End If
    End Select
End Sub

' ---- The layout as text

' For the settings: the tree, the panels open, the sides collapsed and the
' floating windows, as in
' "1/c0(r0(g2100(files) m g2500(watch+properties)) g1500(console))/files/left+/watch:100:80:3000:2400"
Public Property Get State() As String
    Dim i As Long, opened As String, floats As String
    For i = 0 To panelCount - 1
        If panels(i).Open Then opened = opened & "+" & panels(i).Key
        If panels(i).Floating Then
            floats = floats & "+" & panels(i).Key & ":" & panels(i).X & ":" & _
                     panels(i).Y & ":" & panels(i).W & ":" & panels(i).H
        End If
    Next i
    State = "1/" & TextOf(root) & "/" & Mid$(opened, 2) & "/" & _
            Mid$(collapsed, 2) & "/" & Mid$(floats, 2)
End Property

Private Function TextOf(ByVal node As Long) As String
    Dim at As Long, keys() As String, i As Long
    Select Case nodes(node).Kind
    Case CentreNode: TextOf = "m"
    Case GroupNode
        keys = PanelsIn(node)
        TextOf = "g" & nodes(node).Size & "("
        For i = 0 To UBound(keys)
            If i > 0 Then TextOf = TextOf & "+"
            If keys(i) = nodes(node).Active And UBound(keys) > 0 Then TextOf = TextOf & "*"
            TextOf = TextOf & keys(i)
        Next i
        TextOf = TextOf & ")"
    Case Else
        TextOf = IIf(nodes(node).Kind = RowNode, "r", "c") & nodes(node).Size & "("
        at = nodes(node).First
        Do While at <> 0
            TextOf = TextOf & TextOf(at)
            at = nodes(at).Following
            If at <> 0 Then TextOf = TextOf & " "
        Loop
        TextOf = TextOf & ")"
    End Select
End Function

' Takes a layout from `State`. A damaged one changes nothing and gives False.
' Panels it does not know, of a newer version of the program, keep the place
' they have now.
Public Function Restore(ByVal text As String) As Boolean
    Dim before As String, places() As String, i As Long
    before = State
    ReDim places(0 To panelCount)
    For i = 0 To panelCount - 1
        places(i) = SideOfPanel(panels(i).Key)
    Next i
    Restore = TakeState(text)
    If Not Restore Then
        Call TakeState(before)
        Exit Function
    End If
    For i = 0 To panelCount - 1
        If GroupOf(panels(i).Key) = 0 And Len(places(i)) > 0 Then
            DockSide panels(i).Key, places(i)
            panels(i).Open = InStr("+" & Split(before, "/")(2) & "+", _
                                   "+" & panels(i).Key & "+") > 0
        End If
    Next i
End Function

Private Function TakeState(ByVal text As String) As Boolean
    Dim parts() As String, i As Long, j As Long, at As Long, node As Long
    Dim floats() As String, place() As String, centres As Long
    parts = Split(text, "/")
    If UBound(parts) <> 4 Then Exit Function
    If parts(0) <> "1" Or Len(text) > 4000 Then Exit Function
    Clear
    nodeCount = 0
    at = 1
    node = ReadNode(parts(1), at, 0)
    If node = 0 Or at <= Len(parts(1)) Then Exit Function
    root = node
    For i = 1 To nodeCount
        If nodes(i).Kind = CentreNode Then centres = centres + 1
    Next i
    If centres <> 1 Then Exit Function
    For i = 0 To panelCount - 1
        panels(i).Open = InStr("+" & parts(2) & "+", "+" & panels(i).Key & "+") > 0
        panels(i).Floating = False
    Next i
    Tidy root
    place = Split(parts(3), "+")
    For i = 0 To UBound(place)
        Select Case place(i)
        Case "left", "right", "top", "bottom": SetCollapsed place(i), True
        End Select
    Next i
    floats = Split(parts(4), "+")
    For i = 0 To UBound(floats)
        place = Split(floats(i), ":")
        If UBound(place) <> 4 Then Exit Function
        For j = 1 To 4
            If Not IsNumber(place(j)) Then Exit Function
        Next j
        j = PanelIndex(place(0))
        If j >= 0 And CLng(place(3)) > 0 And CLng(place(4)) > 0 Then
            panels(j).Floating = True
            panels(j).X = CLng(place(1))
            panels(j).Y = CLng(place(2))
            panels(j).W = CLng(place(3))
            panels(j).H = CLng(place(4))
        End If
    Next i
    TakeState = True
End Function

Private Function IsNumber(ByVal text As String) As Boolean
    Dim i As Long
    If Left$(text, 1) = "-" Then text = Mid$(text, 2)
    If Len(text) = 0 Or Len(text) > 6 Then Exit Function
    For i = 1 To Len(text)
        If InStr("0123456789", Mid$(text, i, 1)) = 0 Then Exit Function
    Next i
    IsNumber = True
End Function

' Reads one node at `at` and moves on past it; 0 when the text is damaged.
Private Function ReadNode(ByVal text As String, at As Long, ByVal depth As Long) As Long
    Dim kind As String, opens As Long, size As String, node As Long, child As Long
    Dim last As Long, keys() As String, i As Long, key As String
    If depth > 20 Or at > Len(text) Then Exit Function
    kind = Mid$(text, at, 1)
    If kind = "m" Then
        at = at + 1
        ReadNode = NewNode(CentreNode, 0)
        Exit Function
    End If
    If kind <> "r" And kind <> "c" And kind <> "g" Then Exit Function
    opens = InStr(at, text, "(")
    If opens = 0 Then Exit Function
    size = Mid$(text, at + 1, opens - at - 1)
    If Not IsNumber(size) Then Exit Function
    If CLng(size) < 0 Then Exit Function
    at = opens + 1
    If kind = "g" Then
        i = InStr(at, text, ")")
        If i = 0 Then Exit Function
        node = NewNode(GroupNode, CLng(size))
        keys = Split(Mid$(text, at, i - at), "+")
        at = i + 1
        For i = 0 To UBound(keys)
            key = keys(i)
            If Left$(key, 1) = "*" Then key = Mid$(key, 2)
            If PanelIndex(key) >= 0 Then
                If GroupOf(key) <> 0 Then Exit Function
                nodes(node).Panels = nodes(node).Panels & key & "+"
                If key <> keys(i) Then nodes(node).Active = key
            End If
        Next i
        ReadNode = node
        Exit Function
    End If
    node = NewNode(IIf(kind = "r", RowNode, ColumnNode), CLng(size))
    Do
        child = ReadNode(text, at, depth + 1)
        If child = 0 Then Exit Function
        AddAfter node, last, child
        last = child
        kind = Mid$(text, at, 1)
        at = at + 1
        If kind = ")" Then Exit Do
        If kind <> " " Then Exit Function
    Loop
    ReadNode = node
End Function
