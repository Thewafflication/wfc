Attribute VB_Name = "ExampleIcons"
Option Explicit

' WfcCommandBar has the project draw its icons: here a square of a colour.
Public Sub DrawCommandIcon(ByVal surface As Object, ByVal icon As String, _
                           ByVal x As Long, ByVal y As Long, ByVal size As Long, _
                           ByVal enabled As Boolean)
    Dim color As Long
    Select Case icon
    Case "red": color = &H3030C0
    Case "green": color = &H308030
    Case Else: color = &HC06030
    End Select
    If Not enabled Then color = &HA0A0A0
    surface.Line (x + 2, y + 2)-(x + size - 3, y + size - 3), color, BF
End Sub
