Option Explicit
' Get and Put move a whole array: each element as it is stored, no Variant
' tag. A dynamic Byte array sized to the file reads the whole file.
Private whole() As Byte

Sub Main()
    Dim path As String, i As Long, n(1 To 3) As Long, back() As Long
    Dim b() As Byte
    path = Environ$("TEMP") & "\wfc-250-array.bin"
    If Len(Dir$(path)) > 0 Then Kill path
    ReDim b(0 To 4)
    For i = 0 To 4: b(i) = 65 + i: Next
    n(1) = 1: n(2) = -2: n(3) = 70000
    Open path For Binary As #1
    Put #1, , b
    Put #1, , n
    Close #1
    Open path For Binary Access Read As #1
    Print LOF(1)
    ReDim whole(0 To LOF(1) - 1)
    Get #1, 1, whole()
    Close #1
    For i = 0 To 4: Print Chr$(whole(i));: Next
    Print
    Print whole(5); whole(9); whole(13); whole(14)
    Open path For Binary As #1
    ReDim back(0 To 2)
    Get #1, 6, back
    Close #1
    Print back(0); back(1); back(2)
    Kill path
End Sub
