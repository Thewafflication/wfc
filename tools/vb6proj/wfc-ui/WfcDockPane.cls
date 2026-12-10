VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcDockPane"
Option Explicit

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
Private Declare Function GetWindowRect Lib "user32" ( _
    ByVal hwnd As Long, bounds As ScreenRect) As Long
Private Declare Function GetClientRect Lib "user32" ( _
    ByVal hwnd As Long, bounds As ScreenRect) As Long
Private Declare Function SetCapture Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function ReleaseCapture Lib "user32" () As Long
Private Declare Function SetParent Lib "user32" ( _
    ByVal child As Long, ByVal parent As Long) As Long
Private Declare Function GetParent Lib "user32" (ByVal child As Long) As Long
Private Declare Function GetAsyncKeyState Lib "user32" (ByVal key As Long) As Integer
Private Declare Function SetOwner32 Lib "user32" Alias "SetWindowLongA" ( _
    ByVal window As Long, ByVal index As Long, ByVal owner As Long) As Long
Private Declare Function SetOwner64 Lib "user32" Alias "SetWindowLongPtrA" ( _
    ByVal window As Long, ByVal index As Long, ByVal owner As Long) As Long
Private Declare Function RedrawWindow Lib "user32" ( _
    ByVal window As Long, ByVal area As Long, ByVal region As Long, _
    ByVal flags As Long) As Long

Private Const RepaintChildren As Long = &H185

Private dockOwner As Object
Private panel As Object
Private grip As Object
Private closeButton As Object
Private palette As frmWfcDockFloat
Private title As String
Private homeEdge As String
Private pressAt As ScreenPoint
Private isDragging As Boolean
Private paneVisible As Boolean
Private requested As Boolean
Private toolbarGrip As Boolean
Private floatWidth As Long
Private floatHeight As Long

Public Sub Attach(ByVal owner As Object, ByVal content As Object, _
                  ByVal handle As Object, ByVal text As String, ByVal edge As String, _
                  Optional ByVal width As Long = 0, Optional ByVal height As Long = 0)
    Set dockOwner = owner
    Set panel = content
    Set grip = handle
    title = text
    homeEdge = edge
    floatWidth = width
    floatHeight = height
    paneVisible = True
    requested = True
    PaintGrip
End Sub

Public Sub SetChrome(ByVal closer As Object, ByVal compact As Boolean)
    Set closeButton = closer
    toolbarGrip = compact
    PaintGrip
End Sub

Public Property Get Docked() As Boolean
    Docked = palette Is Nothing
End Property

Public Property Get Visible() As Boolean
    Visible = paneVisible
End Property

Public Property Get IsOpen() As Boolean
    IsOpen = requested
End Property

Public Sub SetOpen(ByVal value As Boolean)
    requested = value
    ShowPane value
    UpdateOwner
End Sub

Public Sub DockBounds(ByVal x As Long, ByVal y As Long, _
                      ByVal width As Long, ByVal height As Long)
    If width < 1 Or height < 1 Then Exit Sub
    If Docked Then
        panel.Move x, y, width, height
        PaintGrip
    End If
End Sub

Public Sub ShowPane(ByVal visible As Boolean)
    If paneVisible = visible Then Exit Sub
    paneVisible = visible
    panel.Visible = visible
    If Not palette Is Nothing Then
        If visible Then
            palette.Show
        Else
            palette.Hide
        End If
    End If
End Sub

Private Sub PaintGrip()
    Dim y As Long
    If Not closeButton Is Nothing Then
        closeButton.Visible = Not toolbarGrip Or Docked
        closeButton.Left = panel.ScaleWidth - closeButton.Width - 30
    End If
    If toolbarGrip Then
        grip.Width = 180
        grip.Cls
        For y = 120 To 420 Step 75
            grip.PSet (60, y), &H807365
            grip.PSet (75, y + 15), &HF8F8F8
        Next y
        Exit Sub
    End If
    If closeButton Is Nothing Then
        grip.Width = panel.ScaleWidth
    ElseIf closeButton.Left > 0 Then
        grip.Width = closeButton.Left
    End If
    grip.Cls
    grip.CurrentX = 105
    grip.CurrentY = 35
    grip.Print "  " & title
End Sub

Public Function BeginDrag(ByVal button As Integer, ByVal x As Single, _
                          ByVal y As Single) As Boolean
    Dim hwnd As Long
    hwnd = grip.hwnd
    If button <> 1 Or hwnd = 0 Then Exit Function
    pressAt.X = CLng(x / Screen.TwipsPerPixelX)
    pressAt.Y = CLng(y / Screen.TwipsPerPixelY)
    If ClientToScreen(hwnd, pressAt) = 0 Then Exit Function
    isDragging = True
    Call SetCapture(hwnd)
    BeginDrag = True
End Function

