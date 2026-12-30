Attribute VB_Name = "Main"
Option Explicit

Public Sub Main()
    Load Places
    Places.Check
    Unload Places
End Sub

Public Sub Say(ByVal s As String)
    Print s
End Sub
