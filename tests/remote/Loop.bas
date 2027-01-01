Attribute VB_Name = "Loop"
Sub Main()
    Dim count As Long
    Print "running"
    Do
        count = count + 1
        If count > 1000 Then count = 0
    Loop
End Sub
