' MP-0010 WP-2: VBA members that VB6 refuses on Windows, measured with VB6.
' MacScript and VarPtr raise 5; Date and Time take a date or raise 13.
' (Setting the clock itself is not run: CI runners may be administrators.)
Option Explicit

Sub Main()
    Dim v As Variant
    Dim n As Long
    On Error Resume Next
    v = MacScript("")
    Print "MacScript"; Err.Number
    Err.Clear
    v = VarPtr(n)
    Print "VarPtr"; Err.Number
    Err.Clear
    Date = "not a date"
    Print "Date"; Err.Number
    Err.Clear
    Time$ = "not a time"
    Print "Time$"; Err.Number
    Err.Clear
    Set v = GetObject(, "WFC.NoSuchClass")
    Print "GetObject"; Err.Number
End Sub
