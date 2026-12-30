VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "NItem"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public N As Long
Public Fnt As New StdFont
Private Sub Class_Initialize()
    Made = Made + 1
    Say "  made " & Made
End Sub
Private Sub Class_Terminate()
    If Not Quiet Then Say "  gone " & N
End Sub
Public Function Twice() As Long
    Twice = N * 2
End Function
