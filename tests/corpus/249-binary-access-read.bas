Option Explicit
' Access Read opens a read-only file for Binary; a missing file is error 53.
Sub Main()
    Dim path As String, b() As Byte
    path = Environ$("TEMP") & "\wfc-249-readonly.bin"
    If Len(Dir$(path)) > 0 Then SetAttr path, vbNormal: Kill path
    Open path For Binary As #1
    Put #1, , "ABC"
    Close #1
    SetAttr path, vbReadOnly
    Open path For Binary Access Read As #1
    ReDim b(0 To LOF(1) - 1)
    Get #1, 1, b
    Close #1
    Print b(0); b(1); b(2)
    SetAttr path, vbNormal
    Kill path
    On Error Resume Next
    Open path For Binary Access Read As #1
    Print Err.Number
    Print Len(Dir$(path))
End Sub
