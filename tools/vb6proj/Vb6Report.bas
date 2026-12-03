Attribute VB_Name = "Vb6Report"
' What vb6proj shows and checks, as lines of text: printed by the console
' program (Vb6Proj.bas), collected for the forms program (Vb6ProjForm.frm).
Option Explicit

Private problems As Long
Private problemList() As String
Private collecting As Boolean
Private collected As String

' One line of the report.
Public Sub Emit(ByVal text As String)
    If collecting Then
        collected = collected & text & vbCrLf
    Else
        Print text
    End If
End Sub

' What `show` prints for a file, as text.
Public Function ReportShow(ByVal path As String) As String
    collecting = True
    collected = ""
    ShowFile path
    collecting = False
    ReportShow = collected
End Function

' What `check` prints for a project, as text.
Public Function ReportCheck(ByVal path As String) As String
    collecting = True
    collected = ""
    CheckProject path
    collecting = False
    ReportCheck = collected
End Function

Private Sub Report(ByVal text As String)
    If problems = 0 Then
        ReDim problemList(0 To 7)
    ElseIf problems > UBound(problemList) Then
        ReDim Preserve problemList(0 To 2 * problems - 1)
    End If
    problemList(problems) = text
    problems = problems + 1
    Emit "  problem: " & text
End Sub

' The problems the last check found.
Public Function ProblemCount() As Long
    ProblemCount = problems
End Function

Public Function ProblemText(ByVal index As Long) As String
    ProblemText = problemList(index)
End Function

' ---------------------------------------------------------------------------
' show

Public Sub ShowFile(ByVal path As String)
    Dim ext As String, owner As String
    If Not FileExists(path) Then
        Emit FileTitle(path) & ": no such file"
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
            Emit FileTitle(path) & ": the binary part of " & FileTitle(owner)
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
    Emit RTrim$(FileTitle(path) & ": type library " & library.Name) & _
        " (" & library.Format & ")"
    Emit "  description: " & library.Description
    Emit "  guid:        " & library.Guid
    Emit "  version:     " & LibraryVersion(library)
    Emit "  locale:      " & library.Lcid
    If ExtensionOf(path) = "ocx" Then
        Emit "  a project names its controls as"
    Else
        Emit "  a project beside it refers to it as"
    End If
    Emit "    " & LibraryEntry(path, path, library)
End Sub

Private Sub ShowUnknown(ByVal path As String, ByVal what As String)
    Dim size As Long
    size = ReadFileBytes(path)
    Emit FileTitle(path) & ": " & what & ", " & size & " bytes"
    If size > 0 Then
        If size > 64 Then size = 64
        HexLines 0, size
    End If
End Sub

