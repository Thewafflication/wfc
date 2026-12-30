VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "XHold"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private Ar(2) As New XItem
Public Priv As New XItem
Public Sub Go()
    Whole Ar
    Bump Ar(2)
    Bump Priv
    Bump Me.Priv
    Say "hold " & Ar(2).V & " " & Priv.V
End Sub
Public Property Get Arr(ByVal i As Long) As XItem
    Set Arr = Ar(i)
End Property
Private Sub Class_Terminate()
    Say "  hold gone " & Priv.V
End Sub
