Attribute VB_Name = "Module1"
Option Explicit
Public gTrace As String
Public gHeld As Object
Public Sub Main()
    Trace "Main" & App.StartMode
End Sub
Public Sub Trace(s As String)
    gTrace = gTrace & s & ";"
End Sub
