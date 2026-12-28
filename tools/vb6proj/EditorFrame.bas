Attribute VB_Name = "EditorFrame"
Option Explicit

' The window around a form in Design view. Windows draws it: a hidden window
' gets the styles, caption, icon and menu bar that the form's window will have,
' and the designer keeps a picture of it. (A child window would not do: it has
' no menu bar, and Windows draws another title bar for it.)

Private Type FrameRect
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Type FramePoint
    X As Long
    Y As Long
End Type

Private Declare Function CreateWindow Lib "user32" Alias "CreateWindowExA" ( _
    ByVal exStyle As Long, ByVal className As String, ByVal caption As String, _
    ByVal style As Long, ByVal x As Long, ByVal y As Long, ByVal width As Long, _
    ByVal height As Long, ByVal parent As Long, ByVal menu As Long, _
    ByVal instance As Long, ByVal createData As Long) As Long
Private Declare Function DestroyWindow Lib "user32" (ByVal window As Long) As Long
Private Declare Function ShowWindow Lib "user32" ( _
    ByVal window As Long, ByVal how As Long) As Long
Private Declare Function RedrawWindow Lib "user32" (ByVal window As Long, _
    ByVal area As Long, ByVal region As Long, ByVal flags As Long) As Long
Private Declare Function SetWindowPos Lib "user32" (ByVal window As Long, _
    ByVal after As Long, ByVal x As Long, ByVal y As Long, _
    ByVal width As Long, ByVal height As Long, ByVal flags As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" ( _
    ByVal window As Long, ByVal message As Long, _
    ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetWindowRect Lib "user32" ( _
    ByVal window As Long, area As FrameRect) As Long
Private Declare Function GetClientRect Lib "user32" ( _
    ByVal window As Long, area As FrameRect) As Long
Private Declare Function MapWindowPoints Lib "user32" (ByVal source As Long, _
    ByVal target As Long, area As FrameRect, ByVal count As Long) As Long
Private Declare Function AdjustWindowRectEx Lib "user32" (area As FrameRect, _
    ByVal style As Long, ByVal menu As Long, ByVal exStyle As Long) As Long
Private Declare Function GetClassLong Lib "user32" Alias "GetClassLongA" ( _
    ByVal window As Long, ByVal index As Long) As Long
Private Declare Function GetClassLongPtr Lib "user32" Alias "GetClassLongPtrA" ( _
    ByVal window As Long, ByVal index As Long) As Long
Private Declare Function PrintWindow Lib "user32" ( _
    ByVal window As Long, ByVal dc As Long, ByVal flags As Long) As Long
Private Declare Function GetSysColor Lib "user32" (ByVal index As Long) As Long
Private Declare Function GetSystemMetrics Lib "user32" (ByVal index As Long) As Long
Private Declare Function CreateMenu Lib "user32" () As Long
Private Declare Function CreatePopupMenu Lib "user32" () As Long
Private Declare Function DestroyMenu Lib "user32" (ByVal menu As Long) As Long
Private Declare Function AppendMenu Lib "user32" Alias "AppendMenuA" ( _
    ByVal menu As Long, ByVal flags As Long, ByVal command As Long, _
    ByVal title As String) As Long
Private Declare Function GetMenuItemRect Lib "user32" (ByVal window As Long, _
    ByVal menu As Long, ByVal position As Long, area As FrameRect) As Long
Private Declare Function TrackPopupMenu Lib "user32" ( _
    ByVal menu As Long, ByVal flags As Long, ByVal x As Long, ByVal y As Long, _
    ByVal reserved As Long, ByVal window As Long, ByVal area As Long) As Long
Private Declare Function ClientToScreen Lib "user32" ( _
    ByVal window As Long, at As FramePoint) As Long
Private Declare Function GetWindowDC Lib "user32" (ByVal window As Long) As Long
Private Declare Function GetDC Lib "user32" (ByVal window As Long) As Long
Private Declare Function ReleaseDC Lib "user32" ( _
    ByVal window As Long, ByVal dc As Long) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal dc As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" ( _
    ByVal dc As Long, ByVal width As Long, ByVal height As Long) As Long