Public Function PollDrag() As Boolean
    If isDragging And GetAsyncKeyState(1) >= 0 Then EndDrag
    PollDrag = isDragging
End Function

Public Sub EndDrag()
    Dim position As ScreenPoint, bounds As ScreenRect
    If Not isDragging Then Exit Sub
    isDragging = False
    Call ReleaseCapture
    If GetCursorPos(position) = 0 Then Exit Sub
    If Abs(position.X - pressAt.X) + Abs(position.Y - pressAt.Y) < 8 Then Exit Sub
    If GetWindowRect(dockOwner.hwnd, bounds) = 0 Then Exit Sub
    If NearDock(position, bounds) Then
        Dock
    Else
        FloatAt position.X, position.Y
    End If
End Sub

Private Function NearDock(position As ScreenPoint, bounds As ScreenRect) As Boolean
    Const reach As Long = 50
    Const cross As Long = 15
    If position.X < bounds.Left - cross Or position.X > bounds.Right + cross Then Exit Function
    If position.Y < bounds.Top - cross Or position.Y > bounds.Bottom + cross Then Exit Function
    Select Case homeEdge
    Case "left": NearDock = Abs(position.X - bounds.Left) <= reach
    Case "right": NearDock = Abs(position.X - bounds.Right) <= reach
    Case "top": NearDock = Abs(position.Y - bounds.Top) <= reach
    Case "bottom": NearDock = Abs(position.Y - bounds.Bottom) <= reach
    End Select
End Function

Public Sub Toggle()
    Dim position As ScreenPoint
    If Docked Then
        If GetCursorPos(position) <> 0 Then FloatAt position.X + 18, position.Y + 18
    Else
        Dock
    End If
End Sub

Private Sub FloatAt(ByVal x As Long, ByVal y As Long)
    Dim width As Long, height As Long
    If panel.hwnd = 0 Or dockOwner.hwnd = 0 Then Exit Sub
    width = panel.Width + 180
    height = panel.Height + 600
    If floatWidth > 0 Then width = floatWidth
    If floatHeight > 0 Then height = floatHeight
    If palette Is Nothing Then
        Set palette = New frmWfcDockFloat
        palette.Caption = title
        palette.Move x * Screen.TwipsPerPixelX, y * Screen.TwipsPerPixelY, width, height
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
        SetPaletteOwner palette.hwnd, dockOwner.hwnd
        ResizePalette
        UpdateOwner
        Call RedrawWindow(palette.hwnd, 0, 0, RepaintChildren)
    Else
        palette.Move x * Screen.TwipsPerPixelX, y * Screen.TwipsPerPixelY
    End If
End Sub

Private Sub UpdateOwner()
    dockOwner.ArrangeEditor
    Call RedrawWindow(dockOwner.hwnd, 0, 0, RepaintChildren)
End Sub

Private Sub SetPaletteOwner(ByVal window As Long, ByVal owner As Long)
    If UCase$(Environ$("PROCESSOR_ARCHITECTURE")) = "X86" Then
        Call SetOwner32(window, -8, owner)
    Else
        Call SetOwner64(window, -8, owner)
    End If
End Sub

Public Sub ResizePalette()
    Dim bounds As ScreenRect, w As Long, h As Long
    If palette Is Nothing Then Exit Sub
    w = palette.ScaleWidth
    h = palette.ScaleHeight
    If GetClientRect(palette.hwnd, bounds) <> 0 Then
        w = bounds.Right * Screen.TwipsPerPixelX
        h = bounds.Bottom * Screen.TwipsPerPixelY
    End If
    If w < 420 Or h < 300 Then Exit Sub
    panel.Move 0, 0, w, h
    PaintGrip
    dockOwner.SizeDockContents
End Sub

Public Function RedockOnClose() As Boolean
    If palette Is Nothing Then
        RedockOnClose = True
        Exit Function
    End If
    Call SetParent(panel.hwnd, dockOwner.hwnd)
    If GetParent(panel.hwnd) <> dockOwner.hwnd Then Exit Function
    Set palette = Nothing
    requested = False
    ShowPane False
    UpdateOwner
    RedockOnClose = True
End Function

Public Sub Dock()
    Dim previous As frmWfcDockFloat
    If palette Is Nothing Then Exit Sub
    Set previous = palette
    Call SetParent(panel.hwnd, dockOwner.hwnd)
    If GetParent(panel.hwnd) <> dockOwner.hwnd Then Exit Sub
    Set previous.Pane = Nothing
    Set palette = Nothing
    Unload previous
    UpdateOwner
End Sub

Public Sub Shutdown()
    If isDragging Then Call ReleaseCapture
    isDragging = False
    Dock
    Set dockOwner = Nothing
    Set panel = Nothing
    Set grip = Nothing
    Set closeButton = Nothing
End Sub
