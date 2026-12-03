' MP-0010 WP-2: Err property assignment, Err.LastDllError, Reset and the
' Date, Time and Calendar statements, and Information functions of a
' multi-dimensional array, native against the interpreter.
Option Explicit

Sub Main()
    Dim v As Variant
    Dim m(1 To 2, 3) As Long
    On Error Resume Next
    Err.Number = 7
    Print Err.Number
    Err.Source = "src"
    Err.Description = "desc"
    Err.HelpFile = "help.hlp"
    Err.HelpContext = 42
    Print Err.Number; Err.Source; " "; Err.Description; " "; _
        Err.HelpFile; Err.HelpContext
    Err.Clear
    Date = "not a date"
    Print "Date"; Err.Number
    Err.Clear
    Time = "not a time"
    Print "Time"; Err.Number
    Err.Clear
    Calendar = vbCalGreg
    Print "Calendar"; Calendar
    Reset
    Print "Reset"; Err.Number
    v = Err.LastDllError
    Print "LastDllError "; TypeName(v)
    m(2, 3) = 23
    v = m
    Print IsArray(m); TypeName(m); VarType(m); v(2, 3); UBound(v, 1)
End Sub
