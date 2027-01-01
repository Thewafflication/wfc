Attribute VB_Name = "TempsMain"
' An error that leaves a statement releases the objects the statement made, in
' the order they were made and before the handler or the next statement runs.
' Measured with VB6 (the same program, writing to a file).
Option Explicit

Public Sub Say(ByVal Text As String)
    Print Text
End Sub

Public Function Made(ByVal Name As String) As Inner
    Set Made = New Inner
    Made.Name = Name
End Function

Private Sub TakeAny(ByRef One As Variant, ByVal Number As Long)
    If Number <> 0 Then Err.Raise Number
End Sub

Private Sub TakeRest(ParamArray Rest() As Variant)
    Err.Raise 1002
End Sub

Private Function Join2(ByVal A As String, ByVal B As Long) As String
    Join2 = A & B
End Function

Private Sub Note(ByVal Title As String)
    Say Title & ": " & Err.Number
    Err.Clear
End Sub

Private Sub Statements()
    Dim o As New Outer
    Dim v As Variant
    Dim w As Object
    Dim n As Long
    Dim z As Long
    Dim k As Integer
    Dim s As String
    Set w = o
    On Error Resume Next
    o.Part.Level = -1
    Note "let"
    w.Part.Level = -1
    Note "late let"
    w.Part.Nope = 1
    Note "late 438"
    o.Held("v").Level = -1
    Note "variant let"
    o.Held("v").Nope
    Note "variant 438"
    n = o.Part.Child("a").Child("b").Fail(1000)
    Note "chain"
    n = w.Part.Child("a").Child("b").Fail(1000)
    Note "late chain"
    Set v = o.Part.Broken
    Note "half made"
    n = o.Part.Count(5) \ z
    Note "division"
    k = o.Part.Count(30000) + o.Part.Count(30000)
    Note "overflow"
    k = 30000
    k = k + CInt(o.Part.Count(30000))
    Note "integer overflow"
    s = o.Part.Text & Mid$(o.Part.Text, z)
    Note "strings"
    s = o.Part.Text & Join2(o.Part.Text, o.Part.Fail(1003))
    Note "string arguments"
    v = o.List("x")(7).Name
    Note "array index"
    TakeAny Made("any"), 1005
    Note "by reference"
    TakeRest Made("r1"), Made("r2"), 3
    Note "rest"
    o.Quiet.Level = -1
    Note "quiet"
    If o.Part.Fail(1006) = 1 Then
        Note "if body"
    End If
    Note "if"
    For n = 1 To o.Part.Fail(1007)
        Exit For
    Next
    Note "for"
    Select Case o.Part.Fail(1008)
        Case 1
            Say "case"
    End Select
    Note "select"
    Say "done"
End Sub

Private Sub Blocks()
    Dim o As New Outer
    Dim n As Long
    On Error Resume Next
    Do While o.Part.Fail(1009) = 0
        Note "do body"
        Exit Do
    Loop
    Note "do"
    With o.Part.Child("with")
        .Level = -1
        Note "with"
        .Child("in").Level = -1
        Note "in with"
    End With
    Note "after with"
    For n = 1 To 3
        o.Part.Level = 2 - n
        Note "round " & n
    Next
    Say "done"
End Sub

Private Sub Handler()
    Dim o As New Outer
    Dim tries As Long
    On Error GoTo Trouble
    o.Part.Level = tries - 1
    Say "after let"
    o.Part.Child("c").Level = -1
    Say "after child"
    With o.Part
        .Level = tries - 2
        Say "after with let"
    End With
    Exit Sub
Trouble:
    Say "trouble " & Err.Number
    tries = tries + 1
    If tries = 2 Or tries > 3 Then Resume Next
    Resume
End Sub

Private Sub Leaves(ByVal o As Outer)
    With o.Part
        If .Level = 0 Then Exit Sub
        Say "not here"
    End With
End Sub

Private Sub PassLet(ByVal o As Outer)
    Dim mine As Inner
    Set mine = Made("local")
    o.Part.Level = -1
End Sub

Private Sub PassWith(ByVal o As Outer)
    With o.Part
        .Level = -1
    End With
End Sub

Private Sub PassDivide(ByVal o As Outer, ByVal z As Long)
    Dim n As Long
    n = o.Part.Count(1) \ z
End Sub

Private Sub Outside()
    Dim o As New Outer
    On Error Resume Next
    PassLet o
    Note "pass let"
    PassWith o
    Note "pass with"
    PassDivide o, 0
    Note "pass divide"
    Leaves o
    Note "leaves"
End Sub

Private Sub Lists()
    Dim o As New Outer
    Dim v As Variant
    Dim w As Object
    Dim b As Bad
    Dim n As Long
    Set w = o
    On Error Resume Next
    v = o.List("g")(0).Name
    Note "good index"
    v = o.List("h")(9).Name
    Note "bad index"
    v = w.List("l")(9).Name
    Note "late bad index"
    Set v = w.Part.Broken
    Note "late half"
    Set b = New Bad
    Note "bad new"
    Say "nothing " & (b Is Nothing)
    For n = 1 To 3
        With o.Part
            Do
                .Child("deep").Level = -1
                Note "deep " & n
            Loop While .Child("loop").Count(0) = 1
        End With
    Next
    Note "after for"
    GoSub Inside
    Note "after gosub"
    Exit Sub
Inside:
    o.Part.Level = -1
    Return
End Sub

Private Sub WithLocal(ByVal o As Outer)
    Dim mine As Inner
    Set mine = Made("mine")
    With o.Part
        .Level = -1
    End With
End Sub

Private Sub LateWith(ByVal o As Object)
    With o.Part.Child("late")
        .Level = 1
        .Level = -1
    End With
End Sub

Private Sub Retry(ByVal o As Outer)
    Dim tries As Long
    On Error GoTo Trouble
    With o.Part.Child("t" & tries)
        .Child("u" & tries).Level = tries - 2
        Say "with done"
    End With
    With o.Part.Child("z" & 5 \ (tries - 2))
        Say .Name
    End With
    Exit Sub
Trouble:
    Say "trouble " & Err.Number
    tries = tries + 1
    Resume
End Sub

Private Sub Calls(ByVal o As Outer)
    On Error Resume Next
    WithLocal o
    Note "with local"
    LateWith o
    Note "late with"
    Retry o
    Note "retry"
End Sub

Public Sub Main()
    Say "-- statements"
    Statements
    Say "-- blocks"
    Blocks
    Say "-- handler"
    Handler
    Say "-- outside"
    Outside
    Say "-- lists"
    Lists
    Say "-- calls"
    Calls New Outer
End Sub
