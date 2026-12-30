Attribute VB_Name = "NotOperand"
Option Explicit

' Not on the right of a comparison, and a variable named Line, as VB6 has them.
Sub Main()
    Dim a As Boolean, b As Boolean, line As Long, n As Long
    a = True
    If a = Not b Then Print "1 yes" Else Print "1 no"
    b = True
    If a = Not b Then Print "2 yes" Else Print "2 no"
    a = False
    Print a = Not b And b; a <> Not b Or True
    n = 5
    Print n = Not -6; n + 1 > Not 2
    line = 3
    line = line + 1
    Print line
End Sub
