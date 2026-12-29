VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "OwnVariables"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Private Property Get Held() As Long
    Held = 4
End Property

Private Property Let Held(ByVal n As Long)
    Say "class held" & n
End Property

Private Function Total() As Long
    Total = 5
End Function

Private Sub Shown(ByVal n As Long)
    Say "class shown" & n
End Sub

Public Function Mixed() As Long
    Mixed = 77
End Function

Public Property Get Word() As Long
    Word = 88
End Property

Public Sub Variables()
    Say "v" & Held & Held() & Total & Total()
    Held = 9
    Back
End Sub
