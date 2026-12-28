Attribute VB_Name = "EditorWindows"
Option Explicit

Private Type WinRect
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Type WinPoint
    X As Long
    Y As Long
End Type

Private Declare Function CreateFontIndirect Lib "gdi32" Alias "CreateFontIndirectA" ( _
    request As Byte) As Long
Private Declare Function GetClientRect Lib "user32" ( _
    ByVal window As Long, area As WinRect) As Long
Private Declare Function GetCursorPos Lib "user32" (at As WinPoint) As Long
Private Declare Function CreatePopupMenu Lib "user32" () As Long
Private Declare Function DestroyMenu Lib "user32" (ByVal menu As Long) As Long
Private Declare Function AppendMenu Lib "user32" Alias "AppendMenuA" ( _
    ByVal menu As Long, ByVal flags As Long, ByVal command As Long, _
    ByVal title As String) As Long
Private Declare Function TrackPopupMenu Lib "user32" ( _
    ByVal menu As Long, ByVal flags As Long, ByVal x As Long, ByVal y As Long, _
    ByVal reserved As Long, ByVal window As Long, ByVal area As Long) As Long
Private Declare Function SetForegroundWindow Lib "user32" (ByVal window As Long) As Long
Private Declare Function ExtractIcon Lib "shell32" Alias "ExtractIconA" ( _
    ByVal app As Long, ByVal path As String, ByVal index As Long) As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" ( _
    ByVal window As Long, ByVal message As Long, _
    ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetModuleFileName Lib "kernel32" Alias "GetModuleFileNameA" ( _
    ByVal module As Long, ByVal text As String, ByVal length As Long) As Long
Private Declare Function GetFullPathName Lib "kernel32" Alias "GetFullPathNameA" ( _
    ByVal path As String, ByVal length As Long, ByVal text As String, _
    ByVal filePart As Long) As Long
Private Declare Function SearchPath Lib "kernel32" Alias "SearchPathA" ( _
    ByVal paths As Long, ByVal file As String, ByVal extension As Long, _
    ByVal length As Long, ByVal result As String, ByVal filePart As Long) As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long
Private Declare Function OpenProcess Lib "kernel32" ( _
    ByVal access As Long, ByVal inherit As Long, ByVal processId As Long) As Long
Private Declare Function GetExitCodeProcess Lib "kernel32" ( _
    ByVal process As Long, state As Long) As Long
Private Declare Function CloseHandle Lib "kernel32" (ByVal handle As Long) As Long
Private Declare Function CreateNamedPipe Lib "kernel32" Alias "CreateNamedPipeA" ( _
    ByVal name As String, ByVal openMode As Long, ByVal pipeMode As Long, _
    ByVal instances As Long, ByVal outSize As Long, ByVal inSize As Long, _
    ByVal timeout As Long, ByVal security As Long) As Long
Private Declare Function ConnectNamedPipe Lib "kernel32" ( _
    ByVal pipe As Long, ByVal overlapped As Long) As Long
Private Declare Function WriteFile Lib "kernel32" ( _
    ByVal file As Long, ByVal buffer As String, ByVal length As Long, _
    written As Long, ByVal overlapped As Long) As Long
Private Declare Function ShellExecute Lib "shell32" Alias "ShellExecuteA" ( _
    ByVal owner As Long, ByVal operation As String, ByVal file As String, _
    ByVal arguments As String, ByVal folder As String, ByVal show As Long) As Long

Private Declare Function ClientToScreen Lib "user32" ( _
    ByVal window As Long, at As WinPoint) As Long

Public Sub EditorClient(ByVal window As Long, width As Long, height As Long)
    Dim area As WinRect
    If window = 0 Then Exit Sub
    If GetClientRect(window, area) = 0 Then Exit Sub
    width = area.Right * Screen.TwipsPerPixelX
    height = area.Bottom * Screen.TwipsPerPixelY
End Sub

Public Function EditorExecutable() As String
    Dim text As String, n As Long
    text = Space$(32767)
    n = GetModuleFileName(0, text, Len(text))
    If n > 0 And n < Len(text) Then EditorExecutable = Left$(text, n)
End Function

Public Sub SetEditorIcon(ByVal window As Long)
    Dim icon As Long, executable As String
    executable = EditorExecutable()
    If LCase$(FileTitle(executable)) = "wfc.exe" Then Exit Sub
    If window = 0 Or Len(executable) = 0 Then Exit Sub
    icon = ExtractIcon(0, executable, 0)
    If icon > 1 Then
        Call SendMessage(window, &H80, 0, icon)
        Call SendMessage(window, &H80, 1, icon)
    End If
End Sub

Public Function FullEditorPath(ByVal path As String) As String
    Dim text As String, n As Long
    text = Space$(32767)
    n = GetFullPathName(path, Len(text), text, 0)
    If n > 0 And n < Len(text) Then
        FullEditorPath = Left$(text, n)
    Else
        FullEditorPath = NormalPath(path)
    End If
