Attribute VB_Name = "DefaultConstants"
Option Explicit
' Default values that name constants and enumerations; the answers are VB6's.
Private Enum Mode
    mdNone
    mdRead = 4
End Enum
Public Const Lowest = 1
Private Const Start As Long = 7: Private Const Both = Start + mdRead
Private Const Title As String = "abc"
Private Const Small As Byte = 4

Private Sub Show(Optional ByVal n As Long = Start, Optional ByVal m As Mode = mdRead, Optional v = Both, Optional s As String = Title & "d")
    Print n; m; v; s
End Sub

Private Function Negative(Optional ByVal n As Integer = -Start) As Integer
    Negative = n
End Function

Private Sub Types(Optional a = Lowest, Optional b = Small, Optional c As String = Start)
    Print TypeName(a); " "; TypeName(b); " "; c
End Sub

Private Sub Shadow(Optional ByVal Start As Integer = Start)
    Print Start
End Sub

Private Sub LocalConstant(Optional ByVal n As Long = 3)
    Const Start = 4
    Print n + Start
End Sub

Sub Main()
    Dim h As New DefaultHolder
    Show
    Show 1
    Show , mdNone, "x"
    Print Negative; Negative(3)
    Types
    Shadow
    LocalConstant
    ShowOwn
    ShowOwn Start
    h.Tell
    h.Tell 1, hkPlain, shLight
End Sub
