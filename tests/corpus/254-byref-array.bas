Option Explicit
' An array passed to a ByRef array parameter is the caller's array itself,
' not a copy: a module-level array seen through the parameter and by name is
' one array, and what the procedure does to it stays.
Private g() As Byte

Private Function At(b() As Byte, ByVal i As Long) As Long
    At = b(i)
End Function

Private Sub Poke(b() As Byte)
    b(0) = 9
    Print g(0);
    g(1) = 8
    Print b(1);
    Print UBound(g)
End Sub

Private Sub Grow(b() As Byte)
    ReDim Preserve b(0 To 5)
    b(5) = 55
    Print UBound(g)
End Sub

Private Sub Both(a() As Byte, b() As Byte)
    a(2) = 77
    Print b(2)
End Sub

Private Sub Outer(b() As Byte)
    Inner b
    Print b(3); g(3)
End Sub

Private Sub Inner(c() As Byte)
    c(3) = 33
    Print g(3);
End Sub

Private Sub Fails(b() As Byte)
    b(4) = 44
    Err.Raise 5
End Sub

Private Function Total(b() As Byte) As Long
    Dim i As Long
    For i = LBound(b) To UBound(b)
        Total = Total + b(i)
    Next
End Function

Sub Main()
    Dim buf() As Byte, i As Long, s As Long
    ReDim g(0 To 4)
    For i = 0 To 4: g(i) = i + 1: Next
    Print At(g, 2); At(g(), 4)
    Poke g
    Print g(0); g(1)
    Grow g
    Print UBound(g); g(5)
    Both g, g
    Outer g
    On Error Resume Next
    Fails g
    Print Err.Number; g(4)
    On Error GoTo 0
    ReDim buf(0 To 34999)
    For i = 0 To 34999: buf(i) = i Mod 251: Next
    For i = 0 To 999
        s = s + At(buf, i)
    Next
    Print s; Total(buf()); UBound(buf)
End Sub