End Function

Public Function ResolveCompiler(ByVal configured As String) As String
    Dim candidate As String, text As String, n As Long
    configured = Unquote(Trim$(configured))
    If Len(configured) > 0 And LCase$(configured) <> "wfc.exe" Then
        If FileExists(configured) Then ResolveCompiler = FullEditorPath(configured)
        Exit Function
    End If
    candidate = FolderOf(EditorExecutable()) & "wfc.exe"
    If FileExists(candidate) Then
        ResolveCompiler = candidate
        Exit Function
    End If
    candidate = Environ$("WFC_HOME")
    If Len(candidate) > 0 Then
        candidate = candidate & "\bin\wfc.exe"
        If FileExists(candidate) Then
            ResolveCompiler = candidate
            Exit Function
        End If
    End If
    text = Space$(32767)
    n = SearchPath(0, "wfc.exe", 0, Len(text), text, 0)
    If n > 0 And n < Len(text) Then ResolveCompiler = Left$(text, n)
End Function

Public Function LaunchEditorProgram(ByVal window As Long, ByVal executable As String, _
    ByVal arguments As String, ByVal directory As String) As Long
    If Len(directory) = 0 Then directory = FolderOf(executable)
    LaunchEditorProgram = ShellExecute(window, "open", executable, arguments, directory, 1)
End Function

Public Function PaneContextMenu(ByVal window As Long, ByVal tools As Boolean, _
    ByVal files As Boolean, ByVal properties As Boolean, ByVal console As Boolean, _
    ByVal watches As Boolean) As Long
    Dim menu As Long, position As WinPoint
    If GetCursorPos(position) = 0 Then Exit Function
    menu = CreatePopupMenu()
    If menu = 0 Then Exit Function
    Call AppendMenu(menu, IIf(tools, 8, 0), 1, "&Toolbar")
    Call AppendMenu(menu, IIf(files, 8, 0), 2, "&Project Files")
    Call AppendMenu(menu, IIf(properties, 8, 0), 3, "&Properties")
    Call AppendMenu(menu, IIf(console, 8, 0), 4, "&Console")
    Call AppendMenu(menu, IIf(watches, 8, 0), 5, "&Watches")
    Call SetForegroundWindow(window)
    PaneContextMenu = TrackPopupMenu(menu, &H102, position.X, position.Y, 0, window, 0)
    Call DestroyMenu(menu)
End Function

Private Function Quoted(ByVal value As String) As String
    Quoted = """" & value & """"
End Function

' Starts `compiler arguments` hidden, in `folder`, through cmd.exe: standard
' input comes from `inputPath` (NUL, or the editor's pipe to the debugger) and
' standard output and errors go to a new log file in the temp folder, which
' the editor reads while the tool runs. `process` is a handle to wait on and
' `processId` the id of cmd.exe, whose tree StopEditorTool ends.
Public Function LaunchEditorTool(ByVal compiler As String, ByVal arguments As String, _
    ByVal folder As String, ByVal inputPath As String, ByRef logPath As String, _
    ByRef process As Long, ByRef processId As Long) As Boolean
    Dim shellPath As String, command As String, task As Double, f As Integer
    Dim previous As String
    On Error GoTo Failed
    logPath = EditorTempName(".log")
    f = FreeFile
    Open logPath For Output As #f
    Close #f
    shellPath = Environ$("ComSpec")
    If Len(shellPath) = 0 Then shellPath = Environ$("SystemRoot") & "\System32\cmd.exe"
    If Not FileExists(shellPath) Then Exit Function
    previous = CurDir$
    command = Quoted(shellPath) & " /d /s /c """ & Quoted(compiler) & " " & arguments & _
        " <" & Quoted(inputPath) & " >" & Quoted(logPath) & " 2>&1"""
    If Len(folder) > 0 Then ChDir folder
    task = Shell(command, vbHide)
    If Len(folder) > 0 Then ChDir previous
    If task <= 0 Then Exit Function
    processId = CLng(task)
    process = OpenEditorProcess(processId)
    LaunchEditorTool = process <> 0
    Exit Function
Failed:
    LaunchEditorTool = False
End Function

' A handle to wait on a process and to read its exit code; 0 when it is gone.
Public Function OpenEditorProcess(ByVal processId As Long) As Long
    OpenEditorProcess = OpenProcess(&H101000, 0, processId)
End Function

' A file name in the temp folder that no other editor uses.
Public Function EditorTempName(ByVal suffix As String) As String
    Static serial As Long
    serial = serial + 1
    EditorTempName = Environ$("TEMP") & "\wfc-editor-" & Hex$(GetCurrentProcessId()) & _
        "-" & Hex$(CLng(Timer * 1000)) & "-" & CStr(serial) & suffix
End Function

