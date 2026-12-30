VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "QHold"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Fnt As New StdFont
Private Pf As New StdFont
Public Sub Inside()
    Pf.Bold = True
    Say "inside " & Pf.Bold & " " & Fnt.Bold
    Qx.Italic = True
    Say "inside3 " & Qx.Italic
End Sub
