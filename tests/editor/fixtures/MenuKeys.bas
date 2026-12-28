Attribute VB_Name = "MenuKeys"
Option Explicit

' Answers the menu that a test opens in WFC Editor. The editor waits in the
' menu's own loop then, so its UI script cannot. Presses Up and Enter: the last
' item.
Private Declare Function FindWindowEx Lib "user32" Alias "FindWindowExA" ( _
    ByVal parent As Long, ByVal after As Long, ByVal className As String, _
    ByVal title As Long) As Long
Private Declare Function FindWindow Lib "user32" Alias "FindWindowA" ( _
    ByVal className As Long, ByVal title As String) As Long
Private Declare Function GetWindowThreadProcessId Lib "user32" ( _
    ByVal window As Long, processId As Long) As Long
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" ( _
    ByVal window As Long, ByVal message As Long, _
    ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Sub Sleep Lib "kernel32" (ByVal milliseconds As Long)

Sub Main()
    Dim attempt As Long, editor As Long, menu As Long, owner As Long, other As Long
    For attempt = 1 To 600
        editor = FindWindow(0, "Window - WFC Editor")
        If editor <> 0 Then
            Call GetWindowThreadProcessId(editor, owner)
            menu = FindWindowEx(0, 0, "#32768", 0)
            Do While menu <> 0
                Call GetWindowThreadProcessId(menu, other)
                If other = owner Then
                    Sleep 200
                    Call PostMessage(editor, &H100, 38, 0)
                    Call PostMessage(editor, &H100, 13, 0)
                    Exit Sub
                End If
                menu = FindWindowEx(0, menu, "#32768", 0)
            Loop
        End If
        Sleep 100
    Next attempt
End Sub
