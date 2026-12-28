Attribute VB_Name = "EditorPreview"
Option Explicit

Private Declare Function SaveDC Lib "gdi32" (ByVal dc As Long) As Long
Private Declare Function RestoreDC Lib "gdi32" ( _
    ByVal dc As Long, ByVal saved As Long) As Long
Private Declare Function IntersectClipRect Lib "gdi32" ( _
    ByVal dc As Long, ByVal x As Long, ByVal y As Long, _
    ByVal farX As Long, ByVal farY As Long) As Long
Private Declare Function SetViewportOrgEx Lib "gdi32" ( _
    ByVal dc As Long, ByVal x As Long, ByVal y As Long, ByVal previous As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" ( _
    ByVal window As Long, ByVal message As Long, _
    ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SendText Lib "user32" Alias "SendMessageA" ( _
    ByVal window As Long, ByVal message As Long, _
    ByVal wParam As Long, ByVal text As String) As Long
Private Declare Function CreateWindow Lib "user32" Alias "CreateWindowExA" ( _
    ByVal exStyle As Long, ByVal className As String, ByVal caption As String, _
    ByVal style As Long, ByVal x As Long, ByVal y As Long, ByVal width As Long, _
    ByVal height As Long, ByVal parent As Long, ByVal menu As Long, _
    ByVal instance As Long, ByVal createData As Long) As Long
Private Declare Function ShowWindow Lib "user32" ( _
    ByVal window As Long, ByVal how As Long) As Long
Private Declare Function DestroyWindow Lib "user32" (ByVal window As Long) As Long
Private Declare Function GetStockObject Lib "gdi32" (ByVal kind As Long) As Long
Private Declare Function GetDeviceCaps Lib "gdi32" ( _
    ByVal dc As Long, ByVal capability As Long) As Long
Private Declare Function GetSysColor Lib "user32" (ByVal index As Long) As Long
Private Declare Function SelectObject Lib "gdi32" (ByVal dc As Long, ByVal item As Long) As Long
Private Declare Function SetDCPenColor Lib "gdi32" (ByVal dc As Long, ByVal color As Long) As Long
Private Declare Function SetDCBrushColor Lib "gdi32" (ByVal dc As Long, ByVal color As Long) As Long
Private Declare Function Rectangle Lib "gdi32" (ByVal dc As Long, _
    ByVal x As Long, ByVal y As Long, ByVal right As Long, ByVal bottom As Long) As Long
Private Declare Function Ellipse Lib "gdi32" (ByVal dc As Long, _
    ByVal x As Long, ByVal y As Long, ByVal right As Long, ByVal bottom As Long) As Long
Private Declare Function RoundRect Lib "gdi32" (ByVal dc As Long, _
    ByVal x As Long, ByVal y As Long, ByVal right As Long, ByVal bottom As Long, _
    ByVal cornerX As Long, ByVal cornerY As Long) As Long

Private Const PrintControl As Long = &H317
Private Const PrintParts As Long = &H1E
Private Const ChildWindow As Long = &H40000000
Private Const DisabledWindow As Long = &H8000000
Private Const PopupWindow As Long = &H80000000
Private Const ClientEdge As Long = &H200

' The window that holds a control while it draws itself, out of sight: edit
' controls draw only in a visible window. It answers their questions about
' colors as a WFC form does.
Private previewHolder As Long

Public Function PreviewColor(ByVal color As Long) As Long
    If (color And &H80000000) <> 0 Then
        PreviewColor = GetSysColor(color And 255)
    Else
        PreviewColor = color And &HFFFFFF
    End If
End Function

Public Function WindowsFormColor() As Long
    WindowsFormColor = GetSysColor(15)
    If LCase$(Items(0).Kind) = "vb.mdiform" Then WindowsFormColor = GetSysColor(12)
    If Items(0).CustomColor Then WindowsFormColor = PreviewColor(Items(0).BackColor)
End Function

Private Function PaintShape(ByVal dc As Long, ByVal id As Long, _
    ByVal x As Long, ByVal y As Long, ByVal w As Long, ByVal h As Long) As Boolean
    Dim shape As Long
    shape = Items(id).Shape
    If shape = 1 Or shape = 3 Or shape = 5 Then
        If w > h Then w = h
        h = w
    End If
    Call SelectObject(dc, GetStockObject(19))
    Call SetDCPenColor(dc, PreviewColor(Items(id).BorderColor))
    If Items(id).FillStyle = 1 Then
        Call SelectObject(dc, GetStockObject(5))
    Else
        Call SelectObject(dc, GetStockObject(18))
        Call SetDCBrushColor(dc, PreviewColor(Items(id).FillColor))
    End If
    Select Case shape
    Case 2, 3: PaintShape = Ellipse(dc, x, y, x + w, y + h) <> 0
    Case 4, 5: PaintShape = RoundRect(dc, x, y, x + w, y + h, 12, 12) <> 0
    Case Else: PaintShape = Rectangle(dc, x, y, x + w, y + h) <> 0
    End Select
End Function

' A picture or icon of a form's .frx, or Nothing.
Public Function EmbeddedPicture(ByVal formPath As String, _
                                ByVal value As String) As Object
    Dim reference As BinaryReference, size As Long, imageSize As Long, at As Long
    Dim temporary As String, f As Integer, data As String, folder As String
    On Error GoTo CleanUp
    If Not ParseBinaryReference(value, reference) Then Exit Function
    folder = ResolvePath(FolderOf(formPath), reference.FileName)
    If ExtensionOf(folder) <> "frx" Then Exit Function
    If FileLen(folder) > 16777216 Then Exit Function
    size = ReadFileBytes(folder)
    at = reference.Offset
    If at < 0 Or at > size - 12 Then Exit Function
    If DWordAt(at + 4) <> &H746C& Then Exit Function
    imageSize = DWordAt(at + 8)
    If imageSize <= 0 Or imageSize > size - at - 12 Then Exit Function
    If DWordAt(at) <> imageSize + 8 Then Exit Function
    f = FreeFile
    Open folder For Binary Access Read As #f
    data = Space$(imageSize)
    Get #f, at + 13, data
    Close #f
    f = 0
    temporary = EditorTempPath(Environ$("TEMP"))
    If Len(temporary) = 0 Then Exit Function
    f = FreeFile
    Open temporary For Binary Access Write As #f
    Put #f, 1, data
    Close #f
    f = 0
    Set EmbeddedPicture = LoadPicture(temporary)
CleanUp:
    On Error Resume Next
    If f <> 0 Then Close #f
    If Len(temporary) > 0 Then Kill temporary
End Function

Private Function PaintEmbeddedPicture(ByVal surface As Object, ByVal formPath As String, _
    ByVal id As Long, ByVal x As Double, ByVal y As Double, ByVal w As Double, _
    ByVal h As Double, ByVal scale As Double) As Boolean
    Dim image As Object, natural As Double
    On Error GoTo Failed
    Set image = EmbeddedPicture(formPath, Items(id).PictureReference)
    If image Is Nothing Then Exit Function
    If Not Items(id).Stretch Then
        natural = image.Width * 1440 / 2540 * scale
        If natural < w Then w = natural
        natural = image.Height * 1440 / 2540 * scale
        If natural < h Then h = natural
    End If
    surface.PaintPicture image, x, y, w, h
    PaintEmbeddedPicture = True
Failed:
End Function

Public Function PaintNativePreview(ByVal surface As Object, ByVal formPath As String, _
    ByVal id As Long, ByVal x As Double, ByVal y As Double, ByVal width As Double, _
    ByVal height As Double, ByVal clipLeft As Double, ByVal clipTop As Double, _
    ByVal clipRight As Double, ByVal clipBottom As Double, ByVal scale As Double) As Boolean
    Dim className As String, style As Long, extraStyle As Long, kind As String
    Dim dc As Long, hwnd As Long, parent As Long, label As String, font As Long
    Dim saved As Long, twipsX As Double, twipsY As Double
    Dim originX As Long, originY As Long, sizeX As Long, sizeY As Long
    Dim list As Boolean, listMessage As Long, align As Long, maximum As Long
    kind = LCase$(Items(id).Kind)
    Select Case kind
    Case "vb.commandbutton"
        className = "BUTTON": style = &H2000
        If Items(id).IsDefault Then style = style Or 1
    Case "vb.checkbox"
        className = "BUTTON": style = 2
        If Items(id).Alignment = 1 Then style = style Or &H20
    Case "vb.optionbutton"
        className = "BUTTON": style = 4
        If Items(id).Alignment = 1 Then style = style Or &H20
    Case "vb.frame"
        className = "BUTTON": style = 7
    Case "vb.label"
        className = "STATIC"
        align = Items(id).Alignment
        If align = 1 Then style = 2
        If align = 2 Then style = 1
        If Items(id).BorderStyle = 1 Then style = style Or &H800000
    Case "vb.textbox"
        className = "EDIT": style = &H80: extraStyle = ClientEdge
        align = Items(id).Alignment
        If align = 1 Then style = style Or 2
        If align = 2 Then style = style Or 1
        If Items(id).Multiline Then
            style = style Or &H44
            If (Items(id).ScrollBars And 1) <> 0 Then style = style Or &H100000
            If (Items(id).ScrollBars And 2) <> 0 Then style = style Or &H200000
        End If
        If Items(id).BorderStyle = 0 Then extraStyle = 0
        If Items(id).Locked Then style = style Or &H800
    Case "vb.listbox", "vb.dirlistbox", "vb.filelistbox"
        className = "LISTBOX": style = &H200101: extraStyle = ClientEdge
        list = True: listMessage = &H180
    Case "vb.combobox", "vb.drivelistbox"
        className = "COMBOBOX": style = &H200242
        If Items(id).ControlStyle = 1 Then style = &H200241
        If Items(id).ControlStyle = 2 Then style = &H200243
        If kind = "vb.drivelistbox" Then style = &H200243
        list = True: listMessage = &H143
    Case "vb.hscrollbar"
        className = "SCROLLBAR"
    Case "vb.vscrollbar"
        className = "SCROLLBAR": style = 1
    Case "vb.picturebox"
        className = "STATIC"
        If Items(id).BorderStyle <> 0 Then extraStyle = ClientEdge
    Case "vb.image"
        PaintNativePreview = PaintEmbeddedPicture(surface, formPath, id, x, y, width, height, scale)
        Exit Function
    Case "vb.line"
        surface.Line (x + (Items(id).X1 - Items(id).X) * scale, _
                      y + (Items(id).Y1 - Items(id).Y) * scale)- _
                     (x + (Items(id).X2 - Items(id).X) * scale, _
                      y + (Items(id).Y2 - Items(id).Y) * scale), _
                      PreviewColor(Items(id).BorderColor)
        PaintNativePreview = True
        Exit Function
    Case "vb.shape"
    Case "mscomctllib.progressbar", "comctllib.progressbar"
        className = "msctls_progress32"
    Case "mscomctllib.slider", "comctllib.slider"
        className = "msctls_trackbar32": style = 1
        If Items(id).ControlStyle = 1 Then style = style Or 2
    Case "mscomctl2.updown", "comct232.updown"
        className = "msctls_updown32"
    Case "mscomctllib.listview", "comctllib.listview"
        className = "SysListView32": style = 1: extraStyle = ClientEdge
    Case "mscomctllib.treeview", "comctllib.treeview"
        className = "SysTreeView32": style = 7: extraStyle = ClientEdge
    Case "mscomctllib.tabstrip", "comctllib.tabstrip"
        className = "SysTabControl32"
    Case "mscomctllib.statusbar", "comctllib.statusbar"
        className = "msctls_statusbar32": style = &HC
    Case "mscomctllib.toolbar", "comctllib.toolbar"
        className = "ToolbarWindow32": style = &HC
    Case "mscomctl2.dtpicker", "comct232.dtpicker"
        className = "SysDateTimePick32"
    Case "mscomctl2.monthview", "comct232.monthview"
        className = "SysMonthCal32"
    Case "mscomctllib.imagecombo"
        className = "ComboBoxEx32": style = 2
    Case Else
        Exit Function
    End Select
    If previewHolder = 0 Then
        previewHolder = CreateWindow(&H8000080, "STATIC", "", PopupWindow, _
                                     -32000, -32000, 10, 10, surface.hwnd, 0, 0, 0)
        HideFromScreen previewHolder
    End If
    parent = previewHolder
    If parent = 0 Then Exit Function
    dc = surface.hdc
    If dc = 0 Then Exit Function
    twipsX = 1440 / GetDeviceCaps(dc, 88)
    twipsY = 1440 / GetDeviceCaps(dc, 90)
    originX = CLng(x / twipsX)
    originY = CLng(y / twipsY)
    sizeX = CLng(width / twipsX)
    sizeY = CLng(height / twipsY)
    If sizeX < 1 Or sizeY < 1 Then Exit Function
    label = Items(id).LabelText
    If Items(id).LabelInResource Then
        label = PreviewResourceText(formPath, Items(id).LabelReference)
    End If
    If kind = "vb.shape" Then
        saved = SaveDC(dc)
        If saved = 0 Then Exit Function
        Call IntersectClipRect(dc, CLng(clipLeft / twipsX), CLng(clipTop / twipsY), _
                               CLng(clipRight / twipsX), CLng(clipBottom / twipsY))
        PaintNativePreview = PaintShape(dc, id, originX, originY, sizeX, sizeY)
        Call RestoreDC(dc, saved)
        Exit Function
    End If
    style = style Or ChildWindow Or &H10000000
    If Items(id).Disabled Then style = style Or DisabledWindow
    hwnd = CreateWindow(extraStyle, className, label, style, _
                        originX, originY, sizeX, sizeY, parent, 0, 0, 0)
    If hwnd = 0 Then Exit Function
    font = GetStockObject(17)
    Call SendMessage(hwnd, &H30, font, 0)
    If LCase$(Items(id).Kind) = "vb.checkbox" Then
        Call SendMessage(hwnd, &HF1, Items(id).Checked, 0)
    End If
    If LCase$(Items(id).Kind) = "vb.optionbutton" And Items(id).Checked <> 0 Then
        Call SendMessage(hwnd, &HF1, 1, 0)
    End If
    If list Then FillListPreview hwnd, listMessage, formPath, Items(id).ListReference
    If kind = "vb.drivelistbox" Then
        Call SendText(hwnd, &H143, 0, Environ$("SystemDrive"))
        Call SendMessage(hwnd, &H14E, 0, 0)
    End If
    If kind = "vb.dirlistbox" Then Call SendText(hwnd, &H180, 0, FolderOf(formPath))
    If className = "msctls_progress32" Or className = "msctls_trackbar32" Then
        maximum = 100
        If Items(id).HasMaximum Then maximum = Items(id).Maximum
        If className = "msctls_progress32" Then
            Call SendMessage(hwnd, &H406, Items(id).Minimum, maximum)
            Call SendMessage(hwnd, &H402, Items(id).Checked, 0)
        Else
            Call SendMessage(hwnd, &H407, 0, Items(id).Minimum)
            Call SendMessage(hwnd, &H408, 0, maximum)
            Call SendMessage(hwnd, &H405, 1, Items(id).Checked)
        End If
    End If
    saved = SaveDC(dc)
    If saved <> 0 Then
        Call IntersectClipRect(dc, CLng(clipLeft / twipsX), CLng(clipTop / twipsY), _
                               CLng(clipRight / twipsX), CLng(clipBottom / twipsY))
        Call IntersectClipRect(dc, originX, originY, originX + sizeX, originY + sizeY)
        Call SetViewportOrgEx(dc, originX, originY, 0)
        Call ShowWindow(previewHolder, 8)
        Call SendMessage(hwnd, PrintControl, dc, PrintParts)
        Call ShowWindow(previewHolder, 0)
        Call RestoreDC(dc, saved)
        PaintNativePreview = True
    End If
    Call DestroyWindow(hwnd)
    If kind = "vb.picturebox" And Len(Items(id).PictureReference) > 0 Then
        Call PaintEmbeddedPicture(surface, formPath, id, x + twipsX, y + twipsY, _
            width - 2 * twipsX, height - 2 * twipsY, scale)
    End If
End Function

Private Function PreviewResourceText(ByVal path As String, ByVal value As String) As String
    Dim item As BinaryReference, size As Long, length As Long
    If Not ParseBinaryReference(value, item) Then Exit Function
    size = ReadFileBytes(ResolvePath(FolderOf(path), item.FileName))
    If item.Offset < 0 Or item.Offset > size - 4 Then Exit Function
    length = DWordAt(item.Offset)
    If length < 0 Or length > size - 4 - item.Offset Then Exit Function
    PreviewResourceText = BytesText(item.Offset + 4, length)
End Function

Private Sub FillListPreview(ByVal hwnd As Long, ByVal message As Long, _
                            ByVal path As String, ByVal value As String)
    Dim item As BinaryReference, size As Long, length As Long
    Dim p As Long, last As Long, n As Long, i As Long
    If Not ParseBinaryReference(value, item) Then Exit Sub
    size = ReadFileBytes(ResolvePath(FolderOf(path), item.FileName))
    If item.Offset < 0 Or item.Offset > size - 6 Then Exit Sub
    length = DWordAt(item.Offset)
    If length < 2 Or length > size - 4 - item.Offset Then Exit Sub
    last = item.Offset + 4 + length
    n = WordAt(item.Offset + 4)
    If n > 100 Then n = 100
    p = item.Offset + 6
    For i = 1 To n
        If p > last - 2 Then Exit For
        length = WordAt(p)
        p = p + 2
        If length > last - p Then Exit For
        Call SendText(hwnd, message, 0, BytesText(p, length))
        p = p + length
    Next i
End Sub
