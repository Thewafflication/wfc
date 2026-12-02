Option Explicit
' Input$(n, #f) reads n bytes of a Binary file from its current position.
' Measured in VB6: reading up to the end leaves EOF False; a read past the
' end gives the bytes there are, raises no error and makes EOF True.
Sub Main()
    Dim path As String, s As String
    path = Environ$("TEMP") & "\wfc-251-input.bin"
    If Len(Dir$(path)) > 0 Then Kill path
    Open path For Binary As #1
    Put #1, , "VERSION 5.00"
    Close #1
    Open path For Binary As #1
    s = Input$(7, #1)
    Print s
    Print Input$(5, #1); Seek(1); EOF(1)
    Seek #1, 9
    Print Input(4, #1)
    s = Input$(1, #1)
    Print "["; s; "]"; EOF(1)
    Seek #1, 11
    s = Input$(5, #1)
    Print "["; s; "]"; Seek(1); EOF(1)
    Close #1
    Open path For Input As #1
    s = Input$(12, #1)
    Print s; EOF(1)
    Close #1
    Kill path
End Sub