Private Declare Function SelectObject Lib "gdi32" ( _
    ByVal dc As Long, ByVal item As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal dc As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal item As Long) As Long
Private Declare Function GetPixel Lib "gdi32" ( _
    ByVal dc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function SetPixel Lib "gdi32" (ByVal dc As Long, _
    ByVal x As Long, ByVal y As Long, ByVal color As Long) As Long
Private Declare Function BitBlt Lib "gdi32" (ByVal target As Long, _
    ByVal x As Long, ByVal y As Long, ByVal width As Long, ByVal height As Long, _
    ByVal source As Long, ByVal fromX As Long, ByVal fromY As Long, _
    ByVal operation As Long) As Long
Private Declare Function StretchBlt Lib "gdi32" (ByVal target As Long, _
    ByVal x As Long, ByVal y As Long, ByVal width As Long, ByVal height As Long, _
    ByVal source As Long, ByVal fromX As Long, ByVal fromY As Long, _
    ByVal fromWidth As Long, ByVal fromHeight As Long, _
    ByVal operation As Long) As Long
Private Declare Function SetStretchBltMode Lib "gdi32" ( _
    ByVal dc As Long, ByVal mode As Long) As Long
Private Declare Function DwmSetWindowAttribute Lib "dwmapi" ( _
    ByVal window As Long, ByVal attribute As Long, _
    value As Long, ByVal size As Long) As Long
Private Declare Function DwmGetWindowAttribute Lib "dwmapi" ( _
    ByVal window As Long, ByVal attribute As Long, _
    value As FrameRect, ByVal size As Long) As Long
Private Declare Function DwmGetColorizationColor Lib "dwmapi" ( _
    color As Long, opaque As Long) As Long
Private Declare Function DwmFlush Lib "dwmapi" () As Long
Private Declare Function WineVersion Lib "ntdll" Alias "wine_get_version" () As Long

Private Const CopyPixels As Long = &HCC0020
Private Const HasCaption As Long = &HC00000
Private Const SystemMenu As Long = &H80000
Private Const ThickFrame As Long = &H40000
Private Const MinimizeBox As Long = &H20000
Private Const MaximizeBox As Long = &H10000
Private Const PopupWindow As Long = &H80000000
Private Const ThinBorder As Long = &H800000
Private Const ChildWindow As Long = &H40000000

' What the frame adds around the client area, and the client area, in pixels.
Public FrameLeft As Long
Public FrameTop As Long
Public FrameRight As Long
Public FrameBottom As Long
Public FrameWide As Long
Public FrameHigh As Long
' Windows rounds the corners and draws the thin outline when it composes the
' desktop; the picture of a window has neither.
Public FrameRounded As Boolean
Public FrameOutline As Long     ' -1: the frame has its own

Private frameKey As String
Private frameDC As Long
Private frameBitmap As Long
Private oldBitmap As Long
Private originX As Long         ' the frame's top left corner in the picture
Private originY As Long
Private pictureTop As Long      ' the client area's top edge in the picture
Private barCount As Long
Private barItem() As Long
Private barArea() As FrameRect  ' from the client area's top left corner

Public Function IsMenu(ByVal id As Long) As Boolean
    IsMenu = LCase$(Items(id).Kind) = "vb.menu"
End Function

Private Function HasMenuBar() As Boolean
    Dim i As Long
    For i = 1 To ItemCount - 1
        If Items(i).Parent = 0 Then
            If IsMenu(i) And Not Items(i).Hidden Then HasMenuBar = True: Exit Function
        End If
    Next i
End Function

Private Function HasSubmenu(ByVal id As Long) As Boolean
    Dim i As Long
    For i = id + 1 To ItemCount - 1
        If Items(i).Parent = id Then HasSubmenu = True: Exit Function
    Next i
End Function

' The styles WFC gives the form's window (Win32Host::set_form_frame).
Private Sub FrameStyles(ByVal menuBar As Boolean, style As Long, exStyle As Long)
    Dim border As Long, title As Long, control As Long, boxes As Long
    border = Items(0).BorderStyle
    If LCase$(Items(0).Kind) = "vb.mdiform" Then border = 2
    If menuBar And border = 0 Then border = 1
    exStyle = 0
    If Items(0).ControlBox Then
        control = SystemMenu
        If Items(0).MinButton Then boxes = MinimizeBox
        If Items(0).MaxButton Then boxes = boxes Or MaximizeBox
    End If
    title = PopupWindow Or ThinBorder
    If Items(0).ControlBox Or Len(Items(0).LabelText) > 0 Then title = HasCaption
    Select Case border
    Case 0: style = PopupWindow
    Case 1: style = title Or control Or boxes
    Case 3: style = title Or control: exStyle = 1
    Case 4: style = title Or control: exStyle = &H80
    Case 5: style = title Or control Or ThickFrame: exStyle = &H80
    Case Else: style = title Or control Or boxes Or ThickFrame
    End Select
End Sub

Private Function ShortcutText(ByVal value As String) As String
    Dim ch As String
    Do While Len(value) > 0
        ch = Left$(value, 1)
        Select Case ch
        Case "+": ShortcutText = ShortcutText & "Shift+"
        Case "^": ShortcutText = ShortcutText & "Ctrl+"
        Case "%": ShortcutText = ShortcutText & "Alt+"
        Case Else: Exit Do
        End Select
        value = Mid$(value, 2)
    Loop
    value = UCase$(Replace(Replace(value, "{", ""), "}", ""))
    Select Case value
    Case "INSERT": value = "Ins"
    Case "DEL", "DELETE": value = "Del"
    Case "BKSP", "BACKSPACE", "BS": value = "Bksp"
    End Select
    ShortcutText = ShortcutText & value
End Function

Private Function BuildMenu(ByVal owner As Long) As Long
    Dim i As Long, flags As Long, label As String, submenu As Long
    BuildMenu = CreatePopupMenu()
    For i = owner + 1 To ItemCount - 1
        If Items(i).Parent = owner And Not Items(i).Hidden Then
            label = Items(i).LabelText
            flags = 0
            If Items(i).Disabled Then flags = 1
            If Items(i).MenuChecked Then flags = flags Or 8
            If label = "-" Then
                Call AppendMenu(BuildMenu, &H800, 0, "")
            ElseIf HasSubmenu(i) Then
                submenu = BuildMenu(i)
                Call AppendMenu(BuildMenu, flags Or &H10, submenu, label)
            Else
                If Len(Items(i).Shortcut) > 0 Then
                    label = label & vbTab & ShortcutText(Items(i).Shortcut)
                End If
                Call AppendMenu(BuildMenu, flags, i, label)
            End If
        End If
    Next i
End Function

' Opens a menu of the form at a point of the screen. Answers the item chosen,
' or 0; a menu without items is chosen by itself.
Public Function ChooseFromMenu(ByVal window As Long, ByVal id As Long, _
                               ByVal x As Long, ByVal y As Long) As Long
    Dim menu As Long
    If Not HasSubmenu(id) Then
        ChooseFromMenu = id
        Exit Function
    End If
    menu = BuildMenu(id)
    ChooseFromMenu = TrackPopupMenu(menu, &H102, x, y, 0, window, 0)
    Call DestroyMenu(menu)
End Function

' The item of the menu bar at a point of the client area's pixels, or 0.
Public Function MenuBarItemAt(ByVal x As Long, ByVal y As Long) As Long
    Dim i As Long
    For i = 0 To barCount - 1
        If x >= barArea(i).Left And x < barArea(i).Right And _
           y >= barArea(i).Top And y < barArea(i).Bottom Then
            MenuBarItemAt = barItem(i)
            Exit Function
        End If
    Next i
End Function

Public Function MenuBarArea(ByVal id As Long, left As Long, top As Long, _
                            right As Long, bottom As Long) As Boolean
    Dim i As Long
    For i = 0 To barCount - 1
        If barItem(i) = id Then
            left = barArea(i).Left: top = barArea(i).Top
            right = barArea(i).Right: bottom = barArea(i).Bottom
            MenuBarArea = True
            Exit Function
        End If
    Next i
End Function

Private Function UnderWine() As Boolean
    On Error GoTo Missing
    UnderWine = WineVersion() <> 0
Missing:
End Function

' The icon a WFC form has when it sets none: that of its window class.
Private Function DefaultIcon(ByVal window As Long) As Long
    On Error Resume Next
    DefaultIcon = GetClassLong(window, -14)
    If DefaultIcon = 0 Then DefaultIcon = GetClassLongPtr(window, -14)
End Function

Private Function Blank(ByVal dc As Long, ByVal x As Long, ByVal y As Long, _
                       ByVal width As Long) As Boolean
    Dim i As Long
    For i = 1 To 15
        If GetPixel(dc, x + width * i \ 16, y) > 0 Then Exit Function
    Next i
    Blank = True
End Function

' Windows draws the window but the screen does not show it (DWMWA_CLOAK).
Public Sub HideFromScreen(ByVal window As Long)
    Dim yes As Long
    On Error Resume Next
    yes = 1
    Call DwmSetWindowAttribute(window, 13, yes, 4)
End Sub

' Shows the window where nobody sees it and copies what Windows draws.
Private Sub Capture(ByVal window As Long, ByVal shown As Long, ByVal dc As Long, _
                    ByVal width As Long, ByVal height As Long, ByVal wine As Boolean, _
                    ByVal titleY As Long, ByVal clientX As Long, _
                    ByVal clientY As Long, ByVal clientWidth As Long)
    Dim attempt As Long, source As Long
    On Error Resume Next
    HideFromScreen shown
    Call ShowWindow(shown, 8)
    Call SendMessage(window, &H86, 1, 0)
    For attempt = 1 To 20
        Call RedrawWindow(window, 0, 0, &H585)
        Call DwmFlush
        If wine Then
            source = GetWindowDC(window)
            Call BitBlt(dc, 0, 0, width, height, source, 0, 0, CopyPixels)
            Call ReleaseDC(window, source)
        Else
            Call PrintWindow(window, dc, 2)
        End If
        ' A window that is not composed yet comes out black.
        If Not Blank(dc, clientX, clientY, clientWidth) Then
            If titleY < 0 Then Exit For
            If Not Blank(dc, clientX, titleY, clientWidth) Then Exit For
        End If
    Next attempt
    Call ShowWindow(shown, 0)
End Sub

' Makes the picture of the form's window for a client area of this size, unless
' the last one still fits.
Public Function MakeFrame(ByVal owner As Long, ByVal formPath As String, _
                          ByVal width As Long, ByVal height As Long) As Boolean
    Dim key As String, i As Long, n As Long, style As Long, exStyle As Long
    Dim bar As Long, submenu As Long, flags As Long, window As Long, holder As Long
    Dim strip As Long, stripDC As Long, stripBitmap As Long, stripOld As Long
    Dim area As FrameRect, client As FrameRect, seen As FrameRect
    Dim screenDC As Long, child As Boolean, menuBar As Boolean, wine As Boolean
    Dim icon As Object, image As Long, wide As Long, high As Long
    Dim titleY As Long, menuTop As Long, color As Long, opaque As Long, yes As Long
    child = Items(0).MdiChild And LCase$(Items(0).Kind) = "vb.form"
    menuBar = HasMenuBar()
    FrameStyles menuBar, style, exStyle
    On Error Resume Next
    Call DwmGetColorizationColor(color, opaque)
    On Error GoTo 0
    key = formPath & vbLf & CStr(width) & "," & CStr(height) & "," & CStr(style) & _
          "," & CStr(exStyle) & "," & CStr(child) & "," & CStr(color) & "," & _
          CStr(GetSysColor(2)) & "," & CStr(GetSysColor(4)) & "," & _
          CStr(GetSystemMetrics(4)) & "," & CStr(GetSystemMetrics(15)) & vbLf & _
          Items(0).LabelText & vbLf & Items(0).IconReference
    For i = 1 To ItemCount - 1
        If Items(i).Parent = 0 Then
            If IsMenu(i) And Not Items(i).Hidden Then
                key = key & vbLf & CStr(i) & "," & CStr(Items(i).Disabled) & _
                      "," & Items(i).LabelText
            End If
        End If
    Next i
    If key = frameKey Then
        MakeFrame = True
        Exit Function
    End If
    frameKey = ""
    wine = UnderWine()

    ' The menu bar. The menus open from the items themselves later.
    barCount = 0
    If menuBar Then
        bar = CreateMenu()
        ReDim barItem(0 To ItemCount)
        ReDim barArea(0 To ItemCount)
        For i = 1 To ItemCount - 1
            If Items(i).Parent = 0 Then
                If IsMenu(i) And Not Items(i).Hidden Then
                    flags = 0
                    If Items(i).Disabled Then flags = 1
                    If HasSubmenu(i) Then
                        submenu = CreatePopupMenu()
                        Call AppendMenu(bar, flags Or &H10, submenu, Items(i).LabelText)
                    Else
                        Call AppendMenu(bar, flags, i, Items(i).LabelText)
                    End If
                    barItem(barCount) = i
                    barCount = barCount + 1
                End If
            End If
        Next i
    End If

    ' The window. An MDI child is a child window; its menus show in a strip
    ' here, though they are on the MDI form's bar when the program runs.
    area.Right = width: area.Bottom = height
    If child Then
        holder = CreateWindow(0, "STATIC", "", PopupWindow, 0, 0, _
                              width + 200, height + 200, owner, 0, 0, 0)
        style = (style And Not PopupWindow) Or ChildWindow Or &H10000000
        Call AdjustWindowRectEx(area, style, 0, exStyle)
        window = CreateWindow(exStyle, "STATIC", Items(0).LabelText, style, 0, 0, _
                              area.Right - area.Left, area.Bottom - area.Top, _
                              holder, 0, 0, 0)
        If menuBar Then
            strip = CreateWindow(0, "STATIC", "", HasCaption, 0, 0, _
                                 width + 40, height + 200, owner, bar, 0, 0)
        End If
    Else
        Call AdjustWindowRectEx(area, style, barCount, exStyle)
        window = CreateWindow(exStyle, "STATIC", Items(0).LabelText, style, 0, 0, _
                              area.Right - area.Left, area.Bottom - area.Top, _
                              owner, bar, 0, 0)
        holder = window
    End If
    If window = 0 Then Exit Function

    ' A dialog has an icon only when the form names one.
    Set icon = EmbeddedPicture(formPath, Items(0).IconReference)
    If Not icon Is Nothing Then
        If icon.Type = 3 Then image = icon.Handle
    End If
    If image = 0 And (exStyle And 1) = 0 Then image = DefaultIcon(owner)
    If image <> 0 Then Call SendMessage(window, &H80, 1, image)

    ' A menu bar of two rows takes room from the client area: give it back.
    Call GetWindowRect(window, area)
    Call GetClientRect(window, client)
    If client.Bottom < height Then
        Call SetWindowPos(window, 0, 0, 0, area.Right - area.Left, _
                          area.Bottom - area.Top + height - client.Bottom, &H16)
        Call GetWindowRect(window, area)
        Call GetClientRect(window, client)
    End If
    Call MapWindowPoints(window, 0, client, 2)
    wide = area.Right - area.Left
    high = area.Bottom - area.Top

    If frameDC = 0 Then frameDC = CreateCompatibleDC(0)
    screenDC = GetDC(0)
    i = CreateCompatibleBitmap(screenDC, wide, high + 200)
    n = SelectObject(frameDC, i)
    If frameBitmap = 0 Then
        oldBitmap = n
    Else
        Call DeleteObject(frameBitmap)
    End If
    frameBitmap = i
    FrameWide = client.Right - client.Left
    FrameHigh = client.Bottom - client.Top
    FrameLeft = client.Left - area.Left
    FrameTop = client.Top - area.Top
    pictureTop = FrameTop
    FrameRight = area.Right - client.Right
    FrameBottom = area.Bottom - client.Bottom
    titleY = -1
    If (style And HasCaption) = HasCaption Then titleY = 5
    Capture window, holder, frameDC, wide, high, wine, titleY, FrameLeft, _
            FrameTop + FrameHigh \ 2, FrameWide

    ' Composed by the desktop: its border is thin, the rest of the window's
    ' edge is invisible.
    FrameOutline = -1
    FrameRounded = False
    originX = 0
    originY = 0
    On Error Resume Next
    seen = area
    If Not child And Not wine Then
        Call DwmGetWindowAttribute(window, 9, seen, 16)
        If seen.Left > area.Left And seen.Left <= client.Left Then
            color = GetPixel(frameDC, FrameLeft + 1, 3)
            FrameOutline = &HA0A0A0
            If Not IsGray(color) Then FrameOutline = color
            originX = FrameLeft
            If titleY > 0 Then originY = 1    ' the outline's place
            FrameTop = FrameTop - originY
            FrameLeft = 0
            FrameRight = 0
            FrameBottom = 0
            yes = 0
            FrameRounded = DwmSetWindowAttribute(window, 33, yes, 4) = 0
        End If
    End If
    On Error GoTo 0
    ' Without a border the form shows no edge: a faint line marks it here.
    If style = PopupWindow Then FrameOutline = &HC0C0C0

    ' Where the items of the bar are.
    If strip <> 0 Then
        Call GetClientRect(strip, seen)
        Call MapWindowPoints(strip, 0, seen, 2)
        Call GetWindowRect(strip, area)
        client.Left = seen.Left: client.Top = seen.Top
        yes = seen.Left - area.Left     ' where the bar is in the strip's picture
        n = seen.Top - area.Top
        seen.Left = 0: seen.Top = 0: seen.Right = 0: seen.Bottom = 0
        Call AdjustWindowRectEx(seen, HasCaption, 0, 0)
        menuTop = -seen.Top
        stripDC = CreateCompatibleDC(0)
        stripBitmap = CreateCompatibleBitmap(screenDC, width + 40, height + 200)
        stripOld = SelectObject(stripDC, stripBitmap)
        Capture strip, strip, stripDC, width + 40, height + 200, wine, 5, yes, n + 10, width
        n = n - menuTop
        ' The sides of the picture move down to make room for it.
        Call BitBlt(frameDC, 0, pictureTop + n, wide, high - pictureTop, _
                    frameDC, 0, pictureTop, CopyPixels)
        Call BitBlt(frameDC, FrameLeft, pictureTop, width, n, stripDC, yes, menuTop, CopyPixels)
        FrameTop = FrameTop + n
        pictureTop = pictureTop + n
        Call SelectObject(stripDC, stripOld)
        Call DeleteObject(stripBitmap)
        Call DeleteDC(stripDC)
        window = strip
    End If
    For i = 0 To barCount - 1
        Call GetMenuItemRect(window, bar, i, seen)
        barArea(i).Left = seen.Left - client.Left
        barArea(i).Right = seen.Right - client.Left
        barArea(i).Top = seen.Top - client.Top
        barArea(i).Bottom = seen.Bottom - client.Top
    Next i
    Call ReleaseDC(0, screenDC)
    If strip <> 0 Then Call DestroyWindow(strip)    ' and its menu
    Call DestroyWindow(holder)
    frameKey = key
    MakeFrame = True
End Function

' What the frame has, in words that do not depend on the theme.
Public Function FrameSummary() As String
    FrameSummary = CStr(FrameWide) & " x " & CStr(FrameHigh)
    If FrameTop > 15 Then FrameSummary = FrameSummary & ", title"
    If barCount > 0 Then FrameSummary = FrameSummary & ", " & CStr(barCount) & " menus"
End Function

' The list of a combo box may be wider than its field.
Public Sub WidenList(ByVal window As Long, ByVal width As Long)
    Call SendMessage(window, &H160, width, 0)
End Sub

Private Function IsGray(ByVal color As Long) As Boolean
    Dim r As Long, g As Long, b As Long
    r = color And 255
    g = (color \ 256) And 255
    b = (color \ 65536) And 255
    IsGray = Abs(r - g) < 12 And Abs(g - b) < 12
End Function

' Draws the frame around a client area at x, y, sized w by h, in pixels.
Public Sub DrawFrame(ByVal dc As Long, ByVal x As Long, ByVal y As Long, _
                     ByVal w As Long, ByVal h As Long, ByVal scale As Double)
    Dim l As Long, t As Long, r As Long, b As Long, sideTop As Long
    l = CLng(FrameLeft * scale)
    t = CLng(FrameTop * scale)
    r = CLng(FrameRight * scale)
    b = CLng(FrameBottom * scale)
    Call SetStretchBltMode(dc, 4)
    If t > 0 Then
        Call StretchBlt(dc, x - l, y - t, l + w + r, t, frameDC, originX, originY, _
                        FrameLeft + FrameWide + FrameRight, FrameTop, CopyPixels)
    End If
    sideTop = pictureTop
    If l > 0 Then
        Call StretchBlt(dc, x - l, y, l, h, frameDC, 0, sideTop, _
                        FrameLeft, FrameHigh, CopyPixels)
    End If
    If r > 0 Then
        Call StretchBlt(dc, x + w, y, r, h, frameDC, FrameLeft + FrameWide, sideTop, _
                        FrameRight, FrameHigh, CopyPixels)
    End If
    If b > 0 Then
        Call StretchBlt(dc, x - l, y + h, l + w + r, b, frameDC, 0, _
                        sideTop + FrameHigh, FrameLeft + FrameWide + FrameRight, _
                        FrameBottom, CopyPixels)
    End If
End Sub

Public Sub ScreenPoint(ByVal window As Long, x As Long, y As Long)
    Dim at As FramePoint
    at.X = x: at.Y = y
    Call ClientToScreen(window, at)
    x = at.X: y = at.Y
End Sub

' Rounds the corners of the outline from x, y to right, bottom, as Windows
' does: the background goes over them, then the quarter circles.
Public Sub RoundCorners(ByVal dc As Long, ByVal x As Long, ByVal y As Long, _
                        ByVal right As Long, ByVal bottom As Long, _
                        ByVal background As Long, ByVal pixelScale As Double)
    Dim radius As Double, size As Long, i As Long, j As Long, away As Double
    Dim color As Long, k As Long, px As Long, py As Long
    radius = 120 * pixelScale       ' 8 pixels at 96 dots per inch
    size = Int(radius)
    For i = 0 To size
        For j = 0 To size
            away = Sqr((radius - i) * (radius - i) + (radius - j) * (radius - j)) - radius
            If away > -1 Then
                For k = 0 To 3
                    px = IIf((k And 1) = 0, x + i, right - i)
                    py = IIf((k And 2) = 0, y + j, bottom - j)
                    If away >= 1 Then
                        color = background
                    ElseIf away >= 0 Then
                        color = Mix(background, FrameOutline, away)
                    Else
                        color = Mix(FrameOutline, GetPixel(dc, px, py), 1 + away)
                    End If
                    Call SetPixel(dc, px, py, color)
                Next k
            End If
        Next j
    Next i
End Sub

Private Function Mix(ByVal one As Long, ByVal other As Long, _
                     ByVal share As Double) As Long
    Dim r As Long, g As Long, b As Long
    r = CLng((one And 255) * share + (other And 255) * (1 - share))
    g = CLng(((one \ 256) And 255) * share + ((other \ 256) And 255) * (1 - share))
    b = CLng(((one \ 65536) And 255) * share + ((other \ 65536) And 255) * (1 - share))
    Mix = RGB(r, g, b)
End Function
