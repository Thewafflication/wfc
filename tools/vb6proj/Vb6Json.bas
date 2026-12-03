Attribute VB_Name = "Vb6Json"
' vb6proj's --json output: what show and check find, as JSON, built from
' the readers in Vb6Files.bas. Text is written as ASCII; other characters
' become \u escapes (the files' bytes are taken as Latin-1).
Option Explicit

' ---------------------------------------------------------------------------
' Building JSON

' A string as JSON.
Public Function JsonText(ByVal text As String) As String
    Dim i As Long, c As Long, out As String
    For i = 1 To Len(text)
        c = Asc(Mid$(text, i, 1)) And 255
        Select Case c
        Case 34: out = out & "\" & Chr$(34)
        Case 92: out = out & "\\"
        Case 10: out = out & "\n"
        Case 13: out = out & "\r"
        Case 9: out = out & "\t"
        Case 0 To 31, 127 To 255
            out = out & "\u" & Right$("000" & LCase$(Hex$(c)), 4)
        Case Else
            out = out & Chr$(c)
        End Select
    Next
    JsonText = Chr$(34) & out & Chr$(34)
End Function

Public Function JsonBool(ByVal value As Boolean) As String
    If value Then JsonBool = "true" Else JsonBool = "false"
End Function

' "name": value
Public Function Field(ByVal name As String, ByVal value As String) As String
    Field = JsonText(name) & ": " & value
End Function

' An object on one line from its fields.
Public Function JsonObject(fields() As String, ByVal count As Long) As String
    Dim i As Long, text As String
    For i = 0 To count - 1
        If i > 0 Then text = text & ", "
        text = text & fields(i)
    Next
    JsonObject = "{" & text & "}"
End Function

' A list, one item per line, indented under `indent`.
Public Function JsonList(items() As String, ByVal count As Long, _
                         ByVal indent As String) As String
    Dim i As Long, text As String
    If count = 0 Then
        JsonList = "[]"
        Exit Function
    End If
    For i = 0 To count - 1
        text = text & indent & "  " & items(i)
        If i < count - 1 Then text = text & ","
        text = text & vbCrLf
    Next
    JsonList = "[" & vbCrLf & text & indent & "]"
End Function

' The document: one field per line.
Public Function JsonDocument(fields() As String, ByVal count As Long) As String
    Dim i As Long, text As String
    For i = 0 To count - 1
        text = text & "  " & fields(i)
        If i < count - 1 Then text = text & ","
        text = text & vbCrLf
    Next
    JsonDocument = "{" & vbCrLf & text & "}"
End Function

' Appends to a growing list of strings.
Private Sub Push(items() As String, count As Long, ByVal item As String)
    If count = 0 Then
        ReDim items(0 To 7)
    ElseIf count > UBound(items) Then
        ReDim Preserve items(0 To 2 * count - 1)
    End If
    items(count) = item
    count = count + 1
End Sub

' ---------------------------------------------------------------------------
' show --json

' What `show` finds in a file, as a JSON document.
Public Function ShowJson(ByVal path As String) As String
    Dim doc() As String, n As Long, owner As String
    Push doc, n, Field("file", JsonText(FileTitle(path)))
    If Not FileExists(path) Then
        Push doc, n, Field("error", JsonText("no such file"))
        ShowJson = JsonDocument(doc, n)
        Exit Function
    End If
    Select Case ExtensionOf(path)
    Case "vbp"
        ProjectJson path, doc, n
    Case "vbg", "vbw"
        KeysJson path, doc, n
    Case "frm", "ctl", "pag", "dob", "dsr"
        FormJson path, doc, n
    Case "frx", "ctx", "pgx", "dox", "dsx"
        owner = TextFileFor(path)
        If Len(owner) > 0 Then
            Push doc, n, Field("formFile", JsonText(FileTitle(owner)))
            FormJson owner, doc, n
        Else
            Push doc, n, Field("kind", JsonText("binary"))
            Push doc, n, Field("size", CStr(ReadFileBytes(path)))
            Push doc, n, Field("error", JsonText("its form file is not " & _
                "beside it, so the records are unknown"))
        End If
    Case "res"
        ResourcesJson path, doc, n
    Case "tlb", "olb", "dll", "ocx", "exe"
        LibraryJson path, doc, n
    Case Else
        Push doc, n, Field("kind", JsonText("other"))
        Push doc, n, Field("size", CStr(ReadFileBytes(path)))
    End Select
    ShowJson = JsonDocument(doc, n)
