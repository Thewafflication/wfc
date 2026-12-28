VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcTerminal"
Option Explicit

' A shell in a pseudo console (`wfc console-host`) and the screen it draws,
' shown in a PictureBox while it is the one in front. The form hands on the
' keys and the mouse and calls `Poll` from a timer.

Private Type TextSize
    X As Long
    Y As Long
End Type

Private Type TextArea
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function CreateNamedPipe Lib "kernel32" Alias "CreateNamedPipeA" ( _
    ByVal name As String, ByVal openMode As Long, ByVal pipeMode As Long, _
    ByVal instances As Long, ByVal outSize As Long, ByVal inSize As Long, _
    ByVal timeout As Long, ByVal security As Long) As Long
Private Declare Function ConnectNamedPipe Lib "kernel32" ( _
    ByVal pipe As Long, ByVal overlapped As Long) As Long
Private Declare Function PeekNamedPipe Lib "kernel32" ( _
    ByVal pipe As Long, ByVal buffer As Long, ByVal size As Long, _
    ByVal taken As Long, available As Long, ByVal left As Long) As Long
Private Declare Function ReadFile Lib "kernel32" ( _
    ByVal file As Long, buffer As Byte, ByVal size As Long, _
    taken As Long, ByVal overlapped As Long) As Long
Private Declare Function WriteFile Lib "kernel32" ( _
    ByVal file As Long, ByVal buffer As String, ByVal length As Long, _
    written As Long, ByVal overlapped As Long) As Long
Private Declare Function SelectObject Lib "gdi32" ( _
    ByVal hdc As Long, ByVal item As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal item As Long) As Long
Private Declare Function SetTextColor Lib "gdi32" ( _
    ByVal hdc As Long, ByVal color As Long) As Long
Private Declare Function SetBkColor Lib "gdi32" ( _
    ByVal hdc As Long, ByVal color As Long) As Long
Private Declare Function GetTextExtentPoint32 Lib "gdi32" _
    Alias "GetTextExtentPoint32A" ( _
    ByVal hdc As Long, ByVal text As String, ByVal length As Long, _
    size As TextSize) As Long
Private Declare Function ExtTextOutW Lib "gdi32" ( _
    ByVal hdc As Long, ByVal x As Long, ByVal y As Long, ByVal options As Long, _
    area As TextArea, text As Integer, ByVal count As Long, steps As Long) As Long

' Another program that made a pipe of this name first gets nothing, and
' other machines cannot open it. Reading and writing do not wait.
Private Const OnlyPipe As Long = &H80000
Private Const LocalPipe As Long = 9
Private Const History As Long = 500
Private Const Paper As Long = &H3F3328
Private Const Ink As Long = &HF7F5F1

Private title As String
Private keyPipe As Long
Private screenPipe As Long
Private process As Long
Private pending As String       ' keys not taken by the pipe yet
Private ended As Boolean

Private panel As Object         ' the PictureBox, while this shell is in front
Private font As Long
Private cellW As Long
Private cellH As Long

' The screen: `total` rows in a ring, of which `rows` from `top` are shown
' and the `saved` ones before them have scrolled away.
Private cols As Long
Private rows As Long
Private total As Long
Private top As Long
Private saved As Long
Private back As Long            ' how far the view is scrolled back
Private chars() As Integer
Private inks() As Long
Private papers() As Long
Private stale() As Boolean
Private everyRow As Boolean     ' all of them are

Private curX As Long
Private curY As Long
Private wrapNext As Boolean
Private ink1 As Long
Private paper1 As Long
Private bright As Boolean
Private inverse As Boolean
Private regionTop As Long
Private regionEnd As Long
Private showCursor As Boolean
Private focused As Boolean
Private keysForApp As Boolean
Private pasteMarks As Boolean
Private keepX As Long
Private keepY As Long
Private otherOpen As Boolean    ' the alternate screen
Private otherChars() As Integer
Private otherInks() As Long
Private otherPapers() As Long
Private otherCols As Long
Private otherRows As Long

Private mode As Long            ' 0 text, 1 after Esc, 2 CSI, 3 a title, 4 skip one
Private sequence As String
Private code As Long            ' a UTF-8 character in pieces
Private more As Long

Private markFrom As Long        ' the selection, in cells from the view's top
Private markTo As Long
Private marking As Boolean

Public Property Get Name() As String
    Name = title
End Property

Public Property Get Finished() As Boolean
    Finished = ended
End Property

Public Property Get SavedRows() As Long
    SavedRows = saved
End Property

Public Property Get ScrolledBack() As Long
    ScrolledBack = back
End Property

