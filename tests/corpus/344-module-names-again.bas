Attribute VB_Name = "QAgain"
Option Explicit
Private n As Long
Public Function Deep(ByVal k As Long) As Long
    If k > 0 Then
        Deep = QAgain.Deep(k - 1) + 10
    Else
        Deep = 1
    End If
End Function
Public Function Lone() As Long
    n = n + 1
    Lone = 7
    If n < 3 Then Say "lone " & n & " " & QAgain.Lone
End Function
Public Property Get Prp() As Long
    n = n + 1
    Prp = 8
    If n < 6 Then Say "prp " & n & " " & QAgain.Prp
End Property
Public Sub Again()
    Say QAgain.Deep(3)
    Say Lone
    Say Prp
    Say Asg()
End Sub
Public Function Asg() As Long
    Asg = 4
End Function
