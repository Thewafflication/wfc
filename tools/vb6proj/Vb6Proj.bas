Attribute VB_Name = "Vb6Proj"
' vb6proj: looks inside the files of a Visual Basic 6 project and edits
' them.
'
'   vb6proj show <file>                   what a project file holds
'   vb6proj hex <file> [offset [length]]  the bytes, offset in hex
'   vb6proj check <project.vbp>           every member and binary record
'   vb6proj extract <form> <Object.Property> <file>
'   vb6proj replace <form> <Object.Property> <file>
'   vb6proj clear <form> <Object.Property>
'   vb6proj add <project.vbp> <file>
'   vb6proj remove <project.vbp> <file>
'
' Run it built (wfc build vb6proj.vbp -o vb6proj.exe) or through wfc
' (wfc vb6proj.vbp -- show C:\path\Form1.frm); wfc runs a project in the
' project's folder, so give it full paths.
Option Explicit

Private problems As Long

Sub Main()
    Dim args() As String, count As Long
    count = SplitArguments(Command$, args)
    If count = 0 Then
        ShowUsage
        Exit Sub
    End If
    Select Case LCase$(args(0))
    Case "show"
        If count < 2 Then
            ShowUsage
        Else
            ShowFile args(1)
        End If
    Case "hex"
        If count < 2 Then
            ShowUsage
        ElseIf count = 2 Then
            ShowHex args(1), 0, -1
        ElseIf count = 3 Then
            ShowHex args(1), CLng("&H" & args(2)), -1
        Else
            ShowHex args(1), CLng("&H" & args(2)), CLng("&H" & args(3))
        End If
    Case "check"
        If count < 2 Then
            ShowUsage
        Else
            CheckProject args(1)
        End If
    Case "extract", "replace"
        If count < 4 Then
            ShowUsage
        Else
            EditRecord LCase$(args(0)), args(1), args(2), args(3)
        End If
    Case "clear"
        If count < 3 Then
            ShowUsage
        Else
            EditRecord "clear", args(1), args(2), ""
        End If
    Case "add", "remove"
        If count < 3 Then
            ShowUsage
        Else
            EditProject LCase$(args(0)), args(1), args(2)
        End If
    Case "help", "-h", "--help", "/?"
        ShowUsage
    Case Else
        ' A file alone means "show".
        ShowFile args(0)
    End Select
End Sub

Private Sub ShowUsage()
    Print "vb6proj: looks inside the files of a Visual Basic 6 project"
    Print ""
    Print "  vb6proj show <file>                   what the file holds"
    Print "  vb6proj hex <file> [offset [length]]  its bytes (hex numbers)"
    Print "  vb6proj check <project.vbp>           check every member"
    Print "  vb6proj extract <form> <Object.Property> <file>"
    Print "                                        write what a binary"
    Print "                                        property holds to a file"
    Print "  vb6proj replace <form> <Object.Property> <file>"
    Print "                                        set it (or add it) from a file"
    Print "  vb6proj clear <form> <Object.Property>"
    Print "                                        take a binary property out"
    Print "  vb6proj add <project.vbp> <file>      add a member or a library"
    Print "  vb6proj remove <project.vbp> <file>   remove a member or a library"
    Print ""
    Print "files: .vbp .vbg .vbw, .frm .ctl .pag .dob .dsr with their"
    Print ".frx .ctx .pgx .dox .dsx, .res, type libraries (.tlb .olb .dll"
    Print ".ocx), and any file for hex"
End Sub