End Function

' A .vbp: its members, references and other settings.
Private Sub ProjectJson(ByVal path As String, doc() As String, n As Long)
    Dim entries() As KeyEntry, count As Long, i As Long, kind As String
    Dim members() As String, m As Long, refs() As String, r As Long
    Dim settings() As String, s As Long, f() As String, k As Long
    count = ReadKeyFile(path, entries)
    Push doc, n, Field("kind", JsonText("project"))
    For i = 0 To count - 1
        kind = MemberKind(entries(i).Key)
        k = 0
        If Len(entries(i).Section) > 0 Then
            kind = ""
        End If
        If Len(kind) > 0 Then
            Push f, k, Field("kind", JsonText(kind))
            Push f, k, Field("name", JsonText(MemberName(entries(i).Value)))
            Push f, k, Field("file", _
                JsonText(Unquote(MemberFile(entries(i).Value))))
            Push members, m, JsonObject(f, k)
        ElseIf Len(entries(i).Section) = 0 And _
               (LCase$(entries(i).Key) = "reference" Or _
                LCase$(entries(i).Key) = "object") Then
            Push refs, r, ReferenceJson(entries(i).Key, entries(i).Value)
        Else
            Push f, k, Field("section", JsonText(entries(i).Section))
            Push f, k, Field("key", JsonText(entries(i).Key))
            Push f, k, Field("value", JsonText(Unquote(entries(i).Value)))
            Push settings, s, JsonObject(f, k)
        End If
    Next
    Push doc, n, Field("members", JsonList(members, m, "  "))
    Push doc, n, Field("references", JsonList(refs, r, "  "))
    Push doc, n, Field("settings", JsonList(settings, s, "  "))
End Sub

' A Reference= or Object= line as an object.
Private Function ReferenceJson(ByVal key As String, _
                               ByVal value As String) As String
    Dim f() As String, k As Long, parts() As String, head As String
    If Left$(value, 3) = "*\A" Then
        Push f, k, Field("kind", JsonText("project"))
        Push f, k, Field("path", JsonText(Mid$(value, 4)))
        ReferenceJson = JsonObject(f, k)
        Exit Function
    End If
    If LCase$(key) = "object" Then
        Push f, k, Field("kind", JsonText("controls"))
        head = value
        If InStr(head, ";") > 0 Then head = Left$(head, InStr(head, ";") - 1)
    Else
        Push f, k, Field("kind", JsonText("library"))
        head = value
        If Left$(head, 3) = "*\G" Then head = Mid$(head, 4)
    End If
    parts = Split(head, "#")
    If UBound(parts) >= 0 Then Push f, k, Field("guid", JsonText(parts(0)))
    If UBound(parts) >= 1 Then Push f, k, Field("version", JsonText(parts(1)))
    If UBound(parts) >= 2 Then
        Push f, k, Field("locale", JsonText(Trim$(parts(2))))
    End If
    If LCase$(key) = "object" Then
        If InStr(value, ";") > 0 Then
            Push f, k, Field("file", _
                JsonText(Trim$(Mid$(value, InStr(value, ";") + 1))))
        End If
    Else
        If UBound(parts) >= 3 Then Push f, k, Field("path", JsonText(parts(3)))
        If UBound(parts) >= 4 Then
            Push f, k, Field("description", JsonText(parts(4)))
        End If
    End If
    ReferenceJson = JsonObject(f, k)
End Function

' A .vbg or .vbw: its lines as section, key and value.
Private Sub KeysJson(ByVal path As String, doc() As String, n As Long)
    Dim entries() As KeyEntry, count As Long, i As Long
    Dim items() As String, m As Long, f() As String, k As Long
    count = ReadKeyFile(path, entries)
    If ExtensionOf(path) = "vbg" Then
        Push doc, n, Field("kind", JsonText("group"))
    Else
        Push doc, n, Field("kind", JsonText("workspace"))
    End If
    For i = 0 To count - 1
        k = 0
        Push f, k, Field("section", JsonText(entries(i).Section))
        Push f, k, Field("key", JsonText(entries(i).Key))
        Push f, k, Field("value", JsonText(entries(i).Value))
        Push items, m, JsonObject(f, k)
    Next
    Push doc, n, Field("entries", JsonList(items, m, "  "))
End Sub

