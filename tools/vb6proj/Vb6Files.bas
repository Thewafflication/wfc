Attribute VB_Name = "Vb6Files"
' Readers for the files of a Visual Basic 6 project: the text files (.vbp,
' .vbg, .vbw, and the design part of .frm, .ctl, .pag, .dob, .dsr), the
' binary companions they point into (.frx, .ctx, .pgx, .dox, .dsx) and
' Win32 resource files (.res). Read-only. The console program (Vb6Proj.bas)
' and a later forms program share this module.
Option Explicit

' One "Key=Value" line of a .vbp, .vbg or .vbw, with the [Section] it is in.
Public Type KeyEntry
    Section As String
    Key As String
    Value As String
End Type

' One "Begin <class> <name>" block of a form description.
Public Type FormObject
    Depth As Long
    ClassName As String
    Name As String
    Index As String     ' its index in a control array, or ""
    Line As Long
End Type

' A property whose value lives in the binary companion:
' Picture = "Form1.frx":0042 or Caption = $"Form1.frx":0000.
Public Type BinaryReference
    ObjectName As String
    ObjectIndex As String   ' its index in a control array, or ""
    ObjectNumber As Long    ' which FormObject it belongs to
    PropertyName As String
    FileName As String
    Offset As Long
    IsString As Boolean
    Line As Long
End Type

' One record of a binary companion, as the references and its bytes give it.
Public Type BinaryRecord
    Offset As Long
    Extent As Long      ' bytes to the next referenced record or the end
    Length As Long      ' bytes its own header covers, or -1
    Kind As String      ' picture, text, list, itemdata, data, empty, bad
    Detail As String
    Problem As String
End Type

' One resource of a .res file.
Public Type ResourceEntry
    TypeId As Long      ' 0 when the type is a name
    TypeName As String
    NameId As Long      ' 0 when the resource has a name
    NameText As String
    Language As Long
    Flags As Long
    DataOffset As Long
    DataSize As Long
End Type

' ---------------------------------------------------------------------------
' Bytes and numbers

' The bytes of the file read last. They live here rather than being passed
' around: wfc copies an array argument on every call. (wfc's compiler
' cannot Get into an array yet, so wfc runs this program interpreted.)
Private buffer() As Byte

' Reads a whole file into the buffer that ByteAt, WordAt and the readers
' below look at; returns its length, or -1 when it cannot be read.
Public Function ReadFileBytes(ByVal path As String) As Long
    Dim f As Integer, n As Long
    On Error GoTo Failed
    If Len(Dir$(path)) = 0 Then GoTo Failed
    f = FreeFile
    Open path For Binary Access Read As #f
    n = LOF(f)
    If n > 0 Then
        ReDim buffer(0 To n - 1)
        Get #f, 1, buffer
    Else
        ReDim buffer(0 To 0)
    End If
    Close #f
    ReadFileBytes = n
    Exit Function
Failed:
    ReadFileBytes = -1
End Function

Public Function ByteAt(ByVal at As Long) As Long
    ByteAt = buffer(at)
End Function

Public Function WordAt(ByVal at As Long) As Long
    WordAt = buffer(at) Or (buffer(at + 1) * 256&)
End Function

Public Function DWordAt(ByVal at As Long) As Long
    Dim high As Long
    high = buffer(at + 3)
    If high >= 128 Then high = high - 256
    DWordAt = buffer(at) Or (buffer(at + 1) * 256&) Or (buffer(at + 2) * 65536) _
        Or (high * 16777216)
End Function

Public Function BigEndianAt(ByVal at As Long) As Long
    BigEndianAt = buffer(at + 3) Or (buffer(at + 2) * 256&) Or _
        (buffer(at + 1) * 65536)
    If buffer(at) < 128 Then
        BigEndianAt = BigEndianAt Or (buffer(at) * 16777216)
    End If
End Function

' The number as the .frm writes an offset: at least four hex digits.
Public Function HexOffset(ByVal value As Long) As String
    Dim text As String
    text = Hex$(value)
    If Len(text) < 4 Then text = String$(4 - Len(text), "0") & text
    HexOffset = text
End Function

Public Function HexByte(ByVal value As Long) As String
    HexByte = Right$("0" & Hex$(value), 2)
End Function

' Bytes as text: printable ASCII kept, the rest shown as ".".
Public Function PrintableBytes(ByVal at As Long, _
                               ByVal count As Long) As String
    Dim i As Long, text As String, c As Long
    For i = at To at + count - 1
        c = buffer(i)
        If c >= 32 And c < 127 Then
            text = text & Chr$(c)
        Else
            text = text & "."
        End If
    Next
    PrintableBytes = text
End Function

' Bytes as a string (one character per byte).
Public Function BytesText(ByVal at As Long, _
                          ByVal count As Long) As String
    Dim i As Long, text As String
    For i = at To at + count - 1
        text = text & Chr$(buffer(i))
    Next
    BytesText = text
End Function

