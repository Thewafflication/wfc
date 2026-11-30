Attribute VB_Name = "Breaks"
Option Explicit

Sub Main()
    Dim i As Integer, sum As Long
    For i = 1 To 5
        sum = sum + Twice(i)
    Next i
    Print "sum"; sum
    Stop
    Debug.Assert sum = 30
    Debug.Assert sum > 100
    Print "guarded"; Guarded()
    Print 10 \ (sum - 30)
End Sub

Function Twice(ByVal n As Integer) As Integer
    Twice = n * 2
End Function

Function Guarded() As Long
    On Error GoTo Failed
    Guarded = CLng("x")
    Exit Function
Failed:
    Guarded = -1
End Function
