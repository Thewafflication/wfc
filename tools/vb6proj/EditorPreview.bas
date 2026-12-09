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
Private Declare Function DestroyWindow Lib "user32" (ByVal window As Long) As Long
Private Declare Function GetStockObject Lib "gdi32" (ByVal kind As Long) As Long
Private Declare Function GetDeviceCaps Lib "gdi32" ( _
    ByVal dc As Long, ByVal capability As Long) As Long
Private Declare Function GetSysColor Lib "user32" (ByVal index As Long) As Long

Private Const PrintControl As Long = &H317
Private Const PrintParts As Long = &H1E
Private Const ChildWindow As Long = &H40000000
Private Const DisabledWindow As Long = &H8000000
Private Const ClientEdge As Long = &H200

Public Function WindowsFormColor() As Long
    WindowsFormColor = GetSysColor(15)
    If Items(0).CustomColor Then
        If (Items(0).BackColor And &H80000000) <> 0 Then
            WindowsFormColor = GetSysColor(Items(0).BackColor And 255)
        Else
            WindowsFormColor = Items(0).BackColor And &HFFFFFF
        End If
    End If
End Function

Public Function PaintNativePreview(ByVal surface As Object, ByVal formPath As String, _
    ByVal id As Long, ByVal x As Double, ByVal y As Double, ByVal width As Double, _
    ByVal height As Double, ByVal clipStart As Long, _
    ByVal clipRight As Double, ByVal clipBottom As Double) As Boolean
    Dim className As String, style As Long, extraStyle As Long
    Dim dc As Long, hwnd As Long, parent As Long, label As String, font As Long
    Dim saved As Long, twipsX As Double, twipsY As Double
    Dim originX As Long, originY As Long, sizeX As Long, sizeY As Long
    Dim list As Boolean, listMessage As Long, align As Long
    Select Case LCase$(Items(id).Kind)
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
    Case "vb.listbox"
        className = "LISTBOX": style = &H200101: extraStyle = ClientEdge
        list = True: listMessage = &H180
    Case "vb.combobox"
        className = "COMBOBOX": style = &H200242
        If Items(id).ControlStyle = 1 Then style = &H200241
        If Items(id).ControlStyle = 2 Then style = &H200243
        list = True: listMessage = &H143
    Case "vb.hscrollbar"
        className = "SCROLLBAR"
    Case "vb.vscrollbar"
        className = "SCROLLBAR": style = 1
    Case "vb.picturebox"
        className = "STATIC"
        If Items(id).BorderStyle <> 0 Then extraStyle = ClientEdge
    Case Else
        Exit Function
    End Select
    parent = surface.hwnd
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
    style = style Or ChildWindow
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
    saved = SaveDC(dc)
    If saved <> 0 Then
        Call IntersectClipRect(dc, CLng(clipStart / twipsX), CLng(clipStart / twipsY), _
                               CLng(clipRight / twipsX), CLng(clipBottom / twipsY))
        Call IntersectClipRect(dc, originX, originY, originX + sizeX, originY + sizeY)
        Call SetViewportOrgEx(dc, originX, originY, 0)
        Call SendMessage(hwnd, PrintControl, dc, PrintParts)
        Call RestoreDC(dc, saved)
        PaintNativePreview = True
    End If
    Call DestroyWindow(hwnd)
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
