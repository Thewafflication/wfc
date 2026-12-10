Attribute VB_Name = "Terminating"
' The last reference to an object can be one a running statement holds: its
' Class_Terminate runs when that statement ends.
Option Explicit
Public G As Node

Function Make(ByVal text As String) As Node
    Set Make = New Node
    Make.Tag = text
End Function

Sub Take(ByVal n As Node)
    Print "take "; n.Tag
End Sub

Sub TakeAndDrop(ByVal n As Node)
    Set G = Nothing
    Print "dropped "; n.Tag
End Sub

Sub LetGo(ByRef n As Node)
    Set n = Nothing
End Sub

Sub Refill(ByRef text As String)
    Set G = Nothing
    text = "written back"
End Sub

Sub Main()
    Dim n As Node, late As Object, i As Long
    Print "1"
    Set G = Make("self")
    G.DropSelf
    Print "2"
    Set G = Make("get")
    Print G.Size
    Print "3"
    Set G = Make("let")
    G.Size = 7
    Print "4"
    Set G = Make("late")
    Set late = G
    Set G = Nothing
    late.Show "x"
    Set late = Nothing
    Print "5"
    Print Make("result").Size
    Print "6"
    Take Make("argument")
    Print "7"
    Set G = Make("global")
    TakeAndDrop G
    Print "8"
    Set G = Make("parent")
    Set G.Child = Make("child")
    G.Child.Show "z"
    G.DropSelf
    Print "9"
    Set G = Make("condition")
    If G.Size > 0 Then
        Print "inside"
    End If
    Print "10"
    Set n = Make("kept")
    If n.Myself.Tag = "kept" Then
        Set n = Nothing
        Print "after kept"
    End If
    Print "11"
    Set G = Make("byref")
    LetGo G
    Print "field"
    Set G = Make("field")
    Refill G.Tag
    Print "12"
    With Make("with")
        .Show "w"
    End With
    Print "13"
    For i = 1 To 2
        Set G = Make("loop" & i)
        G.DropSelf
    Next i
    Print "14"
    On Error Resume Next
    Set G = Make("failing")
    G.Fail
    Print "error"; Err.Number
    Print "end"
End Sub
