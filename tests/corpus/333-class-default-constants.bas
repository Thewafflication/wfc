Attribute VB_Name = "ClassDefaultMain"
Option Explicit
' A class module's own constants as default values, called from a module that
' has a constant of the same name. The answers are VB6's.
Private Const Start As Long = 99

Sub Main()
    Dim h As New ClassDefaultHolder
    h.Tell
    h.Tell Start
End Sub
