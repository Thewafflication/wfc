Attribute VB_Name = "M"
Public Function ReadIt(ByVal path As String) As String
    Dim t As String
    ReadIt = ReadText(path, t) & Len(t) & " " & Err.Number
End Function
Public Function ReadText(ByVal path As String, text As String) As Boolean
    Dim f As Integer
    On Error GoTo Failed
    f = FreeFile
    Open path For Binary Access Read As #f
    text = Space$(LOF(f))
    If Len(text) > 0 Then Get #f, 1, text
    Close #f
    ReadText = True
    Exit Function
Failed:
    ReadText = False
End Function