' Ends a tool started by LaunchEditorTool and every process it started.
Public Sub StopEditorTool(ByVal processId As Long)
    If processId = 0 Then Exit Sub
    On Error Resume Next
    Call Shell(Quoted(Environ$("SystemRoot") & "\System32\taskkill.exe") & _
        " /F /T /PID " & CStr(processId), vbHide)
End Sub

' A pipe the editor writes debugger commands into; the debugger reads it as
' its standard input (`name` is the path to give LaunchEditorTool).
Public Function OpenEditorPipe(ByRef name As String) As Long
    Dim handle As Long
    name = "\\.\pipe\" & Mid$(EditorTempName(""), Len(Environ$("TEMP")) + 2)
    handle = CreateNamedPipe(name, 2, 1, 1, 4096, 4096, 0, 0)
    If handle = -1 Then handle = 0
    OpenEditorPipe = handle
End Function

' Writes a line to the debugger; false while it has not opened the pipe yet.
Public Function SendEditorPipe(ByVal handle As Long, ByVal text As String) As Boolean
    Dim written As Long
    If handle = 0 Then Exit Function
    Call ConnectNamedPipe(handle, 0)
    text = text & vbLf
    If WriteFile(handle, text, Len(text), written, 0) = 0 Then Exit Function
    SendEditorPipe = written = Len(text)
End Function

Public Sub CloseEditorHandle(ByVal handle As Long)
    If handle <> 0 Then Call CloseHandle(handle)
End Sub

Public Function EditorToolFinished(ByVal process As Long, ByRef state As Long) As Boolean
    If process = 0 Then Exit Function
    If GetExitCodeProcess(process, state) <> 0 Then EditorToolFinished = state <> 259
End Function

Public Function EditorLogChunk(ByVal path As String, ByRef offset As Long) As String
    Dim f As Integer, n As Long, buffer As String
    On Error GoTo Failed
    If Not FileExists(path) Then Exit Function
    f = FreeFile
    Open path For Binary Access Read As #f
    n = LOF(f) - offset
    If n > 0 Then
        buffer = Space$(n)
        Get #f, offset + 1, buffer
        EditorLogChunk = buffer
        offset = offset + Len(buffer)
    End If
    Close #f
    Exit Function
Failed:
    On Error Resume Next
    If f > 0 Then Close #f
End Function

Public Function SourceLineCount(ByVal window As Long) As Long
    If window <> 0 Then SourceLineCount = SendMessage(window, &HBA, 0, 0)
End Function

' Where a text box shows its lines, in the pixels of `margin` (a window
' beside it): the first line in view (from 1), how many lines there are, the
' top of the first one, the distance between lines (0 when there is only
' one line) and the bottom of the view.
Public Sub SourceView(ByVal window As Long, ByVal margin As Long, _
    first As Long, count As Long, top As Long, pitch As Long, bottom As Long)
    Dim here As WinPoint, there As WinPoint, area As WinRect
    Dim at As Long, y As Long, other As Long
    If window = 0 Or margin = 0 Then Exit Sub
    Call ClientToScreen(window, here)
    Call ClientToScreen(margin, there)
    Call GetClientRect(window, area)
    count = SendMessage(window, &HBA, 0, 0)
    at = SendMessage(window, &HCE, 0, 0)
    first = at + 1
    y = SourceLineTop(window, at)
    top = y + here.Y - there.Y
    bottom = area.Bottom + here.Y - there.Y
    If first < count Then
        other = SourceLineTop(window, at + 1)
        pitch = other - y
    ElseIf first > 1 Then
        pitch = y - SourceLineTop(window, at - 1)
    End If
End Sub

' EM_LINEINDEX and EM_POSFROMCHAR; the last line may be empty, which has no
' character to ask for: it is as far below the line before as that one is.
Private Function SourceLineTop(ByVal window As Long, ByVal row As Long) As Long
    Dim place As Long, above As Long
    place = SendMessage(window, &HD6, SendMessage(window, &HBB, row, 0), 0)
    If place <> -1 Then
        SourceLineTop = (place And &HFFFF0000) \ &H10000
    ElseIf row > 1 Then
        above = SourceLineTop(window, row - 1)
        SourceLineTop = 2 * above - SourceLineTop(window, row - 2)
    End If
End Function

' A font `size` pixels high for GDI; the caller deletes it. `quality` is 4 for
' smooth edges, 5 for ClearType.
Public Function EditorFont(ByVal face As String, ByVal size As Long, _
                           ByVal quality As Long) As Long
    ' A LOGFONT: height at 0, weight at 16, character set, quality, name.
    Dim request(0 To 59) As Byte, i As Long
    request(0) = (-size) And 255
    request(1) = ((-size) And &HFF00&) \ 256
    request(2) = 255
    request(3) = 255
    request(16) = 400 And 255
    request(17) = 400 \ 256
    request(23) = 1
    request(26) = quality
    For i = 1 To Len(face)
        request(27 + i) = Asc(Mid$(face, i, 1))
    Next i
    EditorFont = CreateFontIndirect(request(0))
End Function
