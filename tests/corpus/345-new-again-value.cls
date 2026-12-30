VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "XItem"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mv As Long
Public Name As String
Private Sub Class_Initialize()
    Made = Made + 1
    Say "  made " & Made
End Sub
Public Property Get V() As Long
Attribute V.VB_UserMemId = 0
    V = mv
End Property
Public Property Let V(ByVal n As Long)
    mv = n
End Property