' Text in quotes, cut to `limit` characters, with line breaks shown as \n.
Public Function Quoted(ByVal text As String, ByVal limit As Long) As String
    Dim cut As Boolean
    If Len(text) > limit Then
        text = Left$(text, limit)
        cut = True
    End If
    text = Replace(text, vbCrLf, "\n")
    text = Replace(text, vbCr, "\n")
    text = Replace(text, vbLf, "\n")
    text = Replace(text, vbTab, "\t")
    text = Replace(text, """", """""")
    If cut Then
        Quoted = """" & text & """..."
    Else
        Quoted = """" & text & """"
    End If
End Function

' ---------------------------------------------------------------------------
' Paths

Public Function FileTitle(ByVal path As String) As String
    Dim i As Long
    For i = Len(path) To 1 Step -1
        If Mid$(path, i, 1) = "\" Or Mid$(path, i, 1) = "/" Then Exit For
    Next
    FileTitle = Mid$(path, i + 1)
End Function

Public Function FolderOf(ByVal path As String) As String
    Dim i As Long
    For i = Len(path) To 1 Step -1
        If Mid$(path, i, 1) = "\" Or Mid$(path, i, 1) = "/" Then Exit For
    Next
    If i > 0 Then FolderOf = Left$(path, i)
End Function

' The lower-case extension without its dot.
Public Function ExtensionOf(ByVal path As String) As String
    Dim title As String, dot As Long
    title = FileTitle(path)
    dot = InStrRev(title, ".")
    If dot > 0 Then ExtensionOf = LCase$(Mid$(title, dot + 1))
End Function

' A path the project names, taken relative to the project's folder.
Public Function ResolvePath(ByVal folder As String, _
                            ByVal path As String) As String
    If Left$(path, 2) = "\\" Or Mid$(path, 2, 1) = ":" Or _
       Left$(path, 1) = "\" Or Left$(path, 1) = "/" Then
        ResolvePath = path
    Else
        ResolvePath = folder & path
    End If
End Function

Public Function FileExists(ByVal path As String) As Boolean
    On Error GoTo Missing
    FileExists = Len(Dir$(path)) > 0
    Exit Function
Missing:
    FileExists = False
End Function

' The text file a binary companion belongs to: Form1.frx -> Form1.frm.
Public Function TextFileFor(ByVal path As String) As String
    Dim ext As String, base As String, wanted As String
    ext = ExtensionOf(path)
    base = Left$(path, Len(path) - Len(ext))
    Select Case ext
    Case "frx": wanted = "frm"
    Case "ctx": wanted = "ctl"
    Case "pgx": wanted = "pag"
    Case "dox": wanted = "dob"
    Case "dsx", "dca": wanted = "dsr"
    End Select
    If Len(wanted) > 0 Then
        ' Dir$ gives the name as it is written on disk (ADDIN.DSR).
        If FileExists(base & wanted) Then
            TextFileFor = FolderOf(path) & Dir$(base & wanted)
        End If
    End If
End Function

' ---------------------------------------------------------------------------
' Key files: .vbp, .vbg, .vbw

' Reads the Key=Value lines of a project, group or workspace file. Returns
' the number of entries, or -1 when the file cannot be read.
Public Function ReadKeyFile(ByVal path As String, entries() As KeyEntry) As Long
    Dim f As Integer, text As String, section As String
    Dim count As Long, equals As Long
    On Error GoTo Failed
    If Not FileExists(path) Then GoTo Failed
    ReDim entries(0 To 0)
    f = FreeFile
    Open path For Input As #f
    Do While Not EOF(f)
        Line Input #f, text
        text = Trim$(text)
        If Left$(text, 1) = "[" And Right$(text, 1) = "]" Then
            section = Mid$(text, 2, Len(text) - 2)
        ElseIf Len(text) > 0 Then
            count = count + 1
            ReDim Preserve entries(0 To count - 1)
            entries(count - 1).Section = section
            equals = InStr(text, "=")
            If equals > 0 Then
                entries(count - 1).Key = Trim$(Left$(text, equals - 1))
                entries(count - 1).Value = Trim$(Mid$(text, equals + 1))
            Else
                entries(count - 1).Key = text
            End If
        End If
    Loop
    Close #f
    ReadKeyFile = count
    Exit Function
Failed:
    ReadKeyFile = -1
End Function

' A value without the quotes the file puts around it.
Public Function Unquote(ByVal text As String) As String
    If Len(text) >= 2 And Left$(text, 1) = """" And Right$(text, 1) = """" Then
        Unquote = Mid$(text, 2, Len(text) - 2)
    Else
        Unquote = text
    End If
End Function

' The file a project member line names: "Module1; Module1.bas" gives
' "Module1.bas", "Form1.frm" gives "Form1.frm".
Public Function MemberFile(ByVal value As String) As String
    Dim semicolon As Long
    semicolon = InStr(value, ";")
    If semicolon > 0 Then
        MemberFile = Trim$(Mid$(value, semicolon + 1))
    Else
        MemberFile = Trim$(value)
    End If
End Function

' The name part of "Module1; Module1.bas", or "".
Public Function MemberName(ByVal value As String) As String
    Dim semicolon As Long
    semicolon = InStr(value, ";")
    If semicolon > 0 Then MemberName = Trim$(Left$(value, semicolon - 1))
End Function

' What a project key names, or "" for a setting.
Public Function MemberKind(ByVal key As String) As String
    Select Case LCase$(key)
    Case "form": MemberKind = "form"
    Case "module": MemberKind = "module"
    Case "class": MemberKind = "class"
    Case "usercontrol": MemberKind = "user control"
    Case "propertypage": MemberKind = "property page"
    Case "userdocument": MemberKind = "user document"
    Case "designer": MemberKind = "designer"
    Case "relateddoc": MemberKind = "related document"
    Case "resfile32": MemberKind = "resources"
    End Select
End Function

' "*\G{GUID}#2.0#0#path#Description" or "{GUID}#2.0#0; file.ocx" as
' readable text.
Public Function DescribeReference(ByVal value As String) As String
    Dim parts() As String, text As String, head As String
    If Left$(value, 3) = "*\A" Then
        DescribeReference = "project " & Mid$(value, 4)
        Exit Function
    End If
    head = value
    If Left$(head, 3) = "*\G" Then head = Mid$(head, 4)
    If InStr(head, ";") > 0 Then
        ' Object={GUID}#2.0#0; MSCOMCTL.OCX
        parts = Split(Left$(head, InStr(head, ";") - 1), "#")
        text = Trim$(Mid$(head, InStr(head, ";") + 1))
        If UBound(parts) >= 1 Then
            text = text & "  " & parts(0) & " " & parts(1)
        End If
        DescribeReference = text
        Exit Function
    End If
    parts = Split(head, "#")
    If UBound(parts) >= 4 Then
        text = parts(4) & "  " & parts(0) & " " & parts(1) & "  " & parts(3)
    Else
        text = value
    End If
    DescribeReference = text
End Function

' ---------------------------------------------------------------------------
' Form descriptions: .frm, .ctl, .pag, .dob, .dsr

' Reads the design part of a form-like file: its objects and the properties
' kept in its binary companion. Returns False when the file cannot be read.
Public Function ReadFormFile(ByVal path As String, objects() As FormObject, _
                             objectCount As Long, refs() As BinaryReference, _
                             refCount As Long) As Boolean
    Dim f As Integer, text As String, lineNumber As Long
    Dim depth As Long, stack() As String, word() As String, owner() As Long
    Dim name As String, value As String, equals As Long
    Dim reference As BinaryReference, i As Long
    On Error GoTo Failed
    If Not FileExists(path) Then GoTo Failed
    objectCount = 0
    refCount = 0
    ReDim objects(0 To 0)
    ReDim refs(0 To 0)
    ReDim stack(0 To 64)
    ReDim owner(0 To 64)
    f = FreeFile
    Open path For Input As #f
    Do While Not EOF(f)
        Line Input #f, text
        lineNumber = lineNumber + 1
        text = Trim$(text)
        If depth = 0 And objectCount > 0 And Left$(text, 10) = "Attribute " Then
            Exit Do
        End If
        If Left$(text, 6) = "Begin " Then
            word = Split(Trim$(Mid$(text, 7)), " ")
            objectCount = objectCount + 1
            ReDim Preserve objects(0 To objectCount - 1)
            With objects(objectCount - 1)
                .Depth = depth
                .ClassName = word(0)
                If UBound(word) >= 1 Then .Name = Trim$(word(UBound(word)))
                .Line = lineNumber
                If depth <= 64 Then
                    stack(depth) = .Name
                    owner(depth) = objectCount - 1
                End If
            End With
            depth = depth + 1
        ElseIf text = "End" Then
            If depth > 0 Then depth = depth - 1
        ElseIf depth > 0 Then
            equals = InStr(text, "=")
            If equals > 0 And Left$(text, 14) <> "BeginProperty " Then
                name = Trim$(Left$(text, equals - 1))
                value = Trim$(Mid$(text, equals + 1))
                If LCase$(name) = "index" And depth <= 65 Then
                    objects(owner(depth - 1)).Index = value
                End If
                If ParseBinaryReference(value, reference) Then
                    reference.ObjectName = stack(depth - 1)
                    reference.ObjectNumber = owner(depth - 1)
                    reference.PropertyName = name
                    reference.Line = lineNumber
                    refCount = refCount + 1
                    ReDim Preserve refs(0 To refCount - 1)
                    refs(refCount - 1) = reference
                End If
            End If
        End If
    Loop
    Close #f
    ' An Index may come after the properties of its control.
    For i = 0 To refCount - 1
        refs(i).ObjectIndex = objects(refs(i).ObjectNumber).Index
    Next
    ReadFormFile = True
    Exit Function
Failed:
    ReadFormFile = False
End Function

' Parses `"Form1.frx":0042` or `$"Form1.frx":0042` (a comment may follow).
Public Function ParseBinaryReference(ByVal value As String, _
                                     reference As BinaryReference) As Boolean
    Dim at As Long, closing As Long, digits As String, c As String
    reference.IsString = False
    at = 1
    If Left$(value, 1) = "$" Then
        reference.IsString = True
        at = 2
    End If
    If Mid$(value, at, 1) <> """" Then Exit Function
    closing = InStr(at + 1, value, """")
    If closing = 0 Then Exit Function
    If Mid$(value, closing + 1, 1) <> ":" Then Exit Function
    reference.FileName = Mid$(value, at + 1, closing - at - 1)
    at = closing + 2
    Do While at <= Len(value)
        c = UCase$(Mid$(value, at, 1))
        If InStr("0123456789ABCDEF", c) = 0 Then Exit Do
        digits = digits & c
        at = at + 1
    Loop
    If Len(digits) = 0 Then Exit Function
    reference.Offset = CLng("&H" & digits)
    ParseBinaryReference = True
End Function

' ---------------------------------------------------------------------------
' Binary companions: .frx, .ctx, .pgx, .dox, .dsx

' The records the references point at, in file order, each described from
' its bytes. A record ends where the next referenced one starts. `framed`
' is False for a designer's .dsx, whose layout is not known: its records are
' only bytes.
Public Function ReadBinaryRecords(ByVal size As Long, _
                                  refs() As BinaryReference, _
                                  ByVal refCount As Long, _
                                  ByVal framed As Boolean, _
                                  records() As BinaryRecord) As Long
    Dim offsets() As Long, propertyOf() As String, stringOf() As Boolean
    Dim count As Long, i As Long, j As Long, swap As Long, found As Boolean
    Dim swapText As String, swapFlag As Boolean
    If refCount = 0 Then
        ReadBinaryRecords = 0
        Exit Function
    End If
    ReDim offsets(0 To refCount - 1)
    ReDim propertyOf(0 To refCount - 1)
    ReDim stringOf(0 To refCount - 1)
    For i = 0 To refCount - 1
        found = False
        For j = 0 To count - 1
            If offsets(j) = refs(i).Offset Then found = True
        Next
        If Not found Then
            offsets(count) = refs(i).Offset
            propertyOf(count) = refs(i).PropertyName
            stringOf(count) = refs(i).IsString
            count = count + 1
        End If
    Next
    For i = 1 To count - 1
        For j = i To 1 Step -1
            If offsets(j - 1) <= offsets(j) Then Exit For
            swap = offsets(j): offsets(j) = offsets(j - 1): offsets(j - 1) = swap
            swapText = propertyOf(j)
            propertyOf(j) = propertyOf(j - 1)
            propertyOf(j - 1) = swapText
            swapFlag = stringOf(j)
            stringOf(j) = stringOf(j - 1)
            stringOf(j - 1) = swapFlag
        Next
    Next
    ReDim records(0 To count - 1)
    For i = 0 To count - 1
        records(i).Offset = offsets(i)
        If i < count - 1 Then
            records(i).Extent = offsets(i + 1) - offsets(i)
        Else
            records(i).Extent = size - offsets(i)
        End If
        If framed Then
            DescribeRecord size, propertyOf(i), stringOf(i), records(i)
        ElseIf offsets(i) < 0 Or offsets(i) >= size Then
            records(i).Length = -1
            records(i).Kind = "bad"
            records(i).Problem = "the offset is past the end of the file"
        Else
            records(i).Length = -1
            records(i).Kind = "data"
            records(i).Detail = records(i).Extent & " bytes, layout not known"
        End If
    Next
    ReadBinaryRecords = count
End Function

' Every record is a 32-bit length and that many bytes. A picture's bytes are
' "lt" 00 00, the image's length and the image; a list's are a 16-bit count
' and each item as a 16-bit length and its text.
Public Sub DescribeRecord(ByVal size As Long, _
                          ByVal propertyName As String, _
                          ByVal isString As Boolean, record As BinaryRecord)
    Dim at As Long, n As Long, imageSize As Long
    at = record.Offset
    record.Length = -1
    If at < 0 Or at + 4 > size Then
        record.Kind = "bad"
        record.Problem = "the offset is past the end of the file"
        Exit Sub
    End If
    n = DWordAt(at)
    If n < 0 Or at + 4 + n > size Then
        record.Kind = "bad"
        record.Problem = "its length (" & n & ") runs past the end of the file"
        Exit Sub
    End If
    record.Length = 4 + n
    If isString Then
        record.Kind = "text"
        record.Detail = n & " characters " & Quoted(BytesText(at + 4, n), 60)
    ElseIf n = 0 Then
        record.Kind = "empty"
    ElseIf n >= 8 And DWordAt(at + 4) = &H746C& Then
        imageSize = DWordAt(at + 8)
        record.Kind = "picture"
        If imageSize <> n - 8 Or imageSize < 0 Then
            record.Problem = "the image length (" & imageSize & _
                ") does not match the record (" & n - 8 & ")"
            If imageSize < 0 Or imageSize > n - 8 Then imageSize = n - 8
        End If
        record.Detail = DescribeImage(at + 12, imageSize)
    ElseIf LCase$(propertyName) = "list" Then
        record.Kind = "list"
        record.Detail = DescribeList(at + 4, n)
    ElseIf LCase$(propertyName) = "itemdata" Then
        record.Kind = "itemdata"
        record.Detail = DescribeItemData(at + 4, n)
    Else
        record.Kind = "data"
        record.Detail = n & " bytes"
    End If
    If record.Length > record.Extent And Len(record.Problem) = 0 Then
        record.Problem = "it overlaps the record at " & _
            HexOffset(record.Offset + record.Extent)
    End If
End Sub

' "GIF image 64x64, 3425 bytes" from an image's first bytes.
Public Function DescribeImage(ByVal at As Long, _
                              ByVal size As Long) As String
    Dim text As String
    If size >= 26 And buffer(at) = 66 And buffer(at + 1) = 77 Then
        text = "bitmap " & DWordAt(at + 18) & "x" & _
            Abs(DWordAt(at + 22)) & ", " & WordAt(at + 28) & " bits"
    ElseIf size >= 6 And WordAt(at) = 0 And WordAt(at + 2) = 1 Then
        text = "icon, " & WordAt(at + 4) & " image(s)"
        If size >= 8 Then text = text & ", first " & IconSide(buffer(at + 6)) & _
            "x" & IconSide(buffer(at + 7))
    ElseIf size >= 6 And WordAt(at) = 0 And WordAt(at + 2) = 2 Then
        text = "cursor, " & WordAt(at + 4) & " image(s)"
    ElseIf size >= 10 And BytesText(at, 4) = "GIF8" Then
        text = "GIF image " & WordAt(at + 6) & "x" & WordAt(at + 8)
    ElseIf size >= 2 And buffer(at) = &HFF And buffer(at + 1) = &HD8 Then
        text = "JPEG image"
    ElseIf size >= 24 And buffer(at) = &H89 And BytesText(at + 1, 3) = "PNG" Then
        text = "PNG image " & BigEndianAt(at + 16) & "x" & BigEndianAt(at + 20)
    ElseIf size >= 4 And DWordAt(at) = &H9AC6CDD7 Then
        text = "metafile (placeable)"
    ElseIf size >= 44 And DWordAt(at) = 1 And _
           BytesText(at + 40, 4) = " EMF" Then
        text = "enhanced metafile"
    Else
        text = "image of unknown format"
    End If
    DescribeImage = text & ", " & size & " bytes"
End Function

Private Function IconSide(ByVal value As Long) As Long
    If value = 0 Then IconSide = 256 Else IconSide = value
End Function

Public Function DescribeList(ByVal at As Long, _
                             ByVal size As Long) As String
    Dim count As Long, i As Long, n As Long, p As Long, text As String
    If size < 2 Then
        DescribeList = size & " bytes"
        Exit Function
    End If
    count = WordAt(at)
    p = at + 2
    For i = 1 To count
        If p + 2 > at + size Then Exit For
        n = WordAt(p)
        If p + 2 + n > at + size Then Exit For
        If i <= 4 Then
            If Len(text) > 0 Then text = text & ", "
            text = text & Quoted(BytesText(p + 2, n), 20)
        End If
        p = p + 2 + n
    Next
    If i <= count Then
        DescribeList = count & " items (only " & i - 1 & " fit)"
    Else
        DescribeList = count & " items"
    End If
    If Len(text) > 0 Then DescribeList = DescribeList & ": " & text
    If count > 4 Then DescribeList = DescribeList & ", ..."
End Function

Public Function DescribeItemData(ByVal at As Long, _
                                 ByVal size As Long) As String
    Dim count As Long, i As Long, text As String
    If size < 2 Then
        DescribeItemData = size & " bytes"
        Exit Function
    End If
    count = WordAt(at)
    For i = 0 To count - 1
        If 2 + 4 * (i + 1) > size Then Exit For
        If i < 8 Then
            If Len(text) > 0 Then text = text & ", "
            text = text & DWordAt(at + 2 + 4 * i)
        End If
    Next
    DescribeItemData = count & " values"
    If Len(text) > 0 Then DescribeItemData = DescribeItemData & ": " & text
    If count > 8 Then DescribeItemData = DescribeItemData & ", ..."
End Function

' ---------------------------------------------------------------------------
' Resource files: .res

' Reads the resources of a .res file. Returns the number read; `problem`
' says where reading stopped, when it did.
Public Function ReadResources(ByVal size As Long, _
                              entries() As ResourceEntry, _
                              problem As String) As Long
    Dim at As Long, p As Long, dataSize As Long, headerSize As Long
    Dim count As Long, entry As ResourceEntry
    problem = ""
    ReDim entries(0 To 0)
    Do While at < size
        If at + 32 > size Then
            problem = "a header at " & HexOffset(at) & _
                " runs past the end of the file"
            Exit Do
        End If
        dataSize = DWordAt(at)
        headerSize = DWordAt(at + 4)
        If headerSize < 32 Or dataSize < 0 Or _
           at + headerSize + dataSize > size Then
            problem = "the resource at " & HexOffset(at) & _
                " runs past the end of the file"
            Exit Do
        End If
        p = at + 8
        entry.TypeId = 0
        entry.TypeName = ""
        entry.NameId = 0
        entry.NameText = ""
        p = ReadResourceId(p, at + headerSize, entry.TypeId, entry.TypeName)
        p = ReadResourceId(p, at + headerSize, entry.NameId, entry.NameText)
        If p < 0 Then
            problem = "the header at " & HexOffset(at) & " is damaged"
            Exit Do
        End If
        p = (p + 3) And Not 3
        ' DataVersion, MemoryFlags, LanguageId, Version, Characteristics
        entry.Flags = WordAt(p + 4)
        entry.Language = WordAt(p + 6)
        entry.DataOffset = at + headerSize
        entry.DataSize = dataSize
        ' The file starts with an empty resource that marks it as 32-bit.
        If Not (count = 0 And at = 0 And dataSize = 0 And _
                entry.TypeId = 0 And entry.NameId = 0 And _
                Len(entry.TypeName) = 0) Then
            ReDim Preserve entries(0 To count)
            entries(count) = entry
            count = count + 1
        End If
        at = (at + headerSize + dataSize + 3) And Not 3
    Loop
    ReadResources = count
End Function

' A type or name: FFFF and a number, or a zero-ended UTF-16 name. Returns
' the position after it, or -1 when it runs past `limit`.
Private Function ReadResourceId(ByVal p As Long, _
                                ByVal limit As Long, id As Long, _
                                text As String) As Long
    If p < 0 Or p + 2 > limit Then
        ReadResourceId = -1
        Exit Function
    End If
    If WordAt(p) = &HFFFF& Then
        If p + 4 > limit Then
            ReadResourceId = -1
            Exit Function
        End If
        id = WordAt(p + 2)
        ReadResourceId = p + 4
        Exit Function
    End If
    Do While p + 2 <= limit
        If WordAt(p) = 0 Then
            ReadResourceId = p + 2
            Exit Function
        End If
        text = text & ChrW$(WordAt(p))
        p = p + 2
    Loop
    ReadResourceId = -1
End Function

' The name of a numbered resource type (RT_BITMAP and the rest).
Public Function ResourceTypeName(ByVal id As Long) As String
    Select Case id
    Case 1: ResourceTypeName = "CURSOR"
    Case 2: ResourceTypeName = "BITMAP"
    Case 3: ResourceTypeName = "ICON"
    Case 4: ResourceTypeName = "MENU"
    Case 5: ResourceTypeName = "DIALOG"
    Case 6: ResourceTypeName = "STRING"
    Case 7: ResourceTypeName = "FONTDIR"
    Case 8: ResourceTypeName = "FONT"
    Case 9: ResourceTypeName = "ACCELERATOR"
    Case 10: ResourceTypeName = "RCDATA"
    Case 11: ResourceTypeName = "MESSAGETABLE"
    Case 12: ResourceTypeName = "GROUP_CURSOR"
    Case 14: ResourceTypeName = "GROUP_ICON"
    Case 16: ResourceTypeName = "VERSION"
    Case 17: ResourceTypeName = "DLGINCLUDE"
    Case 19: ResourceTypeName = "PLUGPLAY"
    Case 20: ResourceTypeName = "VXD"
    Case 21: ResourceTypeName = "ANICURSOR"
    Case 22: ResourceTypeName = "ANIICON"
    Case 23: ResourceTypeName = "HTML"
    Case 24: ResourceTypeName = "MANIFEST"
    Case Else: ResourceTypeName = CStr(id)
    End Select
End Function

' What one resource holds, from its type and bytes.
Public Function DescribeResource(entry As ResourceEntry) As String
    Dim at As Long, size As Long
    at = entry.DataOffset
    size = entry.DataSize
    Select Case entry.TypeId
    Case 2
        If size >= 16 Then
            DescribeResource = "bitmap " & DWordAt(at + 4) & "x" & _
                Abs(DWordAt(at + 8)) & ", " & WordAt(at + 14) & " bits"
        End If
    Case 3, 1
        If size >= 24 And buffer(at) = &H89 And BytesText(at + 1, 3) = "PNG" Then
            DescribeResource = "PNG image " & BigEndianAt(at + 16) & "x" & _
                BigEndianAt(at + 20)
        ElseIf size >= 12 And entry.TypeId = 3 Then
            DescribeResource = "image " & DWordAt(at + 4) & "x" & _
                DWordAt(at + 8) \ 2
        End If
    Case 12, 14
        If size >= 6 Then
            DescribeResource = WordAt(at + 4) & " image(s)"
        End If
    Case 6
        DescribeResource = StringTableCount(entry) & " string(s)"
    Case Else
        If size >= 12 And BytesText(at, 4) = "RIFF" Then
            DescribeResource = "RIFF " & BytesText(at + 8, 4)
        ElseIf size >= 4 And BytesText(at, 4) = "MThd" Then
            DescribeResource = "MIDI"
        ElseIf size >= 2 Then
            DescribeResource = DescribeImage(at, size)
            If InStr(DescribeResource, "unknown format") > 0 Then
                DescribeResource = ""
            Else
                DescribeResource = Left$(DescribeResource, _
                    InStrRev(DescribeResource, ",") - 1)
            End If
        End If
    End Select
End Function

' The non-empty strings of a STRING resource (block n holds the strings
' (n - 1) * 16 to (n - 1) * 16 + 15).
Public Function StringTableCount(entry As ResourceEntry) As Long
    Dim ids() As Long, texts() As String
    StringTableCount = ReadStringTable(entry, ids, texts)
End Function

Public Function ReadStringTable(entry As ResourceEntry, _
                                ids() As Long, texts() As String) As Long
    Dim p As Long, last As Long, i As Long, n As Long, k As Long
    Dim count As Long, text As String
    ReDim ids(0 To 15)
    ReDim texts(0 To 15)
    p = entry.DataOffset
    last = entry.DataOffset + entry.DataSize
    For i = 0 To 15
        If p + 2 > last Then Exit For
        n = WordAt(p)
        p = p + 2
        If n > 0 Then
            If p + 2 * n > last Then Exit For
            text = ""
            For k = 0 To n - 1
                text = text & ChrW$(WordAt(p + 2 * k))
            Next
            ids(count) = (entry.NameId - 1) * 16 + i
            texts(count) = text
            count = count + 1
            p = p + 2 * n
        End If
    Next
    ReadStringTable = count
End Function

' ---------------------------------------------------------------------------
' Whole files as strings (one character per byte), for editing

' Reads a file into `text`; False when it cannot be read.
Public Function ReadFileText(ByVal path As String, text As String) As Boolean
    Dim f As Integer
    On Error GoTo Failed
    If Not FileExists(path) Then GoTo Failed
    f = FreeFile
    Open path For Binary Access Read As #f
    text = Space$(LOF(f))
    If Len(text) > 0 Then Get #f, 1, text
    Close #f
    ReadFileText = True
    Exit Function
Failed:
    ReadFileText = False
End Function

' Writes `text` as the whole file: first to a file beside it, which then
' takes the old one's place. False when it cannot be written.
Public Function WriteFileText(ByVal path As String, _
                              ByVal text As String) As Boolean
    Dim f As Integer, temporary As String
    On Error GoTo Failed
    temporary = path & ".vb6proj-new"
    If FileExists(temporary) Then Kill temporary
    f = FreeFile
    Open temporary For Binary Access Write As #f
    If Len(text) > 0 Then Put #f, 1, text
    Close #f
    If FileExists(path) Then Kill path
    Name temporary As path
    WriteFileText = True
    Exit Function
Failed:
    WriteFileText = False
End Function

' A 16-bit or 32-bit number as the bytes a file holds (low byte first).
Public Function WordBytes(ByVal value As Long) As String
    WordBytes = Chr$(value And 255) & Chr$((value \ 256) And 255)
End Function

Public Function DWordBytes(ByVal value As Long) As String
    DWordBytes = WordBytes(value And &HFFFF&) & _
        WordBytes(((value And &HFFFF0000) \ &H10000) And &HFFFF&)
End Function

' ---------------------------------------------------------------------------
' Editing binary records

' The reference `target` names: "Picture1.Picture", "Option1(1).Picture"
' or "Form1.Icon". Returns its position in refs(), or -1.
Public Function FindReference(refs() As BinaryReference, _
                              ByVal refCount As Long, _
                              ByVal target As String) As Long
    Dim i As Long, name As String
    For i = 0 To refCount - 1
        name = refs(i).ObjectName
        If Len(refs(i).ObjectIndex) > 0 Then
            name = name & "(" & refs(i).ObjectIndex & ")"
        End If
        If LCase$(name & "." & refs(i).PropertyName) = LCase$(target) Then
            FindReference = i
            Exit Function
        End If
    Next
    FindReference = -1
End Function

' Finds the record `target` names in a form-like file and describes it.
' Returns "" or what went wrong. `companion` is the binary file's path.
Public Function LocateRecord(ByVal formPath As String, _
                             ByVal target As String, _
                             refs() As BinaryReference, refCount As Long, _
                             index As Long, companion As String, _
                             record As BinaryRecord) As String
    Dim objects() As FormObject, objectCount As Long
    Dim mine() As BinaryReference, count As Long, i As Long
    Dim records() As BinaryRecord, n As Long, size As Long
    If Not ReadFormFile(formPath, objects, objectCount, refs, refCount) Then
        LocateRecord = FileTitle(formPath) & " cannot be read"
        Exit Function
    End If
    index = FindReference(refs, refCount, target)
    If index < 0 Then
        LocateRecord = FileTitle(formPath) & " keeps no " & target & _
            " in a binary file"
        Exit Function
    End If
    companion = ResolvePath(FolderOf(formPath), refs(index).FileName)
    If ExtensionOf(companion) = "dsx" Then
        LocateRecord = "the layout of " & refs(index).FileName & _
            " is not known"
        Exit Function
    End If
    size = ReadFileBytes(companion)
    If size < 0 Then
        LocateRecord = refs(index).FileName & " is missing"
        Exit Function
    End If
    ReDim mine(0 To refCount - 1)
    For i = 0 To refCount - 1
        If LCase$(refs(i).FileName) = LCase$(refs(index).FileName) Then
            mine(count) = refs(i)
            count = count + 1
        End If
    Next
    n = ReadBinaryRecords(size, mine, count, True, records)
    For i = 0 To n - 1
        If records(i).Offset = refs(index).Offset Then record = records(i)
    Next
    If Len(record.Problem) > 0 Or record.Kind = "bad" Then
        LocateRecord = refs(index).FileName & ":" & _
            HexOffset(record.Offset) & ": " & record.Problem
    End If
End Function

' Writes what a record holds to a file: a picture's image, a text, a list's
' items or ItemData's values one per line, or another record's bytes.
' Returns "" or what went wrong; `what` says what was written.
Public Function ExtractRecord(ByVal formPath As String, _
                              ByVal target As String, _
                              ByVal outputPath As String, _
                              what As String) As String
    Dim refs() As BinaryReference, refCount As Long, index As Long
    Dim companion As String, record As BinaryRecord, problem As String
    Dim data As String, all As String, at As Long, n As Long
    problem = LocateRecord(formPath, target, refs, refCount, index, _
                           companion, record)
    If Len(problem) > 0 Then
        ExtractRecord = problem
        Exit Function
    End If
    If Not ReadFileText(companion, all) Then
        ExtractRecord = FileTitle(companion) & " cannot be read"
        Exit Function
    End If
    at = record.Offset
    n = record.Length - 4
    Select Case record.Kind
    Case "picture"
        data = Mid$(all, at + 13, DWordAt(at + 8))
        what = "image, " & Len(data) & " bytes"
    Case "list"
        data = ListText(at + 4, n)
        what = "list items"
    Case "itemdata"
        data = ItemDataText(at + 4, n)
        what = "ItemData values"
    Case "text"
        data = Mid$(all, at + 5, n)
        what = "text, " & Len(data) & " characters"
    Case Else
        data = Mid$(all, at + 5, n)
        what = Len(data) & " bytes"
    End Select
    If Not WriteFileText(outputPath, data) Then
        ExtractRecord = FileTitle(outputPath) & " cannot be written"
    End If
End Function

' A list record's items, each ended by CR LF.
Private Function ListText(ByVal at As Long, ByVal size As Long) As String
    Dim count As Long, i As Long, n As Long, p As Long, text As String
    If size < 2 Then Exit Function
    count = WordAt(at)
    p = at + 2
    For i = 1 To count
        If p + 2 > at + size Then Exit For
        n = WordAt(p)
        If p + 2 + n > at + size Then Exit For
        text = text & BytesText(p + 2, n) & vbCrLf
        p = p + 2 + n
    Next
    ListText = text
End Function

Private Function ItemDataText(ByVal at As Long, ByVal size As Long) As String
    Dim count As Long, i As Long, text As String
    If size < 2 Then Exit Function
    count = WordAt(at)
    For i = 0 To count - 1
        If 2 + 4 * (i + 1) > size Then Exit For
        text = text & DWordAt(at + 2 + 4 * i) & vbCrLf
    Next
    ItemDataText = text
End Function

' The lines of a text: CR LF, LF or CR end a line; a last empty line does
' not count.
Private Function TextLines(ByVal text As String, lines() As String) As Long
    Dim count As Long
    text = Replace(text, vbCrLf, vbLf)
    text = Replace(text, vbCr, vbLf)
    If Right$(text, 1) = vbLf Then text = Left$(text, Len(text) - 1)
    If Len(text) = 0 Then
        ReDim lines(0 To 0)
        TextLines = 0
        Exit Function
    End If
    lines = Split(text, vbLf)
    count = UBound(lines) + 1
    TextLines = count
End Function

' Replaces what a record holds with the contents of a file (the same kinds
' ExtractRecord writes), moves the records after it and rewrites their
' offsets in the form file. Returns "" or what went wrong; `what` says
' what changed.
Public Function ReplaceRecord(ByVal formPath As String, _
                              ByVal target As String, _
                              ByVal inputPath As String, _
                              what As String) As String
    Dim refs() As BinaryReference, refCount As Long, index As Long
    Dim companion As String, record As BinaryRecord, problem As String
    Dim data As String, all As String, body As String, newRecord As String
    Dim lines() As String, count As Long, i As Long, delta As Long
    Dim formText As String, moved As Long
    problem = LocateRecord(formPath, target, refs, refCount, index, _
                           companion, record)
    If Len(problem) > 0 Then
        ReplaceRecord = problem
        Exit Function
    End If
    If Not ReadFileText(inputPath, data) Then
        ReplaceRecord = FileTitle(inputPath) & " cannot be read"
        Exit Function
    End If
    Select Case record.Kind
    Case "picture"
        If Len(data) = 0 Then
            ReplaceRecord = FileTitle(inputPath) & " is empty"
            Exit Function
        End If
        body = "lt" & Chr$(0) & Chr$(0) & DWordBytes(Len(data)) & data
    Case "list"
        count = TextLines(data, lines)
        If count > 32767 Then
            ReplaceRecord = "a list holds at most 32767 items"
            Exit Function
        End If
        body = WordBytes(count)
        For i = 0 To count - 1
            body = body & WordBytes(Len(lines(i))) & lines(i)
        Next
    Case "itemdata"
        count = TextLines(data, lines)
        body = WordBytes(count)
        For i = 0 To count - 1
            If Not IsNumeric(Trim$(lines(i))) Then
                ReplaceRecord = "line " & i + 1 & " of " & _
                    FileTitle(inputPath) & " is not a number"
                Exit Function
            End If
            body = body & DWordBytes(CLng(Trim$(lines(i))))
        Next
    Case Else
        body = data
    End Select
    newRecord = DWordBytes(Len(body)) & body
    If Not ReadFileText(companion, all) Then
        ReplaceRecord = FileTitle(companion) & " cannot be read"
        Exit Function
    End If
    all = Left$(all, record.Offset) & newRecord & _
        Mid$(all, record.Offset + record.Length + 1)
    delta = Len(newRecord) - record.Length
    If Not WriteFileText(companion, all) Then
        ReplaceRecord = FileTitle(companion) & " cannot be written"
        Exit Function
    End If
    what = FileTitle(companion) & ": " & target & " (" & record.Kind & _
        ") " & record.Length & " -> " & Len(newRecord) & " bytes"
    If delta = 0 Then Exit Function
    ' The records after it move; so do their offsets in the form file.
    If Not ReadFileText(formPath, formText) Then
        ReplaceRecord = FileTitle(formPath) & " cannot be read"
        Exit Function
    End If
    lines = Split(formText, vbLf)
    For i = 0 To refCount - 1
        If LCase$(refs(i).FileName) = LCase$(refs(index).FileName) And _
           refs(i).Offset > record.Offset Then
            lines(refs(i).Line - 1) = MoveOffset(lines(refs(i).Line - 1), _
                refs(i).FileName, refs(i).Offset + delta)
            moved = moved + 1
        End If
    Next
    If moved = 0 Then Exit Function
    If Not WriteFileText(formPath, Join(lines, vbLf)) Then
        ReplaceRecord = FileTitle(formPath) & " cannot be written"
        Exit Function
    End If
    what = what & "; " & moved & " offset(s) moved in " & FileTitle(formPath)
End Function

' A form line with the offset after `"file":` set to `offset`.
Private Function MoveOffset(ByVal text As String, ByVal fileName As String, _
                            ByVal offset As Long) As String
    Dim at As Long, last As Long
    at = InStr(1, text, """" & fileName & """:", vbTextCompare)
    If at = 0 Then
        MoveOffset = text
        Exit Function
    End If
    at = at + Len(fileName) + 3
    last = at
    Do While last <= Len(text)
        If InStr("0123456789ABCDEFabcdef", Mid$(text, last, 1)) = 0 Then Exit Do
        last = last + 1
    Loop
    MoveOffset = Left$(text, at - 1) & HexOffset(offset) & Mid$(text, last)
End Function

' ---------------------------------------------------------------------------
' Editing projects

' The project key a member file goes under, from its extension.
Public Function MemberKey(ByVal path As String) As String
    Select Case ExtensionOf(path)
    Case "frm": MemberKey = "Form"
    Case "bas": MemberKey = "Module"
    Case "cls": MemberKey = "Class"
    Case "ctl": MemberKey = "UserControl"
    Case "pag": MemberKey = "PropertyPage"
    Case "dob": MemberKey = "UserDocument"
    Case "dsr": MemberKey = "Designer"
    Case "res": MemberKey = "ResFile32"
    End Select
End Function

' The VB_Name a module or class gives itself, or its file name.
Public Function ModuleName(ByVal path As String) As String
    Dim text As String, at As Long, closing As Long
    ModuleName = FileTitle(path)
    If InStrRev(ModuleName, ".") > 0 Then
        ModuleName = Left$(ModuleName, InStrRev(ModuleName, ".") - 1)
    End If
    If Not ReadFileText(path, text) Then Exit Function
    at = InStr(1, text, "Attribute VB_Name = """, vbTextCompare)
    If at = 0 Then Exit Function
    at = at + Len("Attribute VB_Name = """)
    closing = InStr(at, text, """")
    If closing > at Then ModuleName = Mid$(text, at, closing - at)
End Function

' The path a project writes for a member: relative to the project's folder
' when it is inside it, with backslashes.
Public Function ProjectRelative(ByVal projectPath As String, _
                                ByVal path As String) As String
    Dim folder As String
    folder = Replace(FolderOf(projectPath), "/", "\")
    path = Replace(path, "/", "\")
    If Len(folder) > 0 And LCase$(Left$(path, Len(folder))) = LCase$(folder) Then
        path = Mid$(path, Len(folder) + 1)
    End If
    ProjectRelative = path
End Function

' The key of a "Key=Value" line, in lower case, or "".
Private Function KeyOfLine(ByVal text As String) As String
    Dim equals As Long
    text = Trim$(Replace(text, vbCr, ""))
    equals = InStr(text, "=")
    If equals > 0 Then KeyOfLine = LCase$(Trim$(Left$(text, equals - 1)))
End Function

Private Function ValueOfLine(ByVal text As String) As String
    Dim equals As Long
    text = Trim$(Replace(text, vbCr, ""))
    equals = InStr(text, "=")
    If equals > 0 Then ValueOfLine = Trim$(Mid$(text, equals + 1))
End Function

Private Function IsMemberKey(ByVal key As String) As Boolean
    Select Case key
    Case "type", "reference", "object", "form", "module", "class", _
         "usercontrol", "propertypage", "userdocument", "designer", _
         "relateddoc", "resfile32"
        IsMemberKey = True
    End Select
End Function

' Adds a member to a project, after the members of its kind (a .res
' replaces the project's resource file). Returns "" or what went wrong;
' `what` says what changed.
Public Function AddMember(ByVal projectPath As String, _
                          ByVal memberPath As String, what As String) As String
    Dim text As String, lines() As String, key As String, entry As String
    Dim relative As String, i As Long, last As Long, lastMember As Long
    Dim ending As String, inSection As Boolean
    key = MemberKey(memberPath)
    If Len(key) = 0 Then
        AddMember = FileTitle(memberPath) & " is not a kind of file a " & _
            "project holds"
        Exit Function
    End If
    If Not ReadFileText(projectPath, text) Then
        AddMember = FileTitle(projectPath) & " cannot be read"
        Exit Function
    End If
    relative = ProjectRelative(projectPath, memberPath)
    If Not FileExists(ResolvePath(FolderOf(projectPath), relative)) Then
        AddMember = relative & " does not exist"
        Exit Function
    End If
    Select Case key
    Case "Module", "Class"
        entry = key & "=" & _
            ModuleName(ResolvePath(FolderOf(projectPath), relative)) & _
            "; " & relative
    Case "ResFile32"
        entry = key & "=""" & relative & """"
    Case Else
        entry = key & "=" & relative
    End Select
    If InStr(text, vbCrLf) > 0 Or Len(text) = 0 Then ending = vbCr
    lines = Split(text, vbLf)
    last = -1
    lastMember = -1
    For i = 0 To UBound(lines)
        If Left$(Trim$(lines(i)), 1) = "[" Then inSection = True
        If Not inSection Then
            If KeyOfLine(lines(i)) = LCase$(key) Then
                If key <> "ResFile32" And _
                   LCase$(MemberFile(Unquote(ValueOfLine(lines(i))))) = _
                   LCase$(relative) Then
                    AddMember = relative & " is in the project already"
                    Exit Function
                End If
                last = i
            End If
            If IsMemberKey(KeyOfLine(lines(i))) Then lastMember = i
        End If
    Next
    If key = "ResFile32" And last >= 0 Then
        what = "resource file " & Unquote(ValueOfLine(lines(last))) & _
            " -> " & relative
        lines(last) = entry & ending
    Else
        If last < 0 Then last = lastMember
        ReDim Preserve lines(0 To UBound(lines) + 1)
        For i = UBound(lines) To last + 2 Step -1
            lines(i) = lines(i - 1)
        Next
        lines(last + 1) = entry & ending
        what = "added " & entry
    End If
    If Not WriteFileText(projectPath, Join(lines, vbLf)) Then
        AddMember = FileTitle(projectPath) & " cannot be written"
    End If
End Function

' Removes a member from a project (its file is left alone). Returns "" or
' what went wrong; `what` says what changed.
Public Function RemoveMember(ByVal projectPath As String, _
                             ByVal memberPath As String, _
                             what As String) As String
    Dim text As String, lines() As String, kept() As String
    Dim relative As String, i As Long, count As Long, removed As Long
    Dim inSection As Boolean, key As String
    If Not ReadFileText(projectPath, text) Then
        RemoveMember = FileTitle(projectPath) & " cannot be read"
        Exit Function
    End If
    relative = ProjectRelative(projectPath, memberPath)
    lines = Split(text, vbLf)
    ReDim kept(0 To UBound(lines))
    For i = 0 To UBound(lines)
        If Left$(Trim$(lines(i)), 1) = "[" Then inSection = True
        key = KeyOfLine(lines(i))
        If Not inSection And IsMemberKey(key) And key <> "type" And _
           key <> "reference" And key <> "object" And _
           LCase$(Unquote(MemberFile(ValueOfLine(lines(i))))) = _
           LCase$(relative) Then
            removed = removed + 1
            what = "removed " & Replace(lines(i), vbCr, "")
        Else
            kept(count) = lines(i)
            count = count + 1
        End If
    Next
    If removed = 0 Then
        RemoveMember = relative & " is not in the project"
        Exit Function
    End If
    ReDim Preserve kept(0 To count - 1)
    If Not WriteFileText(projectPath, Join(kept, vbLf)) Then
        RemoveMember = FileTitle(projectPath) & " cannot be written"
    End If
End Function
