Attribute VB_Name = "EditorShells"
Option Explicit

Private Declare Function CreatePseudoConsole Lib "kernel32" ( _
    ByVal size As Long, ByVal keys As Long, ByVal output As Long, _
    ByVal flags As Long, console As Long) As Long
Private Declare Function RegOpenKeyEx Lib "advapi32" Alias "RegOpenKeyExA" ( _
    ByVal root As Long, ByVal path As String, ByVal options As Long, _
    ByVal access As Long, key As Long) As Long
Private Declare Function RegQueryValueEx Lib "advapi32" Alias "RegQueryValueExA" ( _
    ByVal key As Long, ByVal name As String, ByVal reserved As Long, _
    kind As Long, ByVal data As String, size As Long) As Long
Private Declare Function RegCloseKey Lib "advapi32" (ByVal key As Long) As Long
Private Declare Function SearchPath Lib "kernel32" Alias "SearchPathA" ( _
    ByVal paths As Long, ByVal file As String, ByVal extension As Long, _
    ByVal length As Long, ByVal result As String, ByVal filePart As Long) As Long

Private Const CurrentUser As Long = &H80000001
Private Const LocalMachine As Long = &H80000002

Private names() As String
Private commands() As String
Private count As Long
Private looked As Boolean

Public Function ShellCount() As Long
    FindShells
    ShellCount = count
End Function

Public Function ShellName(ByVal index As Long) As String
    ShellName = names(index)
End Function

Public Function ShellCommand(ByVal index As Long) As String
    ShellCommand = commands(index)
End Function

' Pseudo consoles came with Windows 10 version 1809. Without them the editor
' offers no shells. (A console of no size is refused where there are any.)
Private Function HasPseudoConsoles() As Boolean
    Dim console(0 To 1) As Long
    On Error GoTo Missing
    HasPseudoConsoles = CreatePseudoConsole(0, 0, 0, 0, console(0)) <> 0
Missing:
End Function

Private Sub AddShell(ByVal name As String, ByVal path As String, ByVal arguments As String)
    Dim i As Long, command As String
    If Len(path) = 0 Then Exit Sub
    If Not FileExists(path) Then Exit Sub
    command = """" & path & """"
    If Len(arguments) > 0 Then command = command & " " & arguments
    For i = 0 To count - 1
        If names(i) = name Then Exit Sub
    Next i
    ReDim Preserve names(0 To count)
    ReDim Preserve commands(0 To count)
    names(count) = name
    commands(count) = command
    count = count + 1
End Sub

Private Function OnPath(ByVal file As String) As String
    Dim text As String, n As Long
    text = Space$(1024)
    n = SearchPath(0, file, 0, Len(text), text, 0)
    If n > 0 And n < Len(text) Then OnPath = Left$(text, n)
End Function

' A text value of the registry's 64-bit view; "" when there is none.
Private Function RegistryText(ByVal root As Long, ByVal path As String, _
                              ByVal name As String) As String
    Dim key(0 To 1) As Long, kind As Long, text As String, size As Long
    If RegOpenKeyEx(root, path, 0, &H20119, key(0)) <> 0 Then Exit Function
    text = Space$(1024)
    size = Len(text)
    If RegQueryValueEx(key(0), name, 0, kind, text, size) = 0 And size > 1 Then
        If kind = 1 Or kind = 2 Then RegistryText = Left$(text, size - 1)
    End If
    Call RegCloseKey(key(0))
End Function

Private Sub FindShells()
    Dim system As String, folder As String
    If looked Then Exit Sub
    looked = True
    If Not HasPseudoConsoles() Then Exit Sub
    system = Environ$("SystemRoot")
    ' A 32-bit editor sees the 64-bit programs of Windows under this name.
    folder = system & "\System32"
    If FileExists(system & "\Sysnative\cmd.exe") Then folder = system & "\Sysnative"
    AddShell "Command Prompt", folder & "\cmd.exe", ""
    AddShell "Windows PowerShell", folder & "\WindowsPowerShell\v1.0\powershell.exe", "-NoLogo"
    AddShell "PowerShell 7", OnPath("pwsh.exe"), "-NoLogo"
    AddShell "PowerShell 7", Environ$("ProgramW6432") & "\PowerShell\7\pwsh.exe", "-NoLogo"
    AddShell "PowerShell 7", Environ$("ProgramFiles") & "\PowerShell\7\pwsh.exe", "-NoLogo"
    AddGit RegistryText(LocalMachine, "SOFTWARE\GitForWindows", "InstallPath")
    AddGit RegistryText(CurrentUser, "SOFTWARE\GitForWindows", "InstallPath")
    AddGit Environ$("ProgramW6432") & "\Git"
    AddGit Environ$("ProgramFiles") & "\Git"
    ' wsl.exe is on every Windows 11, with or without a Linux to start.
    If Len(RegistryText(CurrentUser, _
        "Software\Microsoft\Windows\CurrentVersion\Lxss", "DefaultDistribution")) > 0 Then
        AddShell "WSL", folder & "\wsl.exe", ""
    End If
    AddShell "MSYS2", Environ$("SystemDrive") & "\msys64\usr\bin\bash.exe", "--login -i"
    AddShell "Cygwin", Environ$("SystemDrive") & "\cygwin64\bin\bash.exe", "--login -i"
End Sub

Private Sub AddGit(ByVal folder As String)
    If Len(folder) > 0 Then AddShell "Git Bash", folder & "\bin\bash.exe", "--login -i"
End Sub
