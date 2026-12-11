Attribute VB_Name = "MainMod"
Option Explicit
Private Sub Fail()
    Err.Raise 91
End Sub
Private Sub ResumeNext()
    Ev "in " & Err.Number
    On Error Resume Next
    Ev "after On Error Resume Next " & Err.Number
End Sub
Private Sub Handler()
    On Error GoTo h
    Ev "after On Error GoTo label " & Err.Number
    Exit Sub
h:
End Sub
Private Sub Zero()
    On Error GoTo 0
    Ev "after On Error GoTo 0 " & Err.Number
End Sub
Private Sub Plain()
    Ev "plain " & Err.Number
End Sub
Private Sub PlainExit()
    Exit Sub
End Sub
Private Function Func() As Long
    Func = Err.Number
End Function
Private Sub Inner()
    On Error Resume Next
    Fail
    Ev "inner " & Err.Number
End Sub
Private Sub Handled()
    On Error GoTo h
    Fail
    Exit Sub
h:
    Ev "handler " & Err.Number
End Sub
Private Sub Resumed()
    On Error GoTo h
    Fail
    Ev "resumed " & Err.Number
    Exit Sub
h:
    Resume Next
End Sub
Sub Main()
    On Error Resume Next
    Call Fail: ResumeNext: Ev "back " & Err.Number
    Call Fail: Handler: Ev "back " & Err.Number
    Call Fail: Zero: Ev "back " & Err.Number
    Call Fail: Plain: Ev "back " & Err.Number
    Call Fail: PlainExit: Ev "back " & Err.Number
    Call Fail: Ev "function " & Func(): Ev "back " & Err.Number
    Err.Clear: Inner: Ev "back " & Err.Number
    Err.Clear: Handled: Ev "back " & Err.Number
    Err.Clear: Resumed: Ev "back " & Err.Number
    Fail
    On Error Resume Next
    Ev "here " & Err.Number
    Fail
    On Error GoTo 0
    Ev "zero " & Err.Number
End Sub
