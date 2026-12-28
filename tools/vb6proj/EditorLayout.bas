Attribute VB_Name = "EditorLayout"
Option Explicit

Private Declare Function MoveFileEx Lib "kernel32" Alias "MoveFileExA" ( _
    ByVal source As String, ByVal target As String, ByVal flags As Long) As Long
Private Declare Function GetTempFileName Lib "kernel32" Alias "GetTempFileNameA" ( _
    ByVal folder As String, ByVal prefix As String, ByVal unique As Long, _
    ByVal fileName As String) As Long

Public Function EditorTempPath(ByVal folder As String) As String
    Dim path As String
    path = Space$(260)
    If GetTempFileName(folder, "wfc", 0, path) <> 0 Then
        EditorTempPath = Left$(path, InStr(path, Chr$(0)) - 1)
    End If
End Function

Public Function CreateEditorFile(ByVal path As String, ByVal text As String) As Boolean
    Dim temporary As String, f As Integer
    On Error GoTo CleanUp
    temporary = EditorTempPath(FolderOf(path))
    If Len(temporary) = 0 Then Exit Function
    f = FreeFile
    Open temporary For Binary Access Write As #f
    Put #f, 1, text
    Close #f
    f = 0
    CreateEditorFile = MoveFileEx(temporary, path, 0) <> 0
CleanUp:
    On Error Resume Next
    If f <> 0 Then Close #f
    If Len(temporary) > 0 And Not CreateEditorFile Then Kill temporary
End Function

Public Type EditorItem
    Name As String
    Kind As String
    Index As String
    Parent As Long
    First As Long
    Last As Long
    X As Long
    Y As Long
    W As Long
    H As Long
    TabOrder As Long
    ScaleMode As Long
    ScaleW As String
    ScaleH As String
    AbsX As Long
    AbsY As Long
    LabelKey As String
    LabelText As String
    LabelInResource As Boolean
    LabelReference As String
    ListReference As String
    Checked As Long
    Disabled As Boolean
    Alignment As Long
    BorderStyle As Long
    ControlStyle As Long
    ScrollBars As Long
    BackColor As Long
    CustomColor As Boolean
    Multiline As Boolean
    Locked As Boolean
    IsDefault As Boolean
    X1 As Long
    Y1 As Long
    X2 As Long
    Y2 As Long
    Shape As Long
    BorderColor As Long
    FillColor As Long
    FillStyle As Long
    Minimum As Long
    Maximum As Long
    HasMaximum As Boolean
    PictureReference As String
    Stretch As Boolean
    ControlBox As Boolean
    MinButton As Boolean
    MaxButton As Boolean
    MdiChild As Boolean
    IconReference As String
    Hidden As Boolean
    MenuChecked As Boolean
    Shortcut As String
End Type

Public Items() As EditorItem
Public ItemCount As Long

Public Function LineEnding(ByVal text As String) As String
    LineEnding = vbLf
    If InStr(text, vbCrLf) > 0 Then LineEnding = vbCrLf
End Function

Public Function SaveEditorFile(ByVal path As String, ByVal oldText As String, _
                               ByVal newText As String) As String
    Dim diskText As String, temporary As String, attempt As Long
    If Not ReadFileText(path, diskText) Then
        SaveEditorFile = "Cannot read the original file."
        Exit Function
    End If
    If diskText <> oldText Then
        SaveEditorFile = "The file changed on disk. Reopen it to load that version."
        Exit Function
    End If
    Do
        temporary = path & ".wfceditor-" & Hex$(CLng(Timer * 1000)) & _
                    "-" & CStr(attempt)
        attempt = attempt + 1
    Loop While FileExists(temporary) Or FileExists(temporary & ".vb6proj-new")
    If Not WriteFileText(temporary, newText) Then
        SaveEditorFile = "Cannot prepare the edited file."
    ElseIf MoveFileEx(temporary, path, 1) = 0 Then
        SaveEditorFile = "Cannot replace the original file."
    End If
    On Error Resume Next
    If FileExists(temporary) Then Kill temporary
    If FileExists(temporary & ".vb6proj-new") Then Kill temporary & ".vb6proj-new"
