Attribute VB_Name = "QWords2"
Option Explicit
Private Sub Width(ByVal n As Long)
    Say "sub width " & n
End Sub
Public Sub Words2()
    Cls
    Locate 7, 8
    Color 7
    Key 7, "w"
    Call Width(81)
End Sub
