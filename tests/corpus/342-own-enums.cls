VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ECls"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private Enum Own
    Two = 19
    One
End Enum
Public Enum Eo
    Six = 66
    Seven
End Enum
Private Four As Long
Public Sub Go()
    Four = 4
    Say "cls " & Two & " " & Mm.Two & " " & Ee.Two & " " & Mm.Ee.Two & " " & Own.Two & " " & One & " " & Mm.One & " " & Own.One
    Say "cls2 " & Four & " " & Mm.Four & " " & Ee.Four & " " & Three & " " & Kc
    Me.Two2
End Sub
Public Property Get Three() As Long
    Three = 300
End Property
Public Sub Two2()
    Say "cls3 " & Three & " " & Mm.Three & " " & Ee.Three & " " & Me.Three
End Sub
