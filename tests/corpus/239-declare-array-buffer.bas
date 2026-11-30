' An element of an array handed to a routine of a DLL by reference passes the
' address of the element: the routine reads and writes the elements after it
' too (the VB6 way of handing a buffer to the API). ByVal passes the value.
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (Destination As Any, Source As Any, ByVal Length As Long)
Private Declare Sub FillMemory Lib "kernel32" Alias "RtlFillMemory" (Destination As Any, ByVal Length As Long, ByVal Fill As Byte)
Private Declare Sub ZeroBytes Lib "kernel32" Alias "RtlZeroMemory" (Destination As Byte, ByVal Length As Long)
Private Declare Function MulDiv Lib "kernel32" (ByVal nNumber As Long, ByVal nNumerator As Long, ByVal nDenominator As Long) As Long

Function Show(b() As Byte) As String
    Dim i As Long, s As String
    For i = LBound(b) To UBound(b)
        s = s & b(i) & " "
    Next
    Show = s
End Function

Sub Main()
    Dim a(0 To 7) As Byte, b(0 To 7) As Byte, i As Long
    For i = 0 To 7
        a(i) = 10 * i + 1
    Next
    CopyMemory b(2), a(0), 6
    Print Show(b)
    FillMemory a(4), 3, 255
    Print Show(a)
    Dim n(0 To 1) As Long
    CopyMemory n(0), a(0), 8
    Print Hex$(n(0)); " "; Hex$(n(1))
    Dim w(0 To 3) As Integer
    CopyMemory w(1), a(2), 4
    Print w(0); w(1); w(2); w(3)
    ZeroBytes b(1), 6
    Print Show(b)
    Print MulDiv(a(1), 3, 1); MulDiv(n(1) And &HFF&, 2, 1)
    Dim d() As Byte
    ReDim d(1 To 4)
    FillMemory d(1), 4, 7
    Print Show(d)
    Print TypeName(b(0)); " "; TypeName(n(0)); " "; TypeName(w(1)); " "; TypeName(d)
End Sub
