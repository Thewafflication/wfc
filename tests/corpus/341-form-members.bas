Attribute VB_Name = "FormMembersMain"
Option Explicit

Public Trace As Boolean

Public Sub Check(ByVal s As String)
    If Err.Number <> 0 Then
        Say s & " error " & Err.Number
        Err.Clear
    End If
End Sub

Sub Main()
    Dim o As Object
    Load Host
    Host.Counts
    Say "outside " & Host.Count & " " & TypeName(Host.Count)
    Set o = Host
    Say "late " & o.Count
    On Error Resume Next
    o.Count = 3
    Check "let"
    On Error GoTo 0
    Host.Changes
    Host.Sizes
    Host.Parents
    Host.Show
    Say "shown"
    Host.ShownSizes
    Unload Host
    Load Frame
    Say "mdi " & Frame.Count & " " & Frame.Controls.Count
    Frame.Counts
    Trace = True
    Load Child
    Trace = False
    Say "mdi " & Frame.Count & " child " & Child.Count
    Child.Test
    Unload Child
    Unload Frame
End Sub