' A form-like file: its objects, its binary properties and the records of
' each binary companion.
Private Sub FormJson(ByVal path As String, doc() As String, n As Long)
    Dim objects() As FormObject, objectCount As Long
    Dim refs() As BinaryReference, refCount As Long, i As Long, j As Long
    Dim items() As String, m As Long, f() As String, k As Long
    Dim files() As String, fileCount As Long, known As Boolean
    Dim companions() As String, c As Long
    Select Case ExtensionOf(path)
    Case "frm": Push doc, n, Field("kind", JsonText("form"))
    Case "ctl": Push doc, n, Field("kind", JsonText("user control"))
    Case "pag": Push doc, n, Field("kind", JsonText("property page"))
    Case "dob": Push doc, n, Field("kind", JsonText("user document"))
    Case Else: Push doc, n, Field("kind", JsonText("designer"))
    End Select
    If Not ReadFormFile(path, objects, objectCount, refs, refCount) Then
        Push doc, n, Field("error", JsonText("cannot be read"))
        Exit Sub
    End If
    For i = 0 To objectCount - 1
        k = 0
        Push f, k, Field("name", JsonText(objects(i).Name))
        Push f, k, Field("index", JsonText(objects(i).Index))
        Push f, k, Field("class", JsonText(objects(i).ClassName))
        Push f, k, Field("depth", CStr(objects(i).Depth))
        Push f, k, Field("line", CStr(objects(i).Line))
        Push items, m, JsonObject(f, k)
    Next
    Push doc, n, Field("objects", JsonList(items, m, "  "))
    m = 0
    If refCount > 0 Then ReDim files(0 To refCount - 1)
    For i = 0 To refCount - 1
        k = 0
        Push f, k, Field("object", JsonText(refs(i).ObjectName))
        Push f, k, Field("index", JsonText(refs(i).ObjectIndex))
        Push f, k, Field("property", JsonText(refs(i).PropertyName))
        Push f, k, Field("file", JsonText(refs(i).FileName))
        Push f, k, Field("offset", CStr(refs(i).Offset))
        Push f, k, Field("string", JsonBool(refs(i).IsString))
        Push f, k, Field("line", CStr(refs(i).Line))
        Push items, m, JsonObject(f, k)
        known = False
        For j = 0 To fileCount - 1
            If LCase$(files(j)) = LCase$(refs(i).FileName) Then known = True
        Next
        If Not known Then
            files(fileCount) = refs(i).FileName
            fileCount = fileCount + 1
        End If
    Next
    Push doc, n, Field("binaryProperties", JsonList(items, m, "  "))
    For j = 0 To fileCount - 1
        Push companions, c, CompanionJson(FolderOf(path), files(j), refs, _
            refCount)
    Next
    Push doc, n, Field("companions", JsonList(companions, c, "  "))
End Sub

' One binary companion: its size and records.
Private Function CompanionJson(ByVal folder As String, _
                               ByVal fileName As String, _
                               refs() As BinaryReference, _
                               ByVal refCount As Long) As String
    Dim size As Long, mine() As BinaryReference, count As Long, i As Long
    Dim records() As BinaryRecord, r As Long, f() As String, k As Long
    Dim items() As String, m As Long, g() As String, h As Long
    Push f, k, Field("file", JsonText(fileName))
    size = ReadFileBytes(ResolvePath(folder, fileName))
    If size < 0 Then
        Push f, k, Field("error", JsonText("missing"))
        CompanionJson = JsonObject(f, k)
        Exit Function
    End If
    ReDim mine(0 To refCount - 1)
    For i = 0 To refCount - 1
        If LCase$(refs(i).FileName) = LCase$(fileName) Then
            mine(count) = refs(i)
            count = count + 1
        End If
    Next
    r = ReadBinaryRecords(size, mine, count, ExtensionOf(fileName) <> "dsx", _
                          records)
    Push f, k, Field("size", CStr(size))
    For i = 0 To r - 1
        h = 0
        Push g, h, Field("offset", CStr(records(i).Offset))
        Push g, h, Field("length", CStr(records(i).Length))
        Push g, h, Field("extent", CStr(records(i).Extent))
        Push g, h, Field("kind", JsonText(records(i).Kind))
        Push g, h, Field("detail", JsonText(records(i).Detail))
        If Len(records(i).Problem) > 0 Then
            Push g, h, Field("problem", JsonText(records(i).Problem))
        End If
        Push items, m, JsonObject(g, h)
    Next
    Push f, k, Field("records", JsonList(items, m, "      "))
    CompanionJson = "{" & vbCrLf
    For i = 0 To k - 1
        CompanionJson = CompanionJson & "      " & f(i)
        If i < k - 1 Then CompanionJson = CompanionJson & ","
        CompanionJson = CompanionJson & vbCrLf
    Next
    CompanionJson = CompanionJson & "    }"
