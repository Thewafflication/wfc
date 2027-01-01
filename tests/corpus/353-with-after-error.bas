Attribute VB_Name = "WithsMain"
' An error in the expression of a With enters the block all the same when the
' program goes on with the next statement. The block has no object then, so its
' members raise error 91 (424 when the value is not an object).
' Measured with VB6 (the same program, writing to a file).
Option Explicit

Private Type Box
    Title As String
    Item As Inner
    Count As Long
End Type

Private Boxes() As Box

Public Sub Say(ByVal Text As String)
    Print Text
End Sub

Public Function Made(ByVal Name As String) As Inner
    Set Made = New Inner
    Made.Name = Name
End Function

Private Sub Note(ByVal Title As String)
    Say Title & ": " & Err.Number
    Err.Clear
End Sub

Private Function BadBox(ByVal N As Long) As Box
    BadBox.Title = "bad"
    BadBox.Count = 7
    If N <> 0 Then Err.Raise N
End Function

Private Function Pick(ByVal N As Long) As Long
    If N > 5 Then Err.Raise 1005
    Pick = N
End Function

Private Sub Typed()
    Dim o As New Outer, i As Inner, n As Long
    On Error Resume Next
    Say "typed"
    With o.Part.Broken
        Note "  in"
        .Level = 3
        Note "  let"
        Say "  value " & .Level
        Note "  say"
        n = .Count(4)
        Note "  call"
        Say "  last"
    End With
    Note "after"
    Say "nothing"
    With i
        Note "  in"
        n = .Level
        Note "  get"
    End With
    Note "after"
End Sub

Private Sub Late()
    Dim v As Variant, w As Object, n As Long, c As Collection
    On Error Resume Next
    Set v = Made("late")
    Set w = v
    Say "late variant"
    With v.Broken
        Note "  in"
        .Level = 3
        Note "  let"
        n = .Count(4)
        Note "  call"
    End With
    Note "after"
    Say "late object"
    With w.Nope
        Note "  in"
        .Level = 3
        Note "  let"
        n = .Count(4)
        Note "  call"
    End With
    Note "after"
    Say "collection"
    Set c = New Collection
    With c("none")
        Note "  in"
        n = .Count(4)
        Note "  call"
    End With
    Note "after"
    Say "not an object"
    v = 5
    With v
        Note "  in"
        n = .Count(4)
        Note "  call"
    End With
    Note "after"
    Say "text"
    v = "x"
    With v
        Note "  in"
        .Level = 3
        Note "  let"
        Set .Level = Nothing
        Note "  set"
        .Quiet = True
        Note "  let"
        If n = 0 Then Exit Sub
        .Level = 3
    End With
End Sub

Private Sub Nested()
    Dim o As New Outer, n As Long
    On Error Resume Next
    Say "nested"
    With Made("outside")
        Note " in"
        With .Broken
            Note "  in"
            n = .Count(4)
            Note "  call"
            Say "  name " & .Name
            Note "  name"
        End With
        Note " after"
        Say " name " & .Name
        With .Child("x")
            Say "  name " & .Name
        End With
    End With
    Note "after"
End Sub

Private Sub Looped()
    Dim i As Long, n As Long, k As Long
    On Error Resume Next
    Say "loop"
    For i = 1 To 3
        k = i
        If i = 2 Then k = 9
        With Made("round" & i).Child(CStr(Pick(k)))
            Note " in " & i
            n = 0
            n = .Count(i)
            Note " count " & n
            Say " name " & .Name
            Note " name"
        End With
        Note " after " & i
    Next i
    Note "end"
End Sub

Private Sub Handler()
    Dim n As Long, o As New Outer
    On Error GoTo Failed
    Say "handler, Resume Next"
    With o.Part.Broken
        Say " in"
        n = .Count(3)
        Say " more"
    End With
    Say "after"
    Exit Sub
Failed:
    Say " handler " & Err.Number
    Resume Next
End Sub

Private Sub Again()
    Dim n As Long, tries As Long
    On Error GoTo Failed
    Say "handler, Resume"
    tries = 9
    With Made("again").Child(CStr(Pick(tries)))
        Say " in " & .Name
    End With
    Say "after"
    Exit Sub
Failed:
    Say " handler " & Err.Number
    tries = 1
    Resume
End Sub

Private Sub Records()
    Dim b(3) As Box, n As Long, k As Long
    On Error Resume Next
    b(1).Title = "one"
    k = 7
    Say "record element"
    With b(k)
        Note "  in"
        n = .Count
        Note "  get"
        .Count = 4
        Note "  let"
        Say "  title " & .Title
        Note "  title"
    End With
    Note "after"
    Say "record of a call"
    With BadBox(1003)
        Note "  in"
        n = .Count
        Note "  get " & n
        Say "  title " & .Title
        Note "  title"
    End With
    Note "after"
    Say "array without elements"
    With Boxes(1)
        Note "  in"
        n = .Count
        Note "  get"
    End With
    Note "after"
    Say "record in a loop"
    For k = 2 To 4
        b(k).Count = k * 10
        Err.Clear
        With b(k)
            Note "  in " & k
            n = 0
            n = .Count
            Note "  get " & n
        End With
    Next k
    Note "after"
End Sub

Private Sub Leave()
    Dim o As New Outer, k As Long
    On Error Resume Next
    Say "leave"
    For k = 1 To 2
        With o.Part.Broken
            Note " in"
            If k = 1 Then Exit For
        End With
    Next k
    Note "left"
    With o.Part.Broken
        Note " in"
        Exit Sub
    End With
End Sub

Public Sub Main()
    Typed
    Late
    Nested
    Looped
    Handler
    Again
    Records
    Leave
    Say "done"
End Sub
