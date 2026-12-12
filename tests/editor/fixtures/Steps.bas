Attribute VB_Name = "Steps"
Sub Main()
    Dim i As Integer, total As Integer
    For i = 1 To 3
        total = total + i
    Next i
    Twice total
    Debug.Print "total"; total
End Sub

Sub Twice(ByVal n As Integer)
    Debug.Print "twice"; n * 2
End Sub
