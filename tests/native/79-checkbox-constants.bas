' The CheckBoxConstants of VBRUN: the values of a CheckBox's Value.
Option Explicit

Sub Main()
    Dim value As Integer
    Print vbUnchecked; vbChecked; vbGrayed
    value = 1
    Print value = vbChecked; value = vbUnchecked
    If value = vbChecked Then Print "checked"
End Sub
