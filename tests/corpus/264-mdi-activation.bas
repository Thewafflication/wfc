Attribute VB_Name = "Log"
Option Explicit
' MDI activation order (REQ-0110), measured from a VB6-compiled probe.
Public Started As Boolean
Public Trace As String
Public Sub Ev(ByVal s As String)
    Trace = Trace & " " & s
End Sub
Public Sub Done(ByVal stage As String)
    Debug.Print stage & " |" & Trace
    Trace = ""
End Sub
