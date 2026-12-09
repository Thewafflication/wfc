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
Private Declare Function ShellExecute Lib "shell32" Alias "ShellExecuteA" ( _
    ByVal owner As Long, ByVal operation As String, ByVal file As String, _
    ByVal arguments As String, ByVal folder As String, ByVal show As Long) As Long

Private Const Base64Alphabet As String = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"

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
    ByVal files As Boolean, ByVal properties As Boolean, ByVal console As Boolean) As Long
    Dim menu As Long, position As WinPoint
    If GetCursorPos(position) = 0 Then Exit Function
    menu = CreatePopupMenu()
    If menu = 0 Then Exit Function
    Call AppendMenu(menu, IIf(tools, 8, 0), 1, "&Tools")
    Call AppendMenu(menu, IIf(files, 8, 0), 2, "&Project Files")
    Call AppendMenu(menu, IIf(properties, 8, 0), 3, "&Properties")
    Call AppendMenu(menu, IIf(console, 8, 0), 4, "&Console")
    Call SetForegroundWindow(window)
    PaneContextMenu = TrackPopupMenu(menu, &H102, position.X, position.Y, 0, window, 0)
    Call DestroyMenu(menu)
End Function

Private Function PsLiteral(ByVal value As String) As String
    PsLiteral = "'" & Replace(value, "'", "''") & "'"
End Function

Private Sub EncodeByte(ByVal value As Long, ByRef bits As Long, _
                       ByRef width As Long, ByRef encoded As String)
    Dim unit As Long
    bits = bits * 256 + value
    width = width + 8
    Do While width >= 6
        width = width - 6
        unit = 2 ^ width
        encoded = encoded & Mid$(Base64Alphabet, (bits \ unit) + 1, 1)
        bits = bits Mod unit
    Loop
End Sub

Private Function EncodePowerShell(ByVal script As String) As String
    Dim i As Long, value As Long, bits As Long, width As Long, encoded As String
    For i = 1 To Len(script)
        value = AscW(Mid$(script, i, 1)) And &HFFFF&
        EncodeByte value And 255, bits, width, encoded
        EncodeByte value \ 256, bits, width, encoded
    Next i
    If width > 0 Then
        encoded = encoded & Mid$(Base64Alphabet, bits * (2 ^ (6 - width)) + 1, 1)
    End If
    Do While Len(encoded) Mod 4 <> 0
        encoded = encoded & "="
    Loop
    EncodePowerShell = encoded
End Function

Public Function LaunchEditorBuild(ByVal compiler As String, ByVal inputPath As String, _
    ByVal outputPath As String, ByRef logPath As String, ByRef donePath As String, _
    ByRef process As Long) As Boolean
    Dim prefix As String, script As String, ps As String, task As Double
    On Error GoTo Failed
    prefix = Environ$("TEMP") & "\wfc-editor-build-" & Hex$(GetCurrentProcessId()) & _
             "-" & Hex$(CLng(Timer * 1000))
    logPath = prefix & ".log"
    donePath = prefix & ".done"
    If FileExists(logPath) Or FileExists(donePath) Then Exit Function
    ps = Environ$("SystemRoot") & "\System32\WindowsPowerShell\v1.0\powershell.exe"
    If Not FileExists(ps) Then Exit Function
    script = "$code=1;try{Set-Location -ErrorAction Stop -LiteralPath " & _
        PsLiteral(FolderOf(inputPath)) & "; & " & PsLiteral(compiler) & _
        " build " & PsLiteral(inputPath) & " -o " & PsLiteral(outputPath) & _
        " 2>&1 | ForEach-Object{Add-Content -LiteralPath " & PsLiteral(logPath) & _
        " -Value ([string]$_) -Encoding Default};$code=$LASTEXITCODE}" & _
        "catch{Add-Content -LiteralPath " & PsLiteral(logPath) & _
        " -Value ([string]$_) -Encoding Default}" & _
        "finally{[IO.File]::WriteAllText(" & PsLiteral(donePath & ".tmp") & _
        ",[string]$code);[IO.File]::Move(" & PsLiteral(donePath & ".tmp") & _
        "," & PsLiteral(donePath) & ")}"
    task = Shell("""" & ps & """ -NoProfile -NonInteractive -EncodedCommand " & _
                 EncodePowerShell(script), vbHide)
    If task > 0 Then process = OpenProcess(&H1000, 0, CLng(task))
    LaunchEditorBuild = task > 0
    Exit Function
Failed:
    LaunchEditorBuild = False
End Function

Public Function BuildProcessFinished(ByVal process As Long, ByRef state As Long) As Boolean
    If process = 0 Then Exit Function
    If GetExitCodeProcess(process, state) <> 0 Then BuildProcessFinished = state <> 259
End Function

Public Sub CloseBuildProcess(ByVal process As Long)
    If process <> 0 Then Call CloseHandle(process)
End Sub

Public Function BuildLogChunk(ByVal path As String, ByRef offset As Long) As String
    Dim f As Integer, n As Long, buffer As String
    On Error GoTo Failed
    If Not FileExists(path) Then Exit Function
    f = FreeFile
    Open path For Binary Access Read As #f
    n = LOF(f) - offset
    If n > 0 Then
        buffer = Space$(n)
        Get #f, offset + 1, buffer
        BuildLogChunk = buffer
        offset = offset + Len(buffer)
    End If
    Close #f
    Exit Function
Failed:
    On Error Resume Next
    If f > 0 Then Close #f
End Function
