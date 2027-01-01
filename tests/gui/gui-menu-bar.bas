Attribute VB_Name = "modBar"
Option Explicit
' Opens a menu of a form's menu bar as Alt and a letter do, and reads and uses
' it: Drive, an API timer, runs while the menu waits. Its keys: D down,
' R right, E Enter, X Esc, a question mark writes down the last menu's items,
' a dot waits one turn.
Private Declare Function GetKeyboardState Lib "user32" (k As Byte) As Long
Private Declare Function SetKeyboardState Lib "user32" (k As Byte) As Long
Private Declare Function SetTimer Lib "user32" (ByVal hWnd As Long, ByVal id As Long, ByVal ms As Long, ByVal proc As Long) As Long
Private Declare Function KillTimer Lib "user32" (ByVal hWnd As Long, ByVal id As Long) As Long
Private Declare Function FindWindowEx Lib "user32" Alias "FindWindowExA" (ByVal p As Long, ByVal c As Long, ByVal cls As String, ByVal t As Long) As Long
Private Declare Function IsWindowVisible Lib "user32" (ByVal h As Long) As Long
Private Declare Function GetWindowThreadProcessId Lib "user32" (ByVal h As Long, pid As Long) As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal h As Long, ByVal m As Long, ByVal w As Long, ByVal l As Long) As Long
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal h As Long, ByVal m As Long, ByVal w As Long, ByVal l As Long) As Long
Private Declare Function GetMenuString Lib "user32" Alias "GetMenuStringA" (ByVal hMenu As Long, ByVal i As Long, ByVal s As String, ByVal n As Long, ByVal f As Long) As Long
Private Declare Function GetMenuItemCount Lib "user32" (ByVal hMenu As Long) As Long
Private Declare Function GetMenuState Lib "user32" (ByVal hMenu As Long, ByVal i As Long, ByVal f As Long) As Long
Private Declare Function GetMenu Lib "user32" (ByVal h As Long) As Long
' What happened, in order.
Public Trace As String
Private keys As String, at As Long, tid As Long, owner As Long

Private Function Popups(last As Long) As Long
    Dim h As Long, pid As Long
    last = 0
    Do
        h = FindWindowEx(0, h, "#32768", 0)
        If h = 0 Then Exit Do
        GetWindowThreadProcessId h, pid
        If pid = GetCurrentProcessId() Then
            If IsWindowVisible(h) <> 0 Then
                If last = 0 Then last = h
                Popups = Popups + 1
            End If
        End If
    Loop
End Function

Public Function IsOpen() As Boolean
    Dim h As Long
    IsOpen = Popups(h) > 0
End Function

Private Function Items(ByVal hm As Long) As String
    Dim i As Long, s As String, k As Long
    For i = 0 To GetMenuItemCount(hm) - 1
        s = String$(100, 0)
        k = GetMenuString(hm, i, s, 100, &H400)
        If i > 0 Then Items = Items & ","
        ' Without what is highlighted.
        Items = Items & Replace(Left$(s, k), vbTab, "<tab>") & ":" & Hex$(GetMenuState(hm, i, &H400) And &HF7F)
    Next
    Items = "[" & Items & "]"
End Function

' The titles of the menu bar of a window.
Public Function Bar(ByVal h As Long) As String
    Bar = Items(GetMenu(h))
End Function

' A program starts with the mouse buttons as the user holds them. On a desktop
' of its own it never hears of the release, and a menu takes no key while a
' button is down: it would stay open for good.
Private Sub ReleaseButtons()
    Dim k(255) As Byte
    GetKeyboardState k(0)
    k(1) = 0: k(2) = 0
    SetKeyboardState k(0)
End Sub

Public Sub StartDrive()
    ReleaseButtons
    tid = SetTimer(0, 0, 50, AddressOf Drive)
End Sub
Public Sub EndDrive()
    KillTimer 0, tid
End Sub

' Opens the menu of `letter` and waits until it is closed again; the keys
' come from Drive. With `inside` the call itself waits, else the program's
' own loop opens the menu.
Public Sub OpenMenu(ByVal h As Long, ByVal letter As String, ByVal k As String, Optional ByVal inside As Boolean)
    Dim turns As Long
    Trace = ""
    keys = k: at = 0: owner = h
    If inside Then
        SendMessage h, &H112, &HF100&, Asc(letter)
    Else
        PostMessage h, &H112, &HF100&, Asc(letter)
    End If
    For turns = 1 To 5
        DoEvents
    Next
    keys = ""
End Sub

Public Sub OpenPopup(ByVal f As Form, ByVal menu As Object, ByVal k As String)
    Trace = ""
    keys = k: at = 0: owner = f.hWnd
    f.PopupMenu menu, 0, 300, 600
    keys = ""
End Sub

Public Sub Drive(ByVal h As Long, ByVal m As Long, ByVal id As Long, ByVal t As Long)
    Dim p As Long, k As Long
    On Error Resume Next
    If Popups(p) = 0 Then
        ' None yet, or only the bar has the keyboard.
        If at = 0 Or keys = "" Then Exit Sub
        p = owner
    End If
    at = at + 1
    If at > Len(keys) Then
        k = 27
    Else
        Select Case Mid$(keys, at, 1)
            Case "D": k = 40
            Case "R": k = 39
            Case "E": k = 13
            Case "X": k = 27
            Case "?": If p = owner Then Trace = Trace & "none;" Else Trace = Trace & Items(SendMessage(p, &H1E1, 0, 0)) & ";"
        End Select
    End If
    If k <> 0 Then PostMessage p, &H100, k, 1
End Sub
