Attribute VB_Name = "Main"
Option Explicit

Sub Main()
    ' Where a built program is, whatever folder it is started from.
    Print "path=" & App.Path
    Print "curdir=" & CurDir$
    Print "exename=" & App.EXEName
End Sub
