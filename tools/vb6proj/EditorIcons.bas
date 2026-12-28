Attribute VB_Name = "EditorIcons"
Option Explicit

' The pictures of the editor's commands. They come from Windows at run time:
' a stock icon of the shell, or a character of the icon font Windows has for
' its own toolbars. Both are asked for at the size they are drawn at, so they
' stay sharp at every resolution. What Windows has no picture for (the step
' commands), and everything on a Windows without that font, is drawn here.

Private Type IconRect
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function SHGetStockIconInfo Lib "shell32" ( _
    ByVal id As Long, ByVal flags As Long, info As Byte) As Long
Private Declare Function PrivateExtractIcons Lib "user32" _
    Alias "PrivateExtractIconsA" ( _
    ByVal file As String, ByVal index As Long, ByVal width As Long, _
    ByVal height As Long, icon As Long, id As Long, ByVal count As Long, _
    ByVal flags As Long) As Long
Private Declare Function DrawIconEx Lib "user32" ( _
    ByVal hdc As Long, ByVal x As Long, ByVal y As Long, ByVal icon As Long, _
    ByVal width As Long, ByVal height As Long, ByVal frame As Long, _
    ByVal brush As Long, ByVal flags As Long) As Long
Private Declare Function DrawState Lib "user32" Alias "DrawStateA" ( _
    ByVal hdc As Long, ByVal brush As Long, ByVal routine As Long, _
    ByVal data As Long, ByVal extra As Long, ByVal x As Long, ByVal y As Long, _
    ByVal width As Long, ByVal height As Long, ByVal flags As Long) As Long
Private Declare Function SelectObject Lib "gdi32" ( _
    ByVal hdc As Long, ByVal item As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal item As Long) As Long
Private Declare Function SetTextColor Lib "gdi32" ( _
    ByVal hdc As Long, ByVal color As Long) As Long
Private Declare Function SetBkMode Lib "gdi32" ( _
    ByVal hdc As Long, ByVal mode As Long) As Long
Private Declare Function GetTextFace Lib "gdi32" Alias "GetTextFaceA" ( _
    ByVal hdc As Long, ByVal size As Long, ByVal name As String) As Long
Private Declare Function DrawTextW Lib "user32" ( _
    ByVal hdc As Long, text As Integer, ByVal length As Long, _
    area As IconRect, ByVal flags As Long) As Long

Private stock(0 To 200) As Long
Private stockSize As Long
Private glyphFace As String
Private glyphKnown As Boolean

' The shell's stock icon `id` at `size` pixels; 0 when there is none. The
' shell says which file and place it is in; the structure has the icon handle
' before them, of the width of the process.
Private Function StockIcon(ByVal id As Long, ByVal size As Long) As Long
    Dim info(0 To 543) As Byte, path As String, i As Long, at As Long
    Dim index As Long, icon(0 To 1) As Long, number(0 To 1) As Long
    If size <> stockSize Then
        Erase stock
        stockSize = size
    End If
    If stock(id) <> 0 Then
        If stock(id) <> -1 Then StockIcon = stock(id)
        Exit Function
    End If
    stock(id) = -1
    On Error GoTo Missing
    If UCase$(Environ$("PROCESSOR_ARCHITECTURE")) = "X86" Then
        info(0) = 536 And 255: info(1) = 536 \ 256: at = 12
    Else
        info(0) = 544 And 255: info(1) = 544 \ 256: at = 20
    End If
    If SHGetStockIconInfo(id, 0, info(0)) <> 0 Then Exit Function
    index = info(at) + info(at + 1) * 256&
    If info(at + 3) >= 128 Then index = index - 65536
    For i = at + 4 To UBound(info) - 1 Step 2
        If info(i) = 0 And info(i + 1) = 0 Then Exit For
        If info(i + 1) <> 0 Then Exit Function
        path = path & Chr$(info(i))
    Next i
    If PrivateExtractIcons(path, index, size, size, icon(0), number(0), 1, 0) < 1 Then
        Exit Function
    End If
    If icon(0) = 0 Then Exit Function
    stock(id) = icon(0)
    StockIcon = icon(0)
Missing:
End Function

' Windows' icon font: Segoe Fluent Icons (Windows 11) or Segoe MDL2 Assets
' (Windows 10); "" on older ones.
Private Function GlyphFont(ByVal hdc As Long) As String
    Dim face As Variant, font As Long, before As Long, name As String
    If Not glyphKnown Then
        glyphKnown = True
        For Each face In Array("Segoe Fluent Icons", "Segoe MDL2 Assets")
            font = EditorFont(CStr(face), 16, 4)
            before = SelectObject(hdc, font)
            name = Space$(64)
            Call GetTextFace(hdc, 64, name)
            Call SelectObject(hdc, before)
            Call DeleteObject(font)
            If Left$(name, Len(face)) = face Then
                glyphFace = CStr(face)
                Exit For
            End If
        Next face
    End If
    GlyphFont = glyphFace
End Function

Private Function DrawGlyph(ByVal hdc As Long, ByVal code As Integer, ByVal x As Long, _
    ByVal y As Long, ByVal size As Long, ByVal color As Long) As Boolean
    Dim face As String, font As Long, before As Long, area As IconRect
    face = GlyphFont(hdc)
    If Len(face) = 0 Then Exit Function
    font = EditorFont(face, size, 4)
    If font = 0 Then Exit Function
    before = SelectObject(hdc, font)
    Call SetBkMode(hdc, 1)
    Call SetTextColor(hdc, color)
    area.Left = x: area.Top = y
    area.Right = x + size: area.Bottom = y + size
    Call DrawTextW(hdc, code, 1, area, &H925)
    Call SelectObject(hdc, before)
    Call DeleteObject(font)
    DrawGlyph = True