' Starts `command` in `folder` with the console host of `compiler`.
Public Function Start(ByVal compiler As String, ByVal text As String, _
    ByVal command As String, ByVal folder As String, _
    ByVal columns As Long, ByVal lines As Long) As Boolean
    Dim base As String, rowText As String, task As Double
    title = text
    cols = 0
    ink1 = -1: paper1 = -1
    showCursor = True
    Resize columns, lines
    base = "\\.\pipe\" & FileTitle(EditorTempName(""))
    keyPipe = CreateNamedPipe(base & "-keys", OnlyPipe Or 2, LocalPipe, 1, 65536, 65536, 0, 0)
    screenPipe = CreateNamedPipe(base & "-screen", OnlyPipe Or 1, LocalPipe, 1, 65536, 65536, 0, 0)
    If keyPipe = -1 Then keyPipe = 0
    If screenPipe = -1 Then screenPipe = 0
    If keyPipe = 0 Or screenPipe = 0 Then
        Shutdown
        Exit Function
    End If
    rowText = Quote(compiler) & " console-host --in " & base & "-keys --out " & base & _
        "-screen --size " & cols & "x" & rows
    If Right$(folder, 1) = "\" And Len(folder) > 3 Then folder = Left$(folder, Len(folder) - 1)
    If Right$(folder, 1) = "\" Then folder = folder & "."
    If Len(folder) > 0 Then rowText = rowText & " --folder " & Quote(folder)
    rowText = rowText & " --command " & Quote(Replace(command, """", "\"""))
    On Error GoTo Failed
    task = Shell(rowText, vbHide)
    process = OpenEditorProcess(CLng(task))
    Start = process <> 0
    If Start Then Exit Function
Failed:
    Shutdown
End Function

Private Function Quote(ByVal text As String) As String
    Quote = """" & text & """"
End Function

' Closing the pipes ends the shell and everything it started.
Public Sub Shutdown()
    CloseEditorHandle keyPipe
    CloseEditorHandle screenPipe
    CloseEditorHandle process
    keyPipe = 0
    screenPipe = 0
    process = 0
    ended = True
    Detach
End Sub

' Takes what the shell wrote; true when the screen changed.
Public Function Poll() As Boolean
    Dim available As Long, taken As Long, buffer() As Byte, i As Long
    Dim state As Long, done As Boolean, round As Long, began As Single
    If ended Then Exit Function
    began = Timer
    done = EditorToolFinished(process, state)
    Call ConnectNamedPipe(keyPipe, 0)
    Call ConnectNamedPipe(screenPipe, 0)
    SendPending
    For round = 1 To 64
        available = 0
        If PeekNamedPipe(screenPipe, 0, 0, 0, available, 0) = 0 Then Exit For
        If available <= 0 Then Exit For
        If available > 4096 Then available = 4096
        ReDim buffer(0 To available - 1)
        If ReadFile(screenPipe, buffer(0), available, taken, 0) = 0 Then Exit For
        Poll = True
        i = 0
        Do While i < taken
            i = TakeText(buffer, i, taken)
            If i < taken Then
                TakeByte buffer(i)
                i = i + 1
            End If
        Loop
        ' A shell that writes without end must not hold up the editor.
        If Abs(Timer - began) > 0.04 Then Exit For
    Next round
    If Poll Then Paint
    If done And Not Poll Then ended = True
End Function

' ---- The screen's cells

Private Function Cell(ByVal row As Long) As Long
    Cell = ((top + row + total) Mod total) * cols
End Function

Private Sub Wipe(ByVal row As Long, ByVal first As Long, ByVal last As Long)
    Dim i As Long, at As Long
    If last >= cols Then last = cols - 1
    at = Cell(row)
    For i = at + first To at + last
        chars(i) = 32
        inks(i) = ink1
        papers(i) = paper1
    Next i
    If row >= 0 Then stale(row) = True
End Sub

Private Sub CopyRow(ByVal from As Long, ByVal target As Long)
    Dim a As Long, b As Long, i As Long
    a = Cell(from)
    b = Cell(target)
    For i = 0 To cols - 1
        chars(b + i) = chars(a + i)
        inks(b + i) = inks(a + i)
        papers(b + i) = papers(a + i)
    Next i
    stale(target) = True
End Sub

Private Sub AllStale()
    everyRow = True
End Sub

' Gives the console another size; what fits of the old text stays.
Public Sub Resize(ByVal columns As Long, ByVal lines As Long)
    Dim newChars() As Integer, newInks() As Long, newPapers() As Long
    Dim r As Long, c As Long, a As Long, b As Long, keep As Long, size As Long
    Dim shift As Long
    If columns < 10 Then columns = 10
    If lines < 2 Then lines = 2
    If columns > 400 Then columns = 400
    If lines > 200 Then lines = 200
    If columns = cols And lines = rows Then Exit Sub
    size = History + lines
    ReDim newChars(0 To size * columns - 1)
    ReDim newInks(0 To size * columns - 1)
    ReDim newPapers(0 To size * columns - 1)
    For a = 0 To size * columns - 1
        newChars(a) = 32
        newInks(a) = -1
        newPapers(a) = -1
    Next a
    If cols > 0 Then
        ' Fewer lines than the cursor needs: the top ones scroll away.
        shift = curY - lines + 1
        If shift < 0 Then shift = 0
        saved = saved + shift
        If saved > History Then saved = History
        keep = columns
        If cols < keep Then keep = cols
        For r = -saved To lines - 1
            If r + shift < rows Then
                a = Cell(r + shift)
                b = ((r + size) Mod size) * columns
                For c = 0 To keep - 1
                    newChars(b + c) = chars(a + c)
                    newInks(b + c) = inks(a + c)
                    newPapers(b + c) = papers(a + c)
                Next c
            End If
        Next r
        curY = curY - shift
        If curX >= columns Then curX = columns - 1
    End If
    chars = newChars
    inks = newInks
    papers = newPapers
    cols = columns
    rows = lines
    total = size
    top = 0
    back = 0
    regionTop = 0
    regionEnd = rows - 1
    wrapNext = False
    ReDim stale(0 To rows - 1)
    AllStale
    Unmark
    If process <> 0 Then
        pending = pending & "r " & cols & " " & rows & vbLf
        SendPending
    End If
End Sub

Private Sub ScrollUp(ByVal first As Long, ByVal last As Long, ByVal count As Long)
    Dim i As Long, r As Long
    If count > last - first + 1 Then count = last - first + 1
    If first = 0 And last = rows - 1 And Not otherOpen Then
        For i = 1 To count
            top = (top + 1) Mod total
            If saved < History Then saved = saved + 1
            If back > 0 And back < saved Then back = back + 1
            Wipe rows - 1, 0, cols - 1
        Next i
        AllStale
        Exit Sub
    End If
    For r = first To last - count
        CopyRow r + count, r
    Next r
    For r = last - count + 1 To last
        Wipe r, 0, cols - 1
    Next r
End Sub

Private Sub ScrollDown(ByVal first As Long, ByVal last As Long, ByVal count As Long)
    Dim r As Long
    If count > last - first + 1 Then count = last - first + 1
    For r = last To first + count Step -1
        CopyRow r - count, r
    Next r
    For r = first To first + count - 1
        Wipe r, 0, cols - 1
    Next r
End Sub

Private Sub NewLine()
    If curY = regionEnd Then
        ScrollUp regionTop, regionEnd, 1
    ElseIf curY < rows - 1 Then
        curY = curY + 1
    End If
End Sub

' ---- What the shell writes

' Plain characters that fit in the line, the most of what shells write, at
' once. The place of the first byte that is something else.
Private Function TakeText(buffer() As Byte, ByVal i As Long, ByVal last As Long) As Long
    Dim at As Long, room As Long, value As Long
    If mode = 0 And more = 0 And Not wrapNext And Not inverse Then
        at = Cell(curY) + curX
        room = at + cols - 1 - curX
        Do While i < last And at < room
            value = buffer(i)
            If value < 32 Or value > 126 Then Exit Do
            chars(at) = value
            inks(at) = ink1
            papers(at) = paper1
            at = at + 1
            i = i + 1
        Loop
        curX = at - Cell(curY)
        stale(curY) = True
    End If
    TakeText = i
End Function

Private Sub TakeByte(ByVal value As Long)
    If mode <> 0 Then
        TakeControl value
        Exit Sub
    End If
    If more > 0 Then
        If (value And &HC0) = &H80 Then
            code = code * 64 + (value And 63)
            more = more - 1
            If more = 0 Then PutCharacter code
            Exit Sub
        End If
        more = 0
    End If
    If value >= &HF0 Then
        code = value And 7: more = 3
    ElseIf value >= &HE0 Then
        code = value And 15: more = 2
    ElseIf value >= &HC0 Then
        code = value And 31: more = 1
    ElseIf value >= 32 And value < 127 Then
        PutCharacter value
    Else
        Select Case value
        Case 8
            If curX > 0 Then curX = curX - 1
            wrapNext = False
        Case 9
            curX = (curX \ 8 + 1) * 8
            If curX >= cols Then curX = cols - 1
        Case 10, 11, 12
            NewLine
            wrapNext = False
        Case 13
            curX = 0
            wrapNext = False
        Case 27
            mode = 1
            sequence = ""
        End Select
    End If
End Sub

Private Function IsWide(ByVal value As Long) As Boolean
    If value < &H1100& Then Exit Function
    IsWide = value <= &H115F& Or (value >= &H2E80& And value <= &HA4CF&) Or _
        (value >= &HAC00& And value <= &HD7A3&) Or (value >= &HF900& And value <= &HFAFF&) Or _
        (value >= &HFE30& And value <= &HFE6F&) Or (value >= &HFF00& And value <= &HFF60&) Or _
        value >= &H1F300
End Function

Private Sub PutCharacter(ByVal value As Long)
    Dim at As Long, front As Long, behind As Long, wide As Boolean
    wide = IsWide(value)
    If wrapNext Or (wide And curX = cols - 1) Then
        curX = 0
        NewLine
        wrapNext = False
    End If
    If value > 65535 Then value = &HFFFD&
    If value > 32767 Then value = value - 65536
    front = ink1: behind = paper1
    If inverse Then
        front = IIf(paper1 = -1, Paper, paper1)
        behind = IIf(ink1 = -1, Ink, ink1)
    End If
    at = Cell(curY) + curX
    chars(at) = value
    inks(at) = front
    papers(at) = behind
    If wide And curX < cols - 1 Then
        curX = curX + 1
        chars(at + 1) = 0
        inks(at + 1) = front
        papers(at + 1) = behind
    End If
    stale(curY) = True
    If curX = cols - 1 Then
        wrapNext = True
    Else
        curX = curX + 1
    End If
End Sub

Private Sub TakeControl(ByVal value As Long)
    Select Case mode
    Case 1
        mode = 0
        Select Case Chr$(value)
        Case "[": mode = 2: sequence = ""
        Case "]", "P", "^", "_", "X": mode = 3: sequence = ""
        Case "(", ")", "*", "+", "#", "%": mode = 4
        Case "7": keepX = curX: keepY = curY
        Case "8": MoveTo keepX, keepY
        Case "D": NewLine
        Case "E": curX = 0: NewLine
        Case "M"
            If curY = regionTop Then
                ScrollDown regionTop, regionEnd, 1
            ElseIf curY > 0 Then
                curY = curY - 1
            End If
        Case "c": ResetScreen
        End Select
    Case 2
        If value >= 64 And value <= 126 Then
            mode = 0
            Control Chr$(value)
        ElseIf value = 27 Then
            mode = 1
        ElseIf value >= 32 Then
            If Len(sequence) < 200 Then sequence = sequence & Chr$(value)
        End If
    Case 3
        ' A title or another string: up to BEL or Esc \.
        If value = 7 Then mode = 0
        If value = 27 Then mode = 4
    Case 4
        mode = 0
    End Select
End Sub

Private Sub ResetScreen()
    Dim r As Long
    ink1 = -1: paper1 = -1: inverse = False: bright = False
    regionTop = 0: regionEnd = rows - 1
    showCursor = True
    For r = 0 To rows - 1
        Wipe r, 0, cols - 1
    Next r
    MoveTo 0, 0
End Sub

Private Sub MoveTo(ByVal x As Long, ByVal y As Long)
    If x < 0 Then x = 0
    If y < 0 Then y = 0
    If x > cols - 1 Then x = cols - 1
    If y > rows - 1 Then y = rows - 1
    curX = x
    curY = y
    wrapNext = False
End Sub

Private Function Number(ByVal text As String, ByVal fallback As Long) As Long
    Number = fallback
    If Len(text) = 0 Or Len(text) > 6 Then Exit Function
    If text Like "*[!0-9]*" Then Exit Function
    Number = CLng(text)
End Function

' One control sequence (Esc [ `sequence` `final`).
Private Sub Control(ByVal final As String)
    Dim parts() As String, a As Long, b As Long, n As Long, i As Long, at As Long
    If Left$(sequence, 1) = "?" Then
        If final = "h" Or final = "l" Then
            parts = Split(Mid$(sequence, 2), ";")
            For i = 0 To UBound(parts)
                SetPrivateMode Number(parts(i), 0), final = "h"
            Next i
        End If
        Exit Sub
    End If
    If Left$(sequence, 1) Like "[<=>]" Or Right$(sequence, 1) Like "[ !$'""]" Then Exit Sub
    parts = Split(Replace(sequence, ":", ";") & ";;", ";")
    a = Number(parts(0), 0)
    b = Number(parts(1), 0)
    n = a
    If n < 1 Then n = 1
    Select Case final
    Case "A": MoveTo curX, curY - n
    Case "B", "e": MoveTo curX, curY + n
    Case "C", "a": MoveTo curX + n, curY
    Case "D": MoveTo curX - n, curY
    Case "E": MoveTo 0, curY + n
    Case "F": MoveTo 0, curY - n
    Case "G", "`": MoveTo n - 1, curY
    Case "d": MoveTo curX, n - 1
    Case "H", "f": MoveTo IIf(b < 1, 1, b) - 1, n - 1
    Case "J"
        If a = 0 Then
            Wipe curY, curX, cols - 1
            For i = curY + 1 To rows - 1: Wipe i, 0, cols - 1: Next i
        ElseIf a = 1 Then
            For i = 0 To curY - 1: Wipe i, 0, cols - 1: Next i
            Wipe curY, 0, curX
        ElseIf a = 2 Then
            For i = 0 To rows - 1: Wipe i, 0, cols - 1: Next i
        ElseIf a = 3 Then
            saved = 0
            back = 0
        End If
    Case "K"
        If a = 0 Then
            Wipe curY, curX, cols - 1
        ElseIf a = 1 Then
            Wipe curY, 0, curX
        Else
            Wipe curY, 0, cols - 1
        End If
    Case "X": Wipe curY, curX, curX + n - 1
    Case "P", "@"
        at = Cell(curY)
        If n > cols - curX Then n = cols - curX
        If final = "P" Then
            For i = curX To cols - 1 - n: CopyCell at + i + n, at + i: Next i
            Wipe curY, cols - n, cols - 1
        Else
            For i = cols - 1 To curX + n Step -1: CopyCell at + i - n, at + i: Next i
            Wipe curY, curX, curX + n - 1
        End If
    Case "L"
        If curY >= regionTop And curY <= regionEnd Then ScrollDown curY, regionEnd, n
    Case "M"
        If curY >= regionTop And curY <= regionEnd Then ScrollUpKept curY, regionEnd, n
    Case "S": ScrollUp regionTop, regionEnd, n
    Case "T": ScrollDown regionTop, regionEnd, n
    Case "r"
        regionTop = n - 1
        regionEnd = IIf(b < 1 Or b > rows, rows, b) - 1
        If regionTop >= regionEnd Then regionTop = 0: regionEnd = rows - 1
        MoveTo 0, 0
    Case "s": keepX = curX: keepY = curY
    Case "u": MoveTo keepX, keepY
    Case "n"
        If a = 6 Then SendText Chr$(27) & "[" & (curY + 1) & ";" & (curX + 1) & "R"
        If a = 5 Then SendText Chr$(27) & "[0n"
    Case "c": SendText Chr$(27) & "[?1;2c"
    Case "m": Colors parts
    End Select
End Sub

' Deleting lines keeps them out of the history, unlike scrolling.
Private Sub ScrollUpKept(ByVal first As Long, ByVal last As Long, ByVal count As Long)
    Dim r As Long
    If count > last - first + 1 Then count = last - first + 1
    For r = first To last - count
        CopyRow r + count, r
    Next r
    For r = last - count + 1 To last
        Wipe r, 0, cols - 1
    Next r
End Sub

Private Sub CopyCell(ByVal from As Long, ByVal target As Long)
    chars(target) = chars(from)
    inks(target) = inks(from)
    papers(target) = papers(from)
End Sub

Private Sub SetPrivateMode(ByVal number As Long, ByVal value As Boolean)
    Dim i As Long, r As Long, a As Long, c As Long
    Select Case number
    Case 1: keysForApp = value
    Case 25
        showCursor = value
        stale(curY) = True
    Case 2004: pasteMarks = value
    Case 47, 1047, 1049
        If value = otherOpen Then Exit Sub
        If value Then
            ReDim otherChars(0 To rows * cols - 1)
            ReDim otherInks(0 To rows * cols - 1)
            ReDim otherPapers(0 To rows * cols - 1)
            otherCols = cols
            otherRows = rows
            keepX = curX: keepY = curY
        End If
        For r = 0 To rows - 1
            If value Then
                a = Cell(r)
                For c = 0 To cols - 1
                    i = r * cols + c
                    otherChars(i) = chars(a + c)
                    otherInks(i) = inks(a + c)
                    otherPapers(i) = papers(a + c)
                Next c
            End If
            Wipe r, 0, cols - 1
            If Not value And r < otherRows Then
                a = Cell(r)
                For c = 0 To cols - 1
                    If c < otherCols Then
                        i = r * otherCols + c
                        chars(a + c) = otherChars(i)
                        inks(a + c) = otherInks(i)
                        papers(a + c) = otherPapers(i)
                    End If
                Next c
            End If
        Next r
        otherOpen = value
        If Not value Then MoveTo keepX, keepY
    End Select
End Sub

' The 256 colors of a terminal: 16 named ones, a cube of 6 and 24 grays.
Private Function TableColor(ByVal index As Long) As Long
    Dim r As Long, g As Long, b As Long
    If index < 0 Or index > 255 Then index = 7
    If index < 16 Then
        TableColor = Choose(index + 1, &HC0C0C, &H1F0FC5, &HEA113, &H9CC1&, _
            &HDA3700, &H981788, &HDD963A, &HCCCCCC, &H767676, &H5648E7, _
            &HCC616, &HA5F1F9, &HFF783B, &H9E00B4, &HD6D661, &HF2F2F2)
    ElseIf index < 232 Then
        index = index - 16
        r = index \ 36: g = (index \ 6) Mod 6: b = index Mod 6
        If r > 0 Then r = 55 + r * 40
        If g > 0 Then g = 55 + g * 40
        If b > 0 Then b = 55 + b * 40
        TableColor = RGB(r, g, b)
    Else
        r = 8 + (index - 232) * 10
        TableColor = RGB(r, r, r)
    End If
End Function

Private Sub Colors(parts() As String)
    Dim i As Long, n As Long, color As Long, last As Long
    ' (`parts` has two empty ones more than the sequence.)
    last = UBound(parts) - 2
    Do While i <= last
        n = Number(parts(i), 0)
        Select Case n
        Case 0
            ink1 = -1: paper1 = -1: bright = False: inverse = False
        Case 1: bright = True
        Case 22: bright = False
        Case 7: inverse = True
        Case 27: inverse = False
        Case 30 To 37: ink1 = TableColor(n - 30 + IIf(bright, 8, 0))
        Case 90 To 97: ink1 = TableColor(n - 82)
        Case 40 To 47: paper1 = TableColor(n - 40)
        Case 100 To 107: paper1 = TableColor(n - 92)
        Case 39: ink1 = -1
        Case 49: paper1 = -1
        Case 38, 48
            color = -2
            If i + 2 <= last And Number(parts(i + 1), 0) = 5 Then
                color = TableColor(Number(parts(i + 2), 7))
                i = i + 2
            ElseIf i + 4 <= last And Number(parts(i + 1), 0) = 2 Then
                color = RGB(Number(parts(i + 2), 0) And 255, _
                    Number(parts(i + 3), 0) And 255, Number(parts(i + 4), 0) And 255)
                i = i + 4
            End If
            If color <> -2 Then
                If n = 38 Then ink1 = color Else paper1 = color
            End If
        End Select
        i = i + 1
    Loop
End Sub

' ---- Showing it

Public Sub AttachTo(ByVal surface As Object)
    Set panel = surface
    AllStale
    FitTo
    Paint
End Sub

Public Sub Detach()
    Set panel = Nothing
    focused = False
    If font <> 0 Then Call DeleteObject(font)
    font = 0
End Sub

' Measures the font and gives the shell as many cells as the panel holds.
Public Sub FitTo()
    Dim size As TextSize, before As Long, hdc As Long
    If panel Is Nothing Then Exit Sub
    hdc = panel.hDC
    If hdc = 0 Then Exit Sub
    If font = 0 Then
        font = EditorFont("Consolas", CLng(180 / Screen.TwipsPerPixelY), 5)
        before = SelectObject(hdc, font)
        Call GetTextExtentPoint32(hdc, "0", 1, size)
        Call SelectObject(hdc, before)
        cellW = size.X
        cellH = size.Y
    End If
    If cellW < 1 Or cellH < 1 Then Exit Sub
    If panel.ScaleWidth < cellW * 10 Or panel.ScaleHeight < cellH * 2 Then Exit Sub
    Resize panel.ScaleWidth \ cellW, panel.ScaleHeight \ cellH
End Sub

Public Sub SetFocus(ByVal value As Boolean)
    If focused = value Or ended Then Exit Sub
    focused = value
    stale(curY) = True
    Paint
End Sub

Public Sub ScrollBack(ByVal value As Long)
    If value < 0 Then value = 0
    If value > saved Then value = saved
    If value = back Then Exit Sub
    back = value
    Unmark
    AllStale
    Paint
End Sub

Public Sub Repaint()
    AllStale
    Paint
End Sub

' Draws the rows that changed, each in runs of one color. The row of the
' cursor always counts as changed.
Private Sub Paint()
    Dim r As Long, c As Long, a As Long, from As Long, n As Long, hdc As Long
    Dim before As Long, area As TextArea, text() As Integer, steps() As Long
    Dim front As Long, behind As Long, nextFront As Long, nextBehind As Long
    Dim marked As Boolean
    Static cursorRow As Long
    If panel Is Nothing Or font = 0 Then Exit Sub
    hdc = panel.hDC
    If hdc = 0 Then Exit Sub
    If cursorRow < rows Then stale(cursorRow) = True
    stale(curY) = True
    cursorRow = curY
    before = SelectObject(hdc, font)
    ReDim text(0 To cols)
    ReDim steps(0 To cols)
    For c = 0 To cols
        steps(c) = cellW
    Next c
    For r = 0 To rows - 1
        If everyRow Or stale(r) Or back > 0 Then
            stale(r) = False
            a = Cell(r - back)
            from = 0
            n = 0
            For c = 0 To cols
                If c < cols Then
                    nextFront = inks(a + c)
                    nextBehind = papers(a + c)
                    If nextFront = -1 Then nextFront = Ink
                    If nextBehind = -1 Then nextBehind = Paper
                    marked = IsMarked(r * cols + c)
                    If marked Or (showCursor And focused And back = 0 And _
                                  r = curY And c = curX) Then
                        nextFront = Paper
                        nextBehind = IIf(marked, &HE0B080, Ink)
                    End If
                End If
                If c = cols Or (c > from And _
                                (nextFront <> front Or nextBehind <> behind)) Then
                    area.Left = from * cellW
                    area.Top = r * cellH
                    area.Right = c * cellW
                    If c = cols Then area.Right = panel.ScaleWidth
                    area.Bottom = area.Top + cellH
                    If r = rows - 1 Then area.Bottom = panel.ScaleHeight
                    Call SetTextColor(hdc, front)
                    Call SetBkColor(hdc, behind)
                    Call ExtTextOutW(hdc, area.Left, area.Top, 6, area, text(0), n, steps(0))
                    from = c
                    n = 0
                End If
                If c < cols Then
                    front = nextFront
                    behind = nextBehind
                    ' (0 is the right half of a wide character.)
                    text(n) = IIf(chars(a + c) = 0, 32, chars(a + c))
                    n = n + 1
                End If
            Next c
        End If
    Next r
    everyRow = False
    Call SelectObject(hdc, before)
End Sub

' ---- Keys, the clipboard and the mouse

' Sends text (each character a UTF-16 unit) to the shell as UTF-8.
Public Sub SendText(ByVal text As String)
    Dim i As Long, value As Long, hexed As String, rowText As String
    If ended Then Exit Sub
    For i = 1 To Len(text)
        value = AscW(Mid$(text, i, 1)) And &HFFFF&
        If value < 128 Then
            hexed = Pair(value)
        ElseIf value < 2048 Then
            hexed = Pair(192 + value \ 64) & Pair(128 + (value And 63))
        Else
            hexed = Pair(224 + value \ 4096) & Pair(128 + ((value \ 64) And 63)) & _
                    Pair(128 + (value And 63))
        End If
        rowText = rowText & hexed
        If Len(rowText) > 2000 Then
            pending = pending & "i " & rowText & vbLf
            rowText = ""
        End If
    Next i
    If Len(rowText) > 0 Then pending = pending & "i " & rowText & vbLf
    SendPending
End Sub

Private Function Pair(ByVal value As Long) As String
    Pair = Right$("0" & Hex$(value), 2)
End Function

Private Sub SendPending()
    Dim written As Long, part As String
    Do While Len(pending) > 0 And keyPipe <> 0
        part = Left$(pending, 4096)
        written = 0
        If WriteFile(keyPipe, part, Len(part), written, 0) = 0 Then Exit Sub
        If written <= 0 Then Exit Sub
        pending = Mid$(pending, written + 1)
    Loop
End Sub

' Keys without a character. True when the key was used.
Public Function KeyDown(ByVal key As Integer, ByVal shift As Integer) As Boolean
    Dim text As String, lead As String
    KeyDown = True
    If shift = 1 And (key = 33 Or key = 34) Then
        ScrollBack back + IIf(key = 33, rows - 1, 1 - rows)
        Exit Function
    End If
    lead = Chr$(27) & IIf(keysForApp And shift = 0, "O", "[")
    Select Case key
    Case 38: text = "A"
    Case 40: text = "B"
    Case 39: text = "C"
    Case 37: text = "D"
    Case 36: text = "H"
    Case 35: text = "F"
    Case 33, 34, 45, 46
        text = Chr$(27) & "[" & Choose(key - 32, "5", "6", "", "", "", "", "", "", _
                                       "", "", "", "", "2", "3")
        If shift > 0 Then text = text & ";" & (shift + 1)
        text = text & "~"
        lead = ""
    Case Else
        KeyDown = False
        Exit Function
    End Select
    If Len(lead) > 0 And shift > 0 Then
        ' Terminals count Shift, Alt and Ctrl; VB counts Shift, Ctrl and Alt.
        shift = 1 + (shift And 1) + IIf((shift And 4) <> 0, 2, 0) + _
                IIf((shift And 2) <> 0, 4, 0)
        text = "1;" & shift & text
    End If
    ScrollBack 0
    SendText lead & text
End Function

Public Sub KeyPress(ByVal key As Integer)
    If key = 3 And Len(Marked()) > 0 Then
        CopyMarked
        Exit Sub
    ElseIf key = 22 Then
        Paste
        Exit Sub
    End If
    ScrollBack 0
    Unmark
    If key = 8 Then key = 127
    SendText ChrW$(key)
End Sub

Public Sub Paste()
    Dim text As String
    On Error Resume Next
    text = Clipboard.GetText
    On Error GoTo 0
    text = Replace(Replace(text, vbCrLf, vbCr), vbLf, vbCr)
    If Len(text) = 0 Then Exit Sub
    If pasteMarks Then text = Chr$(27) & "[200~" & text & Chr$(27) & "[201~"
    SendText text
End Sub

Public Sub CopyMarked()
    Dim text As String
    text = Marked()
    If Len(text) = 0 Then Exit Sub
    On Error Resume Next
    Clipboard.Clear
    Clipboard.SetText text
    On Error GoTo 0
    Unmark
    Paint
End Sub

Private Function IsMarked(ByVal at As Long) As Boolean
    If markFrom = markTo Then Exit Function
    If markFrom < markTo Then
        IsMarked = at >= markFrom And at < markTo
    Else
        IsMarked = at >= markTo And at < markFrom
    End If
End Function

Private Sub Unmark()
    If markFrom <> markTo Then AllStale
    markFrom = 0
    markTo = 0
End Sub

Private Function Marked() As String
    Dim r As Long, c As Long, a As Long, rowText As String, some As Boolean
    If markFrom = markTo Then Exit Function
    For r = 0 To rows - 1
        rowText = ""
        some = False
        a = Cell(r - back)
        For c = 0 To cols - 1
            If IsMarked(r * cols + c) Then
                some = True
                If chars(a + c) <> 0 Then rowText = rowText & ChrW$(chars(a + c))
            End If
        Next c
        If some Then
            If Len(Marked) > 0 Then Marked = Marked & vbCrLf
            Marked = Marked & RTrim$(rowText)
        End If
    Next r
End Function

' The character before the cursor (without the blanks between), such as the
' end of a prompt: "" when the row of the cursor is blank up to there.
Public Function BeforeCursor() As String
    Dim c As Long, a As Long
    a = Cell(curY)
    For c = curX - 1 To 0 Step -1
        If chars(a + c) <> 32 And chars(a + c) <> 0 Then
            BeforeCursor = ChrW$(chars(a + c))
            Exit Function
        End If
    Next c
End Function

' The text in view, a line per row, for the tests and for screen readers.
Public Function ScreenText() As String
    Dim r As Long, c As Long, a As Long, rowText As String
    For r = 0 To rows - 1
        rowText = ""
        a = Cell(r - back)
        For c = 0 To cols - 1
            If chars(a + c) <> 0 Then rowText = rowText & ChrW$(chars(a + c))
        Next c
        ScreenText = ScreenText & RTrim$(rowText) & vbCrLf
    Next r
End Function

Private Function CellAt(ByVal x As Long, ByVal y As Long) As Long
    If cellW < 1 Or cellH < 1 Then Exit Function
    x = (x + cellW \ 2) \ cellW
    y = y \ cellH
    If x < 0 Then x = 0
    If x > cols Then x = cols
    If y < 0 Then y = 0
    If y > rows - 1 Then y = rows - 1
    CellAt = y * cols + x
End Function

' The left button selects; the right one copies the selection, or pastes
' when there is none, as in a Windows console.
Public Sub MouseDown(ByVal button As Integer, ByVal x As Long, ByVal y As Long)
    If button = 1 Then
        Unmark
        markFrom = CellAt(x, y)
        markTo = markFrom
        marking = True
        Paint
    ElseIf button = 2 Then
        If markFrom <> markTo Then CopyMarked Else Paste
    End If
End Sub

Public Sub MouseMove(ByVal button As Integer, ByVal x As Long, ByVal y As Long)
    If Not marking Then Exit Sub
    If button <> 1 Then marking = False: Exit Sub
    If CellAt(x, y) = markTo Then Exit Sub
    markTo = CellAt(x, y)
    AllStale
    Paint
End Sub

Public Sub MouseUp()
    marking = False
End Sub

Private Sub Class_Terminate()
    If Not ended Then Shutdown
End Sub
