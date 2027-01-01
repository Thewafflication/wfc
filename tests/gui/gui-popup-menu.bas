Attribute VB_Name = "modPopup"
Option Explicit
' Reads and uses the menu that PopupMenu opened: Drive, an API timer, runs
' while the menu waits. Its keys: D down, R right, E Enter, X Esc, a dot
' waits one turn.
Private Type RECT
    L As Long
    T As Long
    R As Long
    B As Long
End Type
Private Type POINTAPI
    X As Long
    Y As Long
End Type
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
Private Declare Function GetMenuDefaultItem Lib "user32" (ByVal hMenu As Long, ByVal p As Long, ByVal f As Long) As Long
Private Declare Function GetWindowRect Lib "user32" (ByVal h As Long, r As RECT) As Long
Private Declare Function ClientToScreen Lib "user32" (ByVal h As Long, p As POINTAPI) As Long
' What happened, in order.
Public Trace As String
Private keys As String, at As Long, tid As Long, owner As Long, seen As Long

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

Public Sub Plan(ByVal k As String)
    keys = k: at = 0: seen = 0
End Sub
Public Sub EndPlan()
    keys = ""
End Sub

' A program starts with the mouse buttons as the user holds them. On a desktop
' of its own it never hears of the release, and a menu takes no key while a
' button is down: it would stay open for good.
Private Sub ReleaseButtons()
    Dim k(255) As Byte
    GetKeyboardState k(0)
    k(1) = 0: k(2) = 0
    SetKeyboardState k(0)
End Sub

Public Sub StartDrive(ByVal h As Long)
    owner = h
    ReleaseButtons
    tid = SetTimer(0, 0, 60, AddressOf Drive)
End Sub
Public Sub EndDrive()
    KillTimer 0, tid
End Sub

Public Sub Drive(ByVal h As Long, ByVal m As Long, ByVal id As Long, ByVal t As Long)
    Dim p As Long, n As Long, hm As Long, i As Long, s As String, r As RECT, o As POINTAPI, k As Long
    On Error Resume Next
    n = Popups(p)
    If n = 0 Then Exit Sub
    If n <> seen Then
        seen = n
        hm = SendMessage(p, &H1E1, 0, 0)
        GetWindowRect p, r
        ClientToScreen owner, o
        ' The first menu's place: its right edge for one that opens leftwards.
        If n = 1 And r.L - o.X > 120 Then
            Trace = Trace & "to " & (r.R - o.X) & "," & (r.T - o.Y)
        ElseIf n = 1 Then
            Trace = Trace & "at " & (r.L - o.X) & "," & (r.T - o.Y)
        End If
        If n = 1 Then Trace = Trace & " default " & GetMenuDefaultItem(hm, 1, 1) & ";"
        For i = 0 To GetMenuItemCount(hm) - 1
            s = String$(100, 0)
            k = GetMenuString(hm, i, s, 100, &H400)
            s = Left$(s, k)
            If i > 0 Then Trace = Trace & ","
            Trace = Trace & Replace(s, vbTab, "<tab>") & ":" & Hex$(GetMenuState(hm, i, &H400) And &HFFF)
        Next
        Trace = Trace & ";"
        Exit Sub
    End If
    k = 0
    at = at + 1
    If at > Len(keys) + 3 Then
        k = 27
    Else
        Select Case Mid$(keys, at, 1)
            Case "D": k = 40
            Case "R": k = 39
            Case "E": k = 13
            Case "X": k = 27
        End Select
    End If
    If k <> 0 Then PostMessage p, &H100, k, 1
End Sub