End Function

Public Sub DrawCommandIcon(ByVal surface As Object, ByVal name As String, _
    ByVal x As Long, ByVal y As Long, ByVal size As Long, ByVal enabled As Boolean)
    Dim hdc As Long, icon As Long, color As Long, unit As Long
    hdc = surface.hDC
    If hdc = 0 Then Exit Sub
    unit = size \ 16
    If unit < 1 Then unit = 1
    Select Case name
    Case "open"
        icon = StockIcon(4, size)
        If icon <> 0 Then
            If enabled Then
                Call DrawIconEx(hdc, x, y, icon, size, size, 0, 0, 3)
            Else
                Call DrawState(hdc, 0, 0, icon, 0, x, y, size, size, &H23)
            End If
            Exit Sub
        End If
        color = &H30A0D0
        If DrawGlyph(hdc, &HE838, x, y, size, IIf(enabled, color, &HA0A0A0)) Then Exit Sub
        surface.Line (x + unit, y + 4 * unit)-(x + 14 * unit, y + 13 * unit), color, BF
    Case "save"
        color = IIf(enabled, &HA04020, &HA0A0A0)
        If DrawGlyph(hdc, &HE74E, x, y, size, color) Then Exit Sub
        surface.Line (x + 2 * unit, y + 2 * unit)-(x + 13 * unit, y + 13 * unit), color, BF
        surface.Line (x + 5 * unit, y + 2 * unit)-(x + 10 * unit, y + 6 * unit), vbWhite, BF
    Case "run"
        color = IIf(enabled, &H308020, &HA0A0A0)
        If DrawGlyph(hdc, &HE768, x, y, size, color) Then Exit Sub
        Triangle surface, x + 4 * unit, y + 8 * unit, 6 * unit, color
    Case "build"
        color = IIf(enabled, &H605040, &HA0A0A0)
        If DrawGlyph(hdc, &HE90F, x, y, size, color) Then Exit Sub
        surface.Line (x + 3 * unit, y + 3 * unit)-(x + 12 * unit, y + 6 * unit), color, BF
        surface.Line (x + 7 * unit, y + 6 * unit)-(x + 8 * unit, y + 13 * unit), color, BF
    Case "debug"
        color = IIf(enabled, &H308020, &HA0A0A0)
        If DrawGlyph(hdc, &HEBE8, x, y, size, color) Then Exit Sub
        Triangle surface, x + 4 * unit, y + 8 * unit, 6 * unit, color
        surface.Line (x + 2 * unit, y + 2 * unit)-(x + 3 * unit, y + 13 * unit), color, BF
    Case "end"
        color = IIf(enabled, &H2020C0, &HA0A0A0)
        If DrawGlyph(hdc, &HE71A, x, y, size, color) Then Exit Sub
        surface.Line (x + 3 * unit, y + 3 * unit)-(x + 12 * unit, y + 12 * unit), color, BF
    Case "watch"
        color = IIf(enabled, &H905020, &HA0A0A0)
        If DrawGlyph(hdc, &HE7B3, x, y, size, color) Then Exit Sub
        surface.Circle (x + size \ 2, y + size \ 2), 5 * unit, color
    Case "breakpoint"
        color = IIf(enabled, &H2020C0, &HB8B8B8)
        surface.FillStyle = 0
        surface.FillColor = color
        surface.Circle (x + size \ 2, y + size \ 2), 5 * unit, color
        surface.FillStyle = 1
    Case "into", "over", "out"
        DrawStep surface, name, x, y, unit, enabled
    End Select
End Sub

Private Sub Triangle(ByVal surface As Object, ByVal x As Long, ByVal middle As Long, _
                     ByVal reach As Long, ByVal color As Long)
    Dim i As Long
    For i = 0 To reach
        surface.Line (x + i, middle - reach + i)-(x + i, middle + reach - i + 1), color
    Next i
End Sub

' An arrow going down to a statement, past it, or up from it.
Private Sub DrawStep(ByVal surface As Object, ByVal name As String, ByVal x As Long, _
    ByVal y As Long, ByVal unit As Long, ByVal enabled As Boolean)
    Dim color As Long, mark As Long, i As Long
    color = IIf(enabled, &HB06010, &HB8B8B8)
    mark = IIf(enabled, &H404040, &HB8B8B8)
    surface.Line (x + 5 * unit, y + 13 * unit)-(x + 11 * unit - 1, y + 15 * unit - 1), mark, BF
    Select Case name
    Case "into"
        surface.Line (x + 7 * unit, y + unit)-(x + 9 * unit - 1, y + 7 * unit), color, BF
        For i = 0 To 4 * unit
            surface.Line (x + 4 * unit + i - unit \ 2, y + 7 * unit + i)- _
                         (x + 12 * unit - i + unit \ 2, y + 7 * unit + i), color
        Next i
    Case "out"
        surface.Line (x + 7 * unit, y + 5 * unit)-(x + 9 * unit - 1, y + 11 * unit), color, BF
        For i = 0 To 4 * unit
            surface.Line (x + 8 * unit - i, y + unit + i)-(x + 8 * unit + i, y + unit + i), color
        Next i
    Case "over"
        surface.Line (x + 2 * unit, y + 4 * unit)-(x + 4 * unit - 1, y + 10 * unit), color, BF
        surface.Line (x + 2 * unit, y + 3 * unit)-(x + 11 * unit, y + 5 * unit - 1), color, BF
        surface.Line (x + 10 * unit, y + 3 * unit)-(x + 12 * unit - 1, y + 7 * unit), color, BF
        For i = 0 To 4 * unit
            surface.Line (x + 7 * unit + i, y + 7 * unit + i)- _
                         (x + 15 * unit - i, y + 7 * unit + i), color
        Next i
    End Select
End Sub