End Function

' A .res: every resource, with the strings of string tables.
Private Sub ResourcesJson(ByVal path As String, doc() As String, n As Long)
    Dim size As Long, entries() As ResourceEntry, count As Long, i As Long
    Dim problem As String, items() As String, m As Long, f() As String
    Dim k As Long, ids() As Long, texts() As String, s As Long, j As Long
    Dim strings() As String, t As Long, g() As String, h As Long
    size = ReadFileBytes(path)
    count = ReadResources(size, entries, problem)
    Push doc, n, Field("kind", JsonText("resources"))
    For i = 0 To count - 1
        k = 0
        If entries(i).TypeId > 0 Then
            Push f, k, Field("type", CStr(entries(i).TypeId))
            Push f, k, Field("typeName", _
                JsonText(ResourceTypeName(entries(i).TypeId)))
        Else
            Push f, k, Field("type", JsonText(entries(i).TypeName))
        End If
        If entries(i).NameId > 0 Or Len(entries(i).NameText) = 0 Then
            Push f, k, Field("name", CStr(entries(i).NameId))
        Else
            Push f, k, Field("name", JsonText(entries(i).NameText))
        End If
        Push f, k, Field("language", CStr(entries(i).Language))
        Push f, k, Field("offset", CStr(entries(i).DataOffset))
        Push f, k, Field("size", CStr(entries(i).DataSize))
        Push f, k, Field("detail", JsonText(DescribeResource(entries(i))))
        If entries(i).TypeId = 6 Then
            s = ReadStringTable(entries(i), ids, texts)
            t = 0
            For j = 0 To s - 1
                h = 0
                Push g, h, Field("id", CStr(ids(j)))
                Push g, h, Field("text", JsonText(texts(j)))
                Push strings, t, JsonObject(g, h)
            Next
            Push f, k, Field("strings", JsonList(strings, t, "    "))
        End If
        Push items, m, JsonObject(f, k)
    Next
    Push doc, n, Field("resources", JsonList(items, m, "  "))
    If Len(problem) > 0 Then Push doc, n, Field("problem", JsonText(problem))
End Sub

' A type library: who it is, and the line a project gives it.
Private Sub LibraryJson(ByVal path As String, doc() As String, n As Long)
    Dim library As TypeLibrary, problem As String
    Push doc, n, Field("kind", JsonText("type library"))
    problem = ReadTypeLibrary(path, library)
    If Len(problem) > 0 Then
        Push doc, n, Field("error", JsonText(problem))
        Exit Sub
    End If
    Push doc, n, Field("format", JsonText(library.Format))
    Push doc, n, Field("name", JsonText(library.Name))
    Push doc, n, Field("description", JsonText(library.Description))
    Push doc, n, Field("guid", JsonText(library.Guid))
    Push doc, n, Field("version", JsonText(LibraryVersion(library)))
    Push doc, n, Field("locale", CStr(library.Lcid))
    Push doc, n, Field("projectLine", _
        JsonText(LibraryEntry(path, path, library)))
End Sub

' ---------------------------------------------------------------------------
' check --json and the edits

' What `check` finds in a project, as a JSON document.
Public Function CheckJson(ByVal path As String) As String
    Dim doc() As String, n As Long, items() As String, m As Long, i As Long
    Call ReportCheck(path)
    For i = 0 To ProblemCount() - 1
        Push items, m, JsonText(ProblemText(i))
    Next
    Push doc, n, Field("file", JsonText(FileTitle(path)))
    If Not FileExists(path) Then
        Push doc, n, Field("error", JsonText("no such file"))
    ElseIf ExtensionOf(path) <> "vbp" Then
        Push doc, n, Field("error", JsonText("check takes a .vbp"))
    End If
    Push doc, n, Field("problems", JsonList(items, m, "  "))
    CheckJson = JsonDocument(doc, n)
End Function

' What an edit did: {"changed": "..."} or {"error": "..."}.
Public Function EditJson(ByVal problem As String, ByVal what As String) As String
    If Len(problem) > 0 Then
        EditJson = "{" & Field("error", JsonText(problem)) & "}"
    Else
        EditJson = "{" & Field("changed", JsonText(what)) & "}"
    End If
End Function