' Splits a command line into its words; "quoted words" may hold spaces.
Private Function SplitArguments(ByVal text As String, args() As String) As Long
    Dim i As Long, c As String, word As String, inQuotes As Boolean
    Dim count As Long, started As Boolean
    ReDim args(0 To 0)
    For i = 1 To Len(text) + 1
        If i <= Len(text) Then c = Mid$(text, i, 1) Else c = " "
        If c = """" Then
            inQuotes = Not inQuotes
            started = True
        ElseIf (c = " " Or c = vbTab) And Not inQuotes Then
            If started Then
                ReDim Preserve args(0 To count)
                args(count) = word
                count = count + 1
                word = ""
                started = False
            End If
        Else
            word = word & c
            started = True
        End If
    Next
    SplitArguments = count
End Function

Private Sub Report(ByVal text As String)
    problems = problems + 1
    Print "  problem: " & text
End Sub

' ---------------------------------------------------------------------------
' show

Private Sub ShowFile(ByVal path As String)
    Dim ext As String, owner As String
    If Not FileExists(path) Then
        Print FileTitle(path) & ": no such file"
        Exit Sub
    End If
    ext = ExtensionOf(path)
    Select Case ext
    Case "vbp"
        ShowProject path
    Case "vbg"
        ShowGroup path
    Case "vbw"
        ShowWorkspace path
    Case "frm", "ctl", "pag", "dob", "dsr"
        ShowForm path
    Case "frx", "ctx", "pgx", "dox", "dsx"
        owner = TextFileFor(path)
        If Len(owner) > 0 Then
            Print FileTitle(path) & ": the binary part of " & FileTitle(owner)
            ShowForm owner
        Else
            ShowUnknown path, "binary properties; their " & _
                "form file is not beside it, so the records are unknown"
        End If
    Case "res"
        ShowResources path
    Case "tlb", "olb", "dll", "ocx", "exe"
        ShowLibrary path
    Case "dca"
        ShowUnknown path, "designer cache of " & FileTitle(TextFileFor(path))
    Case Else
        ShowUnknown path, "not a file vb6proj knows"
    End Select
End Sub

' A type library: what a project's Reference= or Object= line for it says.
Private Sub ShowLibrary(ByVal path As String)
    Dim library As TypeLibrary, problem As String
    problem = ReadTypeLibrary(path, library)
    If Len(problem) > 0 Then
        ShowUnknown path, Mid$(problem, Len(FileTitle(path)) + 2)
        Exit Sub
    End If
    Print FileTitle(path) & ": type library " & library.Name
    Print "  description: " & library.Description
    Print "  guid:        " & library.Guid
    Print "  version:     " & LibraryVersion(library)
    Print "  locale:      " & library.Lcid
    If ExtensionOf(path) = "ocx" Then
        Print "  a project names its controls as"
    Else
        Print "  a project beside it refers to it as"
    End If
    Print "    " & LibraryEntry(path, path, library)
End Sub

Private Sub ShowUnknown(ByVal path As String, ByVal what As String)
    Dim size As Long
    size = ReadFileBytes(path)
    Print FileTitle(path) & ": " & what & ", " & size & " bytes"
    If size > 0 Then
        If size > 64 Then size = 64
        HexLines 0, size
    End If
End Sub

Private Sub ShowProject(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long, kind As String
    Dim name As String
    count = ReadKeyFile(path, entries)
    Print FileTitle(path) & ": Visual Basic project"
    For i = 0 To count - 1
        If entries(i).Key = "Name" And Len(entries(i).Section) = 0 Then
            Print "  name: " & Unquote(entries(i).Value)
        ElseIf entries(i).Key = "Type" And Len(entries(i).Section) = 0 Then
            Print "  type: " & entries(i).Value
        ElseIf entries(i).Key = "Startup" Then
            Print "  startup: " & Unquote(entries(i).Value)
        End If
    Next
    Print "members:"
    For i = 0 To count - 1
        kind = MemberKind(entries(i).Key)
        If Len(kind) > 0 And Len(entries(i).Section) = 0 Then
            name = MemberName(entries(i).Value)
            If Len(name) > 0 Then name = name & "  "
            Print "  " & Left$(kind & Space$(17), 17) & name & _
                Unquote(MemberFile(entries(i).Value))
        End If
    Next
    Print "references:"
    For i = 0 To count - 1
        If Len(entries(i).Section) = 0 Then
            Select Case LCase$(entries(i).Key)
            Case "reference"
                Print "  library  " & DescribeReference(entries(i).Value)
            Case "object"
                Print "  controls " & DescribeReference(entries(i).Value)
            End Select
        End If
    Next
    Print "settings:"
    For i = 0 To count - 1
        Select Case LCase$(entries(i).Key)
        Case "reference", "object", "name", "type", "startup"
            If Len(entries(i).Section) > 0 Then ShowSetting entries(i)
        Case Else
            If Len(MemberKind(entries(i).Key)) = 0 Then ShowSetting entries(i)
        End Select
    Next
End Sub

Private Sub ShowSetting(entry As KeyEntry)
    If Len(entry.Value) = 0 Then
        Print "  " & entry.Key
    ElseIf Len(entry.Section) > 0 Then
        Print "  [" & entry.Section & "] " & entry.Key & " = " & entry.Value
    Else
        Print "  " & entry.Key & " = " & entry.Value
    End If
End Sub

Private Sub ShowGroup(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long
    count = ReadKeyFile(path, entries)
    Print FileTitle(path) & ": Visual Basic project group"
    For i = 0 To count - 1
        Select Case LCase$(entries(i).Key)
        Case "startupproject"
            Print "  startup project  " & entries(i).Value
        Case "project"
            Print "  project          " & entries(i).Value
        Case Else
            ShowSetting entries(i)
        End Select
    Next
End Sub

Private Sub ShowWorkspace(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long, parts() As String
    count = ReadKeyFile(path, entries)
    Print FileTitle(path) & ": Visual Basic workspace (the IDE's windows)"
    For i = 0 To count - 1
        parts = Split(entries(i).Value, ",")
        If UBound(parts) >= 3 Then
            Print "  " & Left$(entries(i).Key & Space$(20), 20) & _
                "code window " & WindowText(parts, 0) & _
                DesignerText(parts)
        Else
            ShowSetting entries(i)
        End If
    Next
End Sub

' "left,top-right,bottom" of the window that starts at parts(first).
Private Function WindowText(parts() As String, ByVal first As Long) As String
    WindowText = Trim$(parts(first)) & "," & Trim$(parts(first + 1)) & "-" & _
        Trim$(parts(first + 2)) & "," & Trim$(parts(first + 3))
    If UBound(parts) >= first + 4 Then
        Select Case Trim$(parts(first + 4))
        Case "C": WindowText = WindowText & " (closed)"
        Case "Z": WindowText = WindowText & " (maximized)"
        Case "I": WindowText = WindowText & " (minimized)"
        End Select
    End If
End Function

Private Function DesignerText(parts() As String) As String
    If UBound(parts) >= 8 Then
        DesignerText = ", designer " & WindowText(parts, 5)
    End If
End Function

Private Sub ShowForm(ByVal path As String)
    Dim objects() As FormObject, objectCount As Long
    Dim refs() As BinaryReference, refCount As Long, i As Long
    If Not ReadFormFile(path, objects, objectCount, refs, refCount) Then
        Print FileTitle(path) & ": cannot be read"
        Exit Sub
    End If
    Print FileTitle(path) & ": " & FormKind(ExtensionOf(path))
    Print "objects:"
    For i = 0 To objectCount - 1
        If Len(objects(i).Index) > 0 Then
            Print "  " & Space$(2 * objects(i).Depth) & objects(i).Name & _
                "(" & objects(i).Index & ") (" & objects(i).ClassName & ")"
        Else
            Print "  " & Space$(2 * objects(i).Depth) & objects(i).Name & _
                " (" & objects(i).ClassName & ")"
        End If
    Next
    If refCount = 0 Then Exit Sub
    ShowRecords path, refs, refCount
End Sub

Private Function FormKind(ByVal ext As String) As String
    Select Case ext
    Case "frm": FormKind = "form"
    Case "ctl": FormKind = "user control"
    Case "pag": FormKind = "property page"
    Case "dob": FormKind = "user document"
    Case "dsr": FormKind = "designer"
    End Select
End Function

' The properties kept in binary companions, and those files' records.
Private Sub ShowRecords(ByVal path As String, refs() As BinaryReference, _
                        ByVal refCount As Long)
    Dim i As Long, files() As String, fileCount As Long, j As Long
    Dim known As Boolean
    Print "binary properties:"
    ReDim files(0 To refCount - 1)
    For i = 0 To refCount - 1
        If Len(refs(i).ObjectIndex) > 0 Then
            Print "  " & refs(i).ObjectName & "(" & refs(i).ObjectIndex & _
                ")." & refs(i).PropertyName & " -> " & refs(i).FileName & _
                ":" & HexOffset(refs(i).Offset)
        Else
            Print "  " & refs(i).ObjectName & "." & refs(i).PropertyName & _
                " -> " & refs(i).FileName & ":" & HexOffset(refs(i).Offset)
        End If
        known = False
        For j = 0 To fileCount - 1
            If LCase$(files(j)) = LCase$(refs(i).FileName) Then known = True
        Next
        If Not known Then
            files(fileCount) = refs(i).FileName
            fileCount = fileCount + 1
        End If
    Next
    For j = 0 To fileCount - 1
        CheckCompanion FolderOf(path), files(j), refs, refCount, True
    Next
End Sub

' Reads one binary companion and describes (or only checks) its records.
Private Sub CheckCompanion(ByVal folder As String, ByVal fileName As String, _
                           refs() As BinaryReference, ByVal refCount As Long, _
                           ByVal verbose As Boolean)
    Dim size As Long, mine() As BinaryReference
    Dim count As Long, i As Long, records() As BinaryRecord, n As Long
    Dim covered As Long, text As String, framed As Boolean
    size = ReadFileBytes(ResolvePath(folder, fileName))
    If size < 0 Then
        If verbose Then Print fileName & ":"
        Report fileName & " is missing"
        Exit Sub
    End If
    ReDim mine(0 To refCount - 1)
    For i = 0 To refCount - 1
        If LCase$(refs(i).FileName) = LCase$(fileName) Then
            mine(count) = refs(i)
            count = count + 1
        End If
    Next
    framed = ExtensionOf(fileName) <> "dsx"
    n = ReadBinaryRecords(size, mine, count, framed, records)
    If verbose Then Print fileName & ": " & size & " bytes, " & n & " records"
    For i = 0 To n - 1
        If verbose Then
            text = "  " & HexOffset(records(i).Offset) & "  " & _
                Left$(records(i).Kind & Space$(9), 9)
            If records(i).Length >= 0 Then
                text = text & Right$(Space$(7) & records(i).Length, 7) & "  "
            Else
                text = text & Space$(9)
            End If
            Print RTrim$(text & records(i).Detail)
        End If
        If Len(records(i).Problem) > 0 Then
            Report fileName & ":" & HexOffset(records(i).Offset) & ": " & _
                records(i).Problem
        End If
        If records(i).Length > 0 Then covered = covered + records(i).Length
    Next
    If n > 0 And framed Then
        If records(0).Offset > 0 Then
            Report fileName & ": the first " & records(0).Offset & _
                " bytes belong to no property"
        End If
    End If
    If covered < size And n > 0 And framed Then
        If verbose Then Print "  " & size - covered & _
            " bytes belong to no property"
    End If
End Sub

Private Sub ShowResources(ByVal path As String)
    Dim size As Long, entries() As ResourceEntry
    Dim count As Long, problem As String, i As Long, k As Long
    Dim ids() As Long, texts() As String, n As Long, kind As String
    Dim name As String
    size = ReadFileBytes(path)
    count = ReadResources(size, entries, problem)
    Print FileTitle(path) & ": Win32 resources, " & count & " resources"
    For i = 0 To count - 1
        If entries(i).TypeId > 0 Then
            kind = ResourceTypeName(entries(i).TypeId)
        Else
            kind = """" & entries(i).TypeName & """"
        End If
        If entries(i).NameId > 0 Or Len(entries(i).NameText) = 0 Then
            name = CStr(entries(i).NameId)
        Else
            name = """" & entries(i).NameText & """"
        End If
        Print RTrim$("  " & Left$(kind & Space$(13), 13) & _
            Left$(name & Space$(12), 12) & _
            " lang " & HexOffset(entries(i).Language) & _
            Right$(Space$(9) & entries(i).DataSize, 9) & " bytes  " & _
            DescribeResource(entries(i)))
        If entries(i).TypeId = 6 Then
            n = ReadStringTable(entries(i), ids, texts)
            For k = 0 To n - 1
                Print "      " & ids(k) & ": " & Quoted(texts(k), 60)
            Next
        End If
    Next
    If Len(problem) > 0 Then Report problem
End Sub

' ---------------------------------------------------------------------------
' hex

Private Sub ShowHex(ByVal path As String, ByVal offset As Long, _
                    ByVal length As Long)
    Dim size As Long
    size = ReadFileBytes(path)
    If size < 0 Then
        Print FileTitle(path) & ": no such file"
        Exit Sub
    End If
    If offset > size Then offset = size
    If length < 0 Or offset + length > size Then length = size - offset
    HexLines offset, length
End Sub

Private Sub HexLines(ByVal offset As Long, ByVal length As Long)
    Dim at As Long, i As Long, text As String, n As Long
    For at = offset To offset + length - 1 Step 16
        n = offset + length - at
        If n > 16 Then n = 16
        text = Right$("0000000" & Hex$(at), 8) & " "
        For i = 0 To 15
            If i < n Then
                text = text & " " & HexByte(ByteAt(at + i))
            Else
                text = text & "   "
            End If
        Next
        Print text & "  " & PrintableBytes(at, n)
    Next
End Sub

' ---------------------------------------------------------------------------
' check

Private Sub CheckProject(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long, folder As String
    Dim kind As String, member As String, file As String
    If ExtensionOf(path) <> "vbp" Then
        Print FileTitle(path) & ": check takes a .vbp"
        Exit Sub
    End If
    count = ReadKeyFile(path, entries)
    If count < 0 Then
        Print FileTitle(path) & ": no such file"
        Exit Sub
    End If
    folder = FolderOf(path)
    Print FileTitle(path) & ":"
    For i = 0 To count - 1
        kind = MemberKind(entries(i).Key)
        If Len(kind) > 0 And Len(entries(i).Section) = 0 Then
            member = Unquote(MemberFile(entries(i).Value))
            file = ResolvePath(folder, member)
            If Not FileExists(file) Then
                Report kind & " " & member & " is missing"
            Else
                Select Case ExtensionOf(member)
                Case "frm", "ctl", "pag", "dob", "dsr"
                    CheckForm file, member
                Case "res"
                    CheckResources file, member
                End Select
            End If
        End If
    Next
    If problems = 0 Then
        Print "  no problems"
    Else
        Print "  " & problems & " problem(s)"
    End If
End Sub

Private Sub CheckForm(ByVal file As String, ByVal member As String)
    Dim objects() As FormObject, objectCount As Long
    Dim refs() As BinaryReference, refCount As Long
    Dim files() As String, fileCount As Long, i As Long, j As Long
    Dim known As Boolean
    If Not ReadFormFile(file, objects, objectCount, refs, refCount) Then
        Report member & " cannot be read"
        Exit Sub
    End If
    If refCount = 0 Then Exit Sub
    ReDim files(0 To refCount - 1)
    For i = 0 To refCount - 1
        known = False
        For j = 0 To fileCount - 1
            If LCase$(files(j)) = LCase$(refs(i).FileName) Then known = True
        Next
        If Not known Then
            files(fileCount) = refs(i).FileName
            fileCount = fileCount + 1
        End If
    Next
    For j = 0 To fileCount - 1
        CheckCompanion FolderOf(file), files(j), refs, refCount, False
    Next
End Sub

Private Sub CheckResources(ByVal file As String, ByVal member As String)
    Dim size As Long, entries() As ResourceEntry
    Dim problem As String
    size = ReadFileBytes(file)
    Call ReadResources(size, entries, problem)
    If Len(problem) > 0 Then Report member & ": " & problem
End Sub

' ---------------------------------------------------------------------------
' extract, replace, add, remove

' The form-like file a path names: the form itself, or the one a binary
' companion belongs to.
Private Function FormFileFor(ByVal path As String) As String
    Select Case ExtensionOf(path)
    Case "frx", "ctx", "pgx", "dox", "dsx"
        FormFileFor = TextFileFor(path)
    Case Else
        FormFileFor = path
    End Select
End Function

Private Sub EditRecord(ByVal verb As String, ByVal path As String, _
                       ByVal target As String, ByVal file As String)
    Dim formPath As String, problem As String, what As String
    formPath = FormFileFor(path)
    If Len(formPath) = 0 Or Not FileExists(formPath) Then
        Print "error: " & FileTitle(path) & ": no form file"
        Exit Sub
    End If
    If verb = "extract" Then
        problem = ExtractRecord(formPath, target, file, what)
        If Len(problem) = 0 Then
            Print target & " -> " & FileTitle(file) & " (" & what & ")"
        End If
    ElseIf verb = "clear" Then
        problem = ClearRecord(formPath, target, what)
        If Len(problem) = 0 Then Print what
    Else
        problem = ReplaceRecord(formPath, target, file, what)
        If Len(problem) = 0 Then Print what
    End If
    If Len(problem) > 0 Then Print "error: " & problem
End Sub

Private Sub EditProject(ByVal verb As String, ByVal path As String, _
                        ByVal member As String)
    Dim problem As String, what As String
    If ExtensionOf(path) <> "vbp" Or Not FileExists(path) Then
        Print "error: " & FileTitle(path) & ": no project file"
        Exit Sub
    End If
    If IsLibraryFile(member) Or Left$(member, 1) = "{" Then
        ' A library: Reference= or Object=.
        If verb = "add" Then
            problem = AddLibrary(path, member, what)
        Else
            problem = RemoveLibrary(path, member, what)
        End If
    ElseIf verb = "add" Then
        problem = AddMember(path, member, what)
    Else
        problem = RemoveMember(path, member, what)
    End If
    If Len(problem) > 0 Then
        Print "error: " & problem
    Else
        Print FileTitle(path) & ": " & what
    End If
End Sub
