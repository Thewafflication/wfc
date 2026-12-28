Attribute VB_Name = "BreakpointChecks"
Option Explicit

' Where breakpoints go when the text changes. Each check sets breakpoints on
' the lines named, changes `Text` and prints the lines they are on after it.
Private Const Text As String = "one|two|two|three||five"

Private Sub Check(ByVal what As String, ByVal lines As String, _
                  ByVal after As String, ByVal caret As Long)
    Dim parts() As String, i As Long, result As String, moved As Boolean
    ForgetBreakpoints
    AddBreakpoint "Other.bas", 2
    parts = Split(lines, " ")
    For i = 0 To UBound(parts)
        AddBreakpoint "File.bas", CLng(parts(i))
    Next i
    after = Replace(after, "|", vbCrLf)
    moved = MoveBreakpoints("file.BAS", Replace(Text, "|", vbCrLf), after, caret)
    For i = 0 To BreakpointCount() - 1
        result = result & " " & BreakpointPlace(i)
    Next i
    Print what; ":"; result; " "; moved
End Sub

Public Sub Main()
    ' Typing and Enter: the caret is where the edit ends.
    Check "typed in a line", "2 4", "one|twox|two|three||five", 9
    Check "new line at the top", "1 4", "|one|two|two|three||five", 2
    Check "Enter at the end of line 1", "1 2", "one||two|two|three||five", 7
    Check "Enter inside line 4", "4 5", "one|two|two|th|ree||five", 19
    Check "Enter before line 6", "5 6", "one|two|two|three|||five", 26
    ' Equal lines: only the caret tells which one is new.
    Check "copy of two above", "2", "one|two|two|two|three||five", 10
    Check "copy of two below", "2", "one|two|two|two|three||five", 15
    ' Deleting: a breakpoint on a deleted line goes, the others follow.
    Check "line 2 deleted", "1 2 3 4", "one|two|three||five", 5
    Check "line 3 deleted", "2 3 4", "one|two|three||five", 10
    Check "Backspace joins 4 to 3", "3 4 5", "one|two|twothree||five", 13
    Check "all deleted", "1 6", "", 0
    ' Pasting over lines, and changes made elsewhere (no caret).
    Check "lines 2 and 3 replaced", "2 4", "one|a|b|c|three||five", 14
    Check "header line added", "1 6", "one|two|two|new|three||five", -1
    Check "nothing changed", "2", Text, -1
End Sub
