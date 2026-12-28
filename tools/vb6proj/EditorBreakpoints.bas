Attribute VB_Name = "EditorBreakpoints"
Option Explicit

' The breakpoints of the open project: a file's name and a line counted from
' 1. F9 and the line number margin work on this one list.
Private Type SourceBreak
    File As String
    Line As Long
End Type

Private breaks() As SourceBreak
Private count As Long

Public Function BreakpointCount() As Long
    BreakpointCount = count
End Function

' "File.bas:12", as the debugger names a place.
Public Function BreakpointPlace(ByVal index As Long) As String
    BreakpointPlace = breaks(index).File & ":" & CStr(breaks(index).Line)
End Function

' The position in the list, or -1 when the line has no breakpoint.
Public Function FindBreakpoint(ByVal file As String, ByVal line As Long) As Long
    Dim i As Long
    FindBreakpoint = -1
    For i = 0 To count - 1
        If breaks(i).Line = line Then
            If LCase$(breaks(i).File) = LCase$(file) Then
                FindBreakpoint = i
                Exit Function
            End If
        End If
    Next i
End Function

Public Function FileHasBreakpoints(ByVal file As String) As Boolean
    Dim i As Long
    For i = 0 To count - 1
        If LCase$(breaks(i).File) = LCase$(file) Then FileHasBreakpoints = True
    Next i
End Function

Public Sub AddBreakpoint(ByVal file As String, ByVal line As Long)
    ReDim Preserve breaks(0 To count)
    breaks(count).File = file
    breaks(count).Line = line
    count = count + 1
End Sub

Public Sub RemoveBreakpoint(ByVal index As Long)
    Dim i As Long
    For i = index To count - 2
        breaks(i).File = breaks(i + 1).File
        breaks(i).Line = breaks(i + 1).Line
    Next i
    count = count - 1
End Sub

Public Sub ForgetBreakpoints()
    count = 0
End Sub

Private Function LineBreaks(ByVal text As String) As Long
    Dim at As Long
    at = InStr(text, vbLf)
    Do While at > 0
        LineBreaks = LineBreaks + 1
        at = InStr(at + 1, text, vbLf)
    Loop
End Function

' How many characters come before a line; -1 past the end.
Private Function LineOffset(ByVal text As String, ByVal line As Long) As Long
    Dim i As Long, at As Long
    For i = 2 To line
        at = InStr(at + 1, text, vbLf)
        If at = 0 Then
            LineOffset = -1
            Exit Function
        End If
    Next i
    LineOffset = at
End Function

Private Function SameStart(ByVal a As String, ByVal b As String, _
                           ByVal most As Long) As Long
    Dim low As Long, middle As Long
    Do While low < most
        middle = (low + most + 1) \ 2
        If Mid$(a, low + 1, middle - low) = Mid$(b, low + 1, middle - low) Then
            low = middle
        Else
            most = middle - 1
        End If
    Loop
    SameStart = low
End Function

Private Function SameEnd(ByVal a As String, ByVal b As String, _
                         ByVal most As Long) As Long
    Dim low As Long, middle As Long
    Do While low < most
        middle = (low + most + 1) \ 2
        If Right$(a, middle) = Right$(b, middle) Then
            low = middle
        Else
            most = middle - 1
        End If
    Loop
    SameEnd = low
End Function

' Breakpoints stay with their statements when the text of `file` changes from
' `before` to `after`: lines inserted or deleted above move them, and one
' whose line is deleted goes away. `caret` counts the characters before the
' end of the edit (the caret after typing), which tells equal lines apart; -1
' when that is not known. True when a breakpoint moved or went.
Public Function MoveBreakpoints(ByVal file As String, ByVal before As String, _
                                ByVal after As String, ByVal caret As Long) As Boolean
    Dim shorter As Long, head As Long, tail As Long, oldEnd As Long
    Dim moved As Long, start As Long, i As Long, other As Long
    Dim replaced As String, drop As Boolean
    If before = after Or Not FileHasBreakpoints(file) Then Exit Function
    shorter = Len(before)
    If Len(after) < shorter Then shorter = Len(after)
    tail = -1
    If caret >= 0 And Len(after) - caret <= shorter Then
        tail = Len(after) - caret
        If Right$(before, tail) <> Right$(after, tail) Then tail = -1
    End If
    If tail < 0 Then tail = SameEnd(before, after, shorter)
    head = SameStart(before, after, shorter - tail)
    oldEnd = Len(before) - tail
    replaced = Mid$(before, head + 1, oldEnd - head)
    moved = LineBreaks(Mid$(after, head + 1, Len(after) - tail - head)) - _
            LineBreaks(replaced)
    i = 0
    Do While i < count
        drop = False
        If LCase$(breaks(i).File) = LCase$(file) Then
            start = LineOffset(before, breaks(i).Line)
            If start < 0 Then
                drop = True
            ElseIf start >= oldEnd Then
                If start >= head And moved <> 0 Then
                    breaks(i).Line = breaks(i).Line + moved
                    MoveBreakpoints = True
                End If
            ElseIf start > head Or (start = head And InStr(replaced, vbLf) > 0) Then
                drop = True
            End If
            If Not drop Then
                other = FindBreakpoint(file, breaks(i).Line)
                drop = other >= 0 And other < i
            End If
        End If
        If drop Then
            RemoveBreakpoint i
            MoveBreakpoints = True
        Else
            i = i + 1
        End If
    Loop
End Function