End Function

Private Function LineText(ByVal rowText As String) As String
    If Right$(rowText, 1) = vbCr Then rowText = Left$(rowText, Len(rowText) - 1)
    LineText = Trim$(Replace(rowText, vbTab, " "))
End Function

' Find a comment after the value. Doubled quote pairs leave the state alone.
Private Function ValueEnd(ByVal rowText As String, ByVal start As Long) As Long
    Dim quoted As Boolean, i As Long, ch As String
    i = start
    Do While i <= Len(rowText)
        ch = Mid$(rowText, i, 1)
        If ch = """" Then quoted = Not quoted
        If Not quoted And (ch = "'" Or ch = vbCr) Then Exit Do
        i = i + 1
    Loop
    Do While i > start
        ch = Mid$(rowText, i - 1, 1)
        If ch <> " " And ch <> vbTab Then Exit Do
        i = i - 1
    Loop
    ValueEnd = i
End Function

Private Function IsTrue(ByVal value As String) As Boolean
    IsTrue = Val(value) <> 0 Or LCase$(value) = "true"
End Function

Private Sub ReadProperty(ByVal id As Long, ByVal rowText As String)
    Dim equalAt As Long, key As String, value As String
    equalAt = InStr(rowText, "=")
    If equalAt = 0 Then Exit Sub
    key = LCase$(Trim$(Left$(rowText, equalAt - 1)))
    value = Trim$(Mid$(rowText, equalAt + 1, _
                      ValueEnd(rowText, equalAt + 1) - equalAt - 1))
    Select Case key
    Case "left": Items(id).X = CLng(Val(value))
    Case "top": Items(id).Y = CLng(Val(value))
    Case "clientwidth", "width": Items(id).W = CLng(Val(value))
    Case "clientheight", "height": Items(id).H = CLng(Val(value))
    Case "tabindex": Items(id).TabOrder = CLng(Val(value))
    Case "index": Items(id).Index = value
    Case "scalemode": Items(id).ScaleMode = CLng(Val(value))
    Case "scalewidth": Items(id).ScaleW = value
    Case "scaleheight": Items(id).ScaleH = value
    Case "value": Items(id).Checked = CLng(Val(value))
    Case "min": Items(id).Minimum = CLng(Val(value))
    Case "max"
        Items(id).Maximum = CLng(Val(value))
        Items(id).HasMaximum = True
    Case "x1": Items(id).X1 = CLng(Val(value))
    Case "y1": Items(id).Y1 = CLng(Val(value))
    Case "x2": Items(id).X2 = CLng(Val(value))
    Case "y2": Items(id).Y2 = CLng(Val(value))
    Case "shape": Items(id).Shape = CLng(Val(value))
    Case "bordercolor": Items(id).BorderColor = CLng(Val(value))
    Case "fillcolor": Items(id).FillColor = CLng(Val(value))
    Case "fillstyle": Items(id).FillStyle = CLng(Val(value))
    Case "picture": Items(id).PictureReference = value
    Case "stretch": Items(id).Stretch = Val(value) <> 0
    Case "enabled": Items(id).Disabled = Not IsTrue(value)
    Case "visible": Items(id).Hidden = Not IsTrue(value)
    Case "checked": Items(id).MenuChecked = IsTrue(value)
    Case "shortcut": Items(id).Shortcut = value
    Case "controlbox": Items(id).ControlBox = IsTrue(value)
    Case "minbutton": Items(id).MinButton = IsTrue(value)
    Case "maxbutton": Items(id).MaxButton = IsTrue(value)
    Case "mdichild": Items(id).MdiChild = IsTrue(value)
    Case "icon": Items(id).IconReference = value
    Case "alignment": Items(id).Alignment = CLng(Val(value))
    Case "borderstyle": Items(id).BorderStyle = CLng(Val(value))
    Case "style": Items(id).ControlStyle = CLng(Val(value))
    Case "scrollbars": Items(id).ScrollBars = CLng(Val(value))
    Case "multiline": Items(id).Multiline = Val(value) <> 0
    Case "locked": Items(id).Locked = Val(value) <> 0
    Case "default": Items(id).IsDefault = Val(value) <> 0
    Case "backcolor"
        Items(id).BackColor = CLng(Val(value))
        Items(id).CustomColor = True
    Case "list": Items(id).ListReference = value
    End Select
    If key = LCase$(Items(id).LabelKey) Then
        Items(id).LabelInResource = Left$(value, 2) = "$""" Or _
            (Right$(value, 1) <> """" And InStr(value, """:") > 0)
        Items(id).LabelReference = value
        If Not Items(id).LabelInResource Then
            Items(id).LabelText = Replace(Unquote(value), """""", """")
        End If
    End If
End Sub

Public Function ReadLayout(ByVal text As String) As Boolean
    Dim lines() As String, rowText As String, lower As String, rest As String
    Dim at As Long, current As Long, id As Long, spaceAt As Long, depth As Long
    On Error GoTo Invalid
    lines = Split(text, vbLf)
    ItemCount = 0
    current = -1
    ReDim Items(0 To UBound(lines))
    For at = 0 To UBound(lines)
        rowText = LineText(lines(at))
        lower = LCase$(rowText)
        If Left$(lower, 14) = "beginproperty " Then
            depth = depth + 1
        ElseIf lower = "endproperty" Then
            If depth = 0 Then GoTo Invalid
            depth = depth - 1
        ElseIf depth = 0 Then
            If Left$(lower, 6) = "begin " Then
                rest = Trim$(Mid$(rowText, 7))
                spaceAt = InStr(rest, " ")
                If spaceAt = 0 Then GoTo Invalid
                id = ItemCount
                ItemCount = ItemCount + 1
                Items(id).First = at
                Items(id).Parent = current
                Items(id).Kind = Left$(rest, spaceAt - 1)
                Items(id).Name = Trim$(Mid$(rest, spaceAt + 1))
                Items(id).TabOrder = -1
                Items(id).ScaleMode = 1
                Items(id).FillStyle = 1
                Select Case LCase$(Items(id).Kind)
                Case "vb.textbox", "vb.combobox"
                    Items(id).LabelKey = "Text"
                    Items(id).BorderStyle = 1
                Case "vb.picturebox": Items(id).BorderStyle = 1
                Case "vb.form", "vb.mdiform"
                    Items(id).BorderStyle = 2
                    Items(id).ControlBox = True
                    Items(id).MinButton = True
                    Items(id).MaxButton = True
                End Select
                Select Case LCase$(Items(id).Kind)
                Case "vb.form", "vb.mdiform", "vb.commandbutton", "vb.label", _
                     "vb.checkbox", "vb.optionbutton", "vb.frame", "vb.menu"
                    Items(id).LabelKey = "Caption"
                End Select
                current = id
            ElseIf lower = "end" Then
                If current < 0 Then GoTo Invalid
                Items(current).Last = at
                If current = 0 Then Exit For
                current = Items(current).Parent
            ElseIf current >= 0 Then
                If Left$(lower, 10) = "attribute " Then GoTo Invalid
                ReadProperty current, lines(at)
            End If
        End If
    Next at
    If ItemCount = 0 Or depth <> 0 Then GoTo Invalid
    If Items(0).Last <= Items(0).First Then GoTo Invalid
    lower = LCase$(Items(0).Kind)
    If lower <> "vb.form" And lower <> "vb.mdiform" Then GoTo Invalid
    For id = 1 To ItemCount - 1
        current = Items(id).Parent
        If LCase$(Items(id).Kind) = "vb.line" Then
            Items(id).X = Items(id).X1
            If Items(id).X2 < Items(id).X Then Items(id).X = Items(id).X2
            Items(id).Y = Items(id).Y1
            If Items(id).Y2 < Items(id).Y Then Items(id).Y = Items(id).Y2
            Items(id).W = Abs(CDbl(Items(id).X2) - Items(id).X1) + 30
            Items(id).H = Abs(CDbl(Items(id).Y2) - Items(id).Y1) + 30
        End If
        Items(id).AbsX = Items(current).AbsX + Items(id).X
        Items(id).AbsY = Items(current).AbsY + Items(id).Y
    Next id
    ReadLayout = True
    Exit Function
Invalid:
    ItemCount = 0
End Function

Public Function IsContainer(ByVal id As Long) As Boolean
    Select Case LCase$(Items(id).Kind)
    Case "vb.form", "vb.mdiform", "vb.frame", "vb.picturebox"
        IsContainer = True
    End Select
End Function

Private Function IndentOf(ByVal rowText As String) As String
    Dim at As Long, ch As String
    at = 1
    Do While at <= Len(rowText)
        ch = Mid$(rowText, at, 1)
        If ch <> " " And ch <> vbTab Then Exit Do
        at = at + 1
    Loop
    IndentOf = Left$(rowText, at - 1)
End Function

Private Function PropertyLine(ByVal indent As String, ByVal key As String, _
                              ByVal value As String) As String
    PropertyLine = indent & key & Space$(16 - Len(key)) & "=   " & value
End Function

' Change only the selected block's own property, above any nested controls.
' A note names the value as VB6 does (1  'Fixed Single), in place of the old one.
Public Function SetLayoutValue(ByVal text As String, ByVal id As Long, _
                               ByVal key As String, ByVal value As String, _
                               Optional ByVal note As String = "") As String
    Dim lines() As String, at As Long, first As Long, start As Long, depth As Long
    Dim children As Long
    Dim rowText As String, lower As String, equalAt As Long, ending As String
    Dim indent As String, ch As String
    lines = Split(text, vbLf)
    first = Items(id).First
    For at = first + 1 To Items(id).Last - 1
        rowText = lines(at)
        lower = LCase$(LineText(rowText))
        If Left$(lower, 14) = "beginproperty " Then
            depth = depth + 1
        ElseIf lower = "endproperty" Then
            depth = depth - 1
        ElseIf depth = 0 Then
            equalAt = 0
            If Left$(lower, 6) = "begin " Then
                children = children + 1
            ElseIf lower = "end" Then
                children = children - 1
            ElseIf children = 0 Then
                equalAt = InStr(rowText, "=")
            End If
            If equalAt > 0 Then
                If LCase$(LineText(Left$(rowText, equalAt - 1))) = LCase$(key) Then
                    start = equalAt + 1
                    Do While start <= Len(rowText)
                        ch = Mid$(rowText, start, 1)
                        If ch <> " " And ch <> vbTab Then Exit Do
                        start = start + 1
                    Loop
                    ch = Mid$(rowText, ValueEnd(rowText, start))
                    If Len(note) > 0 Then
                        ch = "  '" & note
                        If Right$(rowText, 1) = vbCr Then ch = ch & vbCr
                    End If
                    lines(at) = Left$(rowText, start - 1) & value & ch
                    SetLayoutValue = Join(lines, vbLf)
                    Exit Function
                End If
            End If
        End If
    Next at
    ending = LineEnding(text)
    indent = IndentOf(lines(first)) & "   "
    If Len(note) > 0 Then value = value & "  '" & note
    lines(first) = lines(first) & vbLf & PropertyLine(indent, key, value)
    If ending = vbCrLf Then lines(first) = lines(first) & vbCr
    SetLayoutValue = Join(lines, vbLf)
End Function

Public Function ResizeForm(ByVal text As String, ByVal width As String, _
                            ByVal height As String) As String
    If width <> CStr(Items(0).W) Then
        If Items(0).ScaleMode = 1 And Items(0).ScaleW = CStr(Items(0).W) Then
            text = ChangeLayoutValue(text, 0, "ScaleWidth", width)
        End If
        text = ChangeLayoutValue(text, 0, "ClientWidth", width)
    End If
    If height <> CStr(Items(0).H) Then
        If Items(0).ScaleMode = 1 And Items(0).ScaleH = CStr(Items(0).H) Then
            text = ChangeLayoutValue(text, 0, "ScaleHeight", height)
        End If
        text = ChangeLayoutValue(text, 0, "ClientHeight", height)
    End If
    ResizeForm = text
End Function

Public Function ChangeLayoutValue(ByVal text As String, ByVal id As Long, _
                                  ByVal key As String, ByVal value As String, _
                                  Optional ByVal note As String = "") As String
    ChangeLayoutValue = SetLayoutValue(text, id, key, value, note)
    ' Subsequent property edits need fresh offsets if a line was inserted.
    Call ReadLayout(ChangeLayoutValue)
End Function

Public Function AddLayoutItem(ByVal text As String, ByVal parent As Long, _
                              ByVal kind As String) As String
    Dim lines() As String, indent As String, block As String, ending As String
    Dim name As String, labelKey As String, width As Long, height As Long
    Dim i As Long, suffix As Long, position As Long, tabOrder As Long
    Select Case kind
    Case "CommandButton": width = 1440: height = 420: labelKey = "Caption"
    Case "Label": width = 1440: height = 300: labelKey = "Caption"
    Case "TextBox": width = 1800: height = 360: labelKey = "Text"
    Case "CheckBox", "OptionButton"
        width = 1440: height = 360: labelKey = "Caption"
    Case "Frame": width = 2400: height = 1440: labelKey = "Caption"
    Case "PictureBox": width = 2400: height = 1440
    Case "ListBox", "DirListBox", "FileListBox": width = 1800: height = 960
    Case "ComboBox", "DriveListBox": width = 1800: height = 315
    Case "HScrollBar": width = 1800: height = 255
    Case "VScrollBar": width = 255: height = 1440
    Case "Image", "Shape": width = 1440: height = 900
    Case "Line", "Timer"
    Case Else: Exit Function
    End Select
    Do While Not IsContainer(parent)
        parent = Items(parent).Parent
        If parent < 0 Then Exit Function
    Loop
    tabOrder = -1
    For i = 0 To ItemCount - 1
        If Items(i).TabOrder > tabOrder Then tabOrder = Items(i).TabOrder
        If Items(i).Parent = parent Then position = position + 1
    Next i
    position = 120 * (1 + (position Mod 8))
    suffix = 1
    Do
        name = kind & CStr(suffix)
        For i = 0 To ItemCount - 1
            If LCase$(Items(i).Name) = LCase$(name) Then Exit For
        Next i
        suffix = suffix + 1
    Loop Until i = ItemCount
    lines = Split(text, vbLf)
    ending = LineEnding(text)
    indent = IndentOf(lines(Items(parent).First)) & "   "
    block = indent & "Begin VB." & kind & " " & name & ending
    If Len(labelKey) > 0 Then
        block = block & PropertyLine(indent & "   ", labelKey, _
                                     """" & name & """") & ending
    End If
    indent = indent & "   "
    If kind = "Line" Then
        block = block & PropertyLine(indent, "X1", CStr(position)) & ending
        block = block & PropertyLine(indent, "Y1", CStr(position)) & ending
        block = block & PropertyLine(indent, "X2", CStr(position + 1440)) & ending
        block = block & PropertyLine(indent, "Y2", CStr(position + 360)) & ending
    Else
        block = block & PropertyLine(indent, "Left", CStr(position)) & ending
        block = block & PropertyLine(indent, "Top", CStr(position)) & ending
        If kind <> "Timer" Then
            block = block & PropertyLine(indent, "Height", CStr(height)) & ending
            block = block & PropertyLine(indent, "Width", CStr(width)) & ending
            If kind <> "Shape" And kind <> "Image" Then
                block = block & PropertyLine(indent, "TabIndex", CStr(tabOrder + 1)) & ending
            End If
        End If
    End If
    block = block & Left$(indent, Len(indent) - 3) & "End" & ending
    lines(Items(parent).Last) = block & lines(Items(parent).Last)
    AddLayoutItem = Join(lines, vbLf)
End Function
