Attribute VB_Name = "DefaultLimits"
Option Explicit
' Constants that the other modules use as default values.
Public Const TopLimit = Lowest + 20
Public Enum Shade
    shLight = 5
    shDark
End Enum
Private Const Start As Long = 100

Public Sub ShowOwn(Optional ByVal n As Long = Start)
    Print n
End Sub