Private Sub ShowProject(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long, kind As String
    Dim name As String
    count = ReadKeyFile(path, entries)
    Emit FileTitle(path) & ": Visual Basic project"
    For i = 0 To count - 1
        If entries(i).Key = "Name" And Len(entries(i).Section) = 0 Then
            Emit "  name: " & Unquote(entries(i).Value)
        ElseIf entries(i).Key = "Type" And Len(entries(i).Section) = 0 Then
            Emit "  type: " & entries(i).Value
        ElseIf entries(i).Key = "Startup" Then
            Emit "  startup: " & Unquote(entries(i).Value)
        End If
    Next
    Emit "members:"
    For i = 0 To count - 1
        kind = MemberKind(entries(i).Key)
        If Len(kind) > 0 And Len(entries(i).Section) = 0 Then
            name = MemberName(entries(i).Value)
            If Len(name) > 0 Then name = name & "  "
            Emit "  " & Left$(kind & Space$(17), 17) & name & _
                Unquote(MemberFile(entries(i).Value))
        End If
    Next
    Emit "references:"
    For i = 0 To count - 1
        If Len(entries(i).Section) = 0 Then
            Select Case LCase$(entries(i).Key)
            Case "reference"
                If Left$(entries(i).Value, 3) = "*\A" Then
                    Emit "  project  " & Mid$(entries(i).Value, 4)
                Else
                    Emit "  library  " & DescribeReference(entries(i).Value)
                End If
            Case "object"
                Emit "  controls " & DescribeReference(entries(i).Value)
            End Select
        End If
    Next
    Emit "settings:"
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
        Emit "  " & entry.Key
    ElseIf Len(entry.Section) > 0 Then
        Emit "  [" & entry.Section & "] " & entry.Key & " = " & entry.Value
    Else
        Emit "  " & entry.Key & " = " & entry.Value
    End If
End Sub

Private Sub ShowGroup(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long
    count = ReadKeyFile(path, entries)
    Emit FileTitle(path) & ": Visual Basic project group"
    For i = 0 To count - 1
        Select Case LCase$(entries(i).Key)
        Case "startupproject"
            Emit "  startup project  " & entries(i).Value
        Case "project"
            Emit "  project          " & entries(i).Value
        Case Else
            ShowSetting entries(i)
        End Select
    Next
End Sub

Private Sub ShowWorkspace(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long, parts() As String
    count = ReadKeyFile(path, entries)
    Emit FileTitle(path) & ": Visual Basic workspace (the IDE's windows)"
    For i = 0 To count - 1
        parts = Split(entries(i).Value, ",")
        If UBound(parts) >= 3 Then
            Emit "  " & Left$(entries(i).Key & Space$(20), 20) & _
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
        Emit FileTitle(path) & ": cannot be read"
        Exit Sub
    End If
    Emit FileTitle(path) & ": " & FormKind(ExtensionOf(path))
    Emit "objects:"
    For i = 0 To objectCount - 1
        If Len(objects(i).Index) > 0 Then
            Emit "  " & Space$(2 * objects(i).Depth) & objects(i).Name & _
                "(" & objects(i).Index & ") (" & objects(i).ClassName & ")"
        Else
            Emit "  " & Space$(2 * objects(i).Depth) & objects(i).Name & _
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
    Emit "binary properties:"
    ReDim files(0 To refCount - 1)
    For i = 0 To refCount - 1
        If Len(refs(i).ObjectIndex) > 0 Then
            Emit "  " & refs(i).ObjectName & "(" & refs(i).ObjectIndex & _
                ")." & refs(i).PropertyName & " -> " & refs(i).FileName & _
                ":" & HexOffset(refs(i).Offset)
        Else
            Emit "  " & refs(i).ObjectName & "." & refs(i).PropertyName & _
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
        If verbose Then Emit fileName & ":"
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
    If verbose Then Emit fileName & ": " & size & " bytes, " & n & " records"
    For i = 0 To n - 1
        If verbose Then
            text = "  " & HexOffset(records(i).Offset) & "  " & _
                Left$(records(i).Kind & Space$(9), 9)
            If records(i).Length >= 0 Then
                text = text & Right$(Space$(7) & records(i).Length, 7) & "  "
            Else
                text = text & Space$(9)
            End If
            Emit RTrim$(text & records(i).Detail)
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
        If verbose Then Emit "  " & size - covered & _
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
    Emit FileTitle(path) & ": Win32 resources, " & count & " resources"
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
        Emit RTrim$("  " & Left$(kind & Space$(13), 13) & _
            Left$(name & Space$(12), 12) & _
            " lang " & HexOffset(entries(i).Language) & _
            Right$(Space$(9) & entries(i).DataSize, 9) & " bytes  " & _
            DescribeResource(entries(i)))
        If entries(i).TypeId = 6 Then
            n = ReadStringTable(entries(i), ids, texts)
            For k = 0 To n - 1
                Emit "      " & ids(k) & ": " & Quoted(texts(k), 60)
            Next
        End If
    Next
    If Len(problem) > 0 Then Report problem
End Sub

' ---------------------------------------------------------------------------
' hex

Public Sub ShowHex(ByVal path As String, ByVal offset As Long, _
                    ByVal length As Long)
    Dim size As Long
    size = ReadFileBytes(path)
    If size < 0 Then
        Emit FileTitle(path) & ": no such file"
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
        Emit text & "  " & PrintableBytes(at, n)
    Next
End Sub

' ---------------------------------------------------------------------------
' check

Public Sub CheckProject(ByVal path As String)
    Dim entries() As KeyEntry, count As Long, i As Long, folder As String
    Dim kind As String, member As String, file As String
    Dim startup As String, formNames As String, formMissing As Boolean
    problems = 0
    If ExtensionOf(path) <> "vbp" Then
        Emit FileTitle(path) & ": check takes a .vbp"
        Exit Sub
    End If
    count = ReadKeyFile(path, entries)
    If count < 0 Then
        Emit FileTitle(path) & ": no such file"
        Exit Sub
    End If
    folder = FolderOf(path)
    Emit FileTitle(path) & ":"
    For i = 0 To count - 1
        kind = MemberKind(entries(i).Key)
        If Len(kind) > 0 And Len(entries(i).Section) = 0 Then
            member = Unquote(MemberFile(entries(i).Value))
            file = ResolvePath(folder, member)
            If Not FileExists(file) Then
                Report kind & " " & member & " is missing"
                If kind = "form" Then formMissing = True
            Else
                If kind = "form" Then
                    formNames = formNames & "|" & LCase$(ModuleName(file)) & "|"
                End If
                Select Case ExtensionOf(member)
                Case "frm", "ctl", "pag", "dob", "dsr"
                    CheckForm file, member
                Case "res"
                    CheckResources file, member
                End Select
            End If
        End If
        ' A reference to another project names its .vbp.
        If LCase$(entries(i).Key) = "reference" And _
           Len(entries(i).Section) = 0 And _
           Left$(entries(i).Value, 3) = "*\A" Then
            member = Trim$(Mid$(entries(i).Value, 4))
            If Not FileExists(ResolvePath(folder, member)) Then
                Report "project " & member & " is missing"
            End If
        End If
        If LCase$(entries(i).Key) = "startup" And _
           Len(entries(i).Section) = 0 Then
            startup = Unquote(entries(i).Value)
        End If
    Next
    ' The startup object is Sub Main, none, or one of the project's forms.
    Select Case LCase$(startup)
    Case "", "sub main", "(none)"
    Case Else
        If Not formMissing And _
           InStr(formNames, "|" & LCase$(startup) & "|") = 0 Then
            Report "Startup names " & startup & _
                ", which is not a form of the project"
        End If
    End Select
    If problems = 0 Then
        Emit "  no problems"
    Else
        Emit "  " & problems & " problem(s)"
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
