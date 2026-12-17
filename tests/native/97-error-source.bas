' Err.Source is the project's name unless the error names another, and
' Err.Raise keeps what Err holds where nothing is given (measured in
' evidence/reference/call-by-name-probe, lines 733 to 787).
Sub Fail()
    Err.Raise 1000, "Src", "Txt"
End Sub

Sub Main()
    Dim n As Long
    On Error Resume Next
    n = 1 \ n
    Print Err.Number; Err.Source
    Fail
    Print Err.Number; Err.Source; Err.Description
    Err.Raise 1001
    Print Err.Number; Err.Source; Err.Description
    Err.Raise 1001, , "Y"
    Print Err.Number; Err.Source; Err.Description
    Err.Clear
    Err.Raise 1001
    Print Err.Number; Err.Source; Err.Description
    Fail
    n = 1 \ n
    Print Err.Number; Err.Source; Err.Description
End Sub
