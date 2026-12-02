Option Explicit
' StrConv and byte strings, as measured in VB6: four bytes 41 00 42 00 are
' the String "AB"; vbFromUnicode makes it the two ANSI bytes 41 42 (one
' character, U+4241), and vbUnicode widens ANSI bytes to characters.
Sub Main()
    Dim s As String, t As String, i As Long, b() As Byte
    s = ChrB$(65) & ChrB$(0) & ChrB$(66) & ChrB$(0)
    Print Len(s); LenB(s); s = "AB"
    t = StrConv(s, vbFromUnicode)
    Print Len(t); LenB(t); t = "AB"; Hex$(AscW(t))
    For i = 1 To LenB(t): Print AscB(MidB$(t, i, 1));: Next
    Print
    t = StrConv(ChrB$(65) & ChrB$(66), vbUnicode)
    Print Len(t); LenB(t); t = "AB"
    t = StrConv("AB", vbFromUnicode)
    Print Len(t); LenB(t); Hex$(AscW(t))
    t = StrConv(StrConv("Hello", vbFromUnicode), vbUnicode)
    Print t; t = "Hello"
    b = StrConv("Hi", vbFromUnicode)
    Print UBound(b); b(0); b(1)
    Print StrConv(b, vbUnicode)
    t = StrConv(s, vbUnicode)
    Print Len(t); LenB(t); t = "A" & Chr$(0) & "B" & Chr$(0)
End Sub
