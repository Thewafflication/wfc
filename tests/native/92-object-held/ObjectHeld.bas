Attribute VB_Name = "ObjectHeld"
' Objects of compiled classes that lose their variable while a call uses them.
Option Explicit
Public G As Node

Public Sub Churn()
    Dim i As Long, n(20) As Node
    For i = 0 To 20
        Set n(i) = New Node
    Next i
End Sub

Function Drop() As String
    Set G = Nothing
    Churn
    Drop = "x"
End Function

Sub Fresh(ByVal text As String)
    Set G = New Node
    G.Tag = text
End Sub

Sub Take(ByVal n As Node, ByVal text As String)
    Print "take "; n.Tag; text
End Sub

Sub Replace(ByRef o As Object)
    Set G = Nothing
    Churn
    Set o = CreateObject("Scripting.Dictionary")
    Print TypeName(o)
End Sub

Sub Extend(ByRef text As String)
    Set G = Nothing
    Churn
    text = text & "!"
    Print text
End Sub

Sub FailHandled()
    Dim n As Node
    Set n = New Node
    n.Tag = "handled"
    On Error GoTo Failed
    n.Fail n
    Exit Sub
Failed:
    Print "error"; Err.Number
    Set n = Nothing
    Print "after"
End Sub

Sub Main()
    Dim late As Object
    Fresh "one"
    G.DropSelf
    Fresh "two"
    Take G, Drop()
    Fresh "three"
    G.Show Drop()
    Fresh "four"
    G.Tag = ""
    Replace G.Item
    Fresh "five"
    G.Note = "note"
    Extend G.Note
    Fresh "seven"
    Set late = G
    Set G = Nothing
    late.Show "late"
    Set late = Nothing
    ' A call that fails lets go of its object at once.
    Fresh "eight"
    On Error Resume Next
    G.Fail G
    Print "error"; Err.Number
    Set G = Nothing
    Print "gone"
    Fresh "nine"
    Set late = G
    Set G = Nothing
    late.Fail late
    Set late = Nothing
    Print "late gone"
    On Error GoTo 0
    FailHandled
    Print "end"
End Sub
