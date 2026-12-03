Attribute VB_Name = "AddressOfCallbacks"
Option Explicit
' AddressOf: procedures of a standard module called back by DLL routines
' (REQ-0307).
Private Declare Function CallWindowProc Lib "user32" Alias "CallWindowProcA" (ByVal lpPrevWndFunc As Long, ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function EnumWindows Lib "user32" (ByVal lpEnumFunc As Long, ByVal lParam As Long) As Long
Private Declare Function WfcCallBack Lib "wfc_declare_test.dll" (ByVal procedure As Long, ByVal a As Long) As Long
Public Seen As Long

Function WndProc(ByVal h As Long, ByVal m As Long, ByVal w As Long, ByVal l As Long) As Long
    WndProc = h + m * 10 + w * 100 + l * 1000
End Function

Function Counter(ByVal h As Long, ByVal stopAt As Long) As Long
    Seen = Seen + 1
    Counter = Seen < stopAt
End Function

Function Twice(ByVal a As Long, n As Long, d As Double) As Long
    n = n * 2
    d = d * 2
    Twice = a + 1
End Function

Private Sub Note(ByVal h As Long, ByVal m As Long, ByVal w As Long, ByVal l As Long)
    Seen = Seen + m
End Sub

Function Addr(ByVal p As Long) As Long
    Addr = p
End Function

Sub Main()
    Print CallWindowProc(AddressOf WndProc, 1, 2, 3, 4)
    Print EnumWindows(AddressOf Counter, 3), Seen
    Print WfcCallBack(AddressOf Twice, 20)
    Print Addr(AddressOf WndProc) = Addr(AddressOf WndProc), Addr(AddressOf WndProc) <> 0
    Print Addr(AddressOf WndProc) <> Addr(AddressOf Twice)
    Dim r As Long
    r = CallWindowProc(AddressOf Note, 0, 10, 0, 0)
    Print Seen
End Sub
