' InStr with a comparison (the fourth argument): vbTextCompare ignores case.
Option Explicit
Sub Main()
    Dim s As String, n As Long
    s = "Hello World hello"
    Print InStr(1, s, "hello", vbTextCompare);
    Print InStr(1, s, "hello", vbBinaryCompare)
    n = 2
    Print InStr(n, s, "HELLO", 1); InStr(n, s, "HELLO", 0); InStr(3, s, "o")
    Print InStr(1, s, "", vbTextCompare); InStr(20, s, "h", vbTextCompare)
End Sub
