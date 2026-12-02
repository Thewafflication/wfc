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
    Dim reference As BinaryReference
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
