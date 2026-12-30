Attribute VB_Name = "Mm"
Option Explicit
Public Enum Ee
    One = 5
    Two = 6
    Three
    Four = 40
End Enum
Public Enum Own
    Nine = 90
End Enum
Public Const Kc As Long = 70
Private Enum Hidden
    Hid = 3
End Enum
Public Sub Go()
    Say "mm " & Two & " " & Mm.Two & " " & Ee.Two & " " & Hid & " " & Hidden.Hid & " " & Kc
End Sub
