Attribute VB_Name = "Helpers"
Option Explicit

Public Acc As String

Public Sub Say(ByVal text As String)
    Acc = Acc & text & ";"
End Sub

Public Sub SayV(ByVal value As Variant)
    If IsNull(value) Then
        Acc = Acc & "Null;"
    ElseIf IsObject(value) Then
        Acc = Acc & "Object;"
    ElseIf IsArray(value) Then
        Acc = Acc & "Array;"
    Else
        Acc = Acc & TypeName(value) & ":" & CStr(value) & ";"
    End If
End Sub

Public Function Twice(ByVal x As Long) As Long
    Twice = x * 2
End Function
