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

Private json As Boolean     ' --json: show, check and the edits answer in JSON

Sub Main()
    Dim args() As String, count As Long
    count = SplitArguments(Command$, args)
    count = TakeFlag(args, count, "--json", json)
    If count = 0 Then
        ShowUsage
        Exit Sub
    End If
    Select Case LCase$(args(0))
    Case "show"
        If count < 2 Then
            ShowUsage
        Else
            Show args(1)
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
            If json Then Print CheckJson(args(1)) Else CheckProject args(1)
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
        Show args(0)
    End Select
End Sub

' `show`, as text or JSON.
Private Sub Show(ByVal path As String)
    If json Then Print ShowJson(path) Else ShowFile path
End Sub

' Takes `flag` out of the arguments wherever it is; `found` says whether it
' was there. Returns the number of arguments left.
Private Function TakeFlag(args() As String, ByVal count As Long, _
                          ByVal flag As String, found As Boolean) As Long
    Dim i As Long, kept As Long
    For i = 0 To count - 1
        If LCase$(args(i)) = flag Then
            found = True
        Else
            args(kept) = args(i)
            kept = kept + 1
        End If
    Next
    TakeFlag = kept
End Function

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
    Print "  --json with any command answers in JSON"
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
        Answer FileTitle(path) & ": no form file", ""
        Exit Sub
    End If
    If verb = "extract" Then
        problem = ExtractRecord(formPath, target, file, what)
        what = target & " -> " & FileTitle(file) & " (" & what & ")"
    ElseIf verb = "clear" Then
        problem = ClearRecord(formPath, target, what)
    Else
        problem = ReplaceRecord(formPath, target, file, what)
    End If
    Answer problem, what
End Sub

' What an edit did, or what went wrong: as text or as JSON.
Private Sub Answer(ByVal problem As String, ByVal what As String)
    If json Then
        Print EditJson(problem, what)
    ElseIf Len(problem) > 0 Then
        Print "error: " & problem
    Else
        Print what
    End If
End Sub

Private Sub EditProject(ByVal verb As String, ByVal path As String, _
                        ByVal member As String)
    Dim problem As String, what As String
    If ExtensionOf(path) <> "vbp" Or Not FileExists(path) Then
        Answer FileTitle(path) & ": no project file", ""
        Exit Sub
    End If
    If IsReferenceFile(member) Or Left$(member, 1) = "{" Then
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
    Answer problem, FileTitle(path) & ": " & what
End Sub
