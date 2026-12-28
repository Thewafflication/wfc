VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Counter"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
' Static variables of a method: does each instance keep its own?
Public Other As Counter

Public Function Deep() As Long
    Static n As Long
    n = n + 1
    If n < 3 Then Deep = Deep() Else Deep = n
End Function

' Recursion that goes through another instance of the class and back.
Public Function Cross() As String
    Static n As Long
    n = n + 1
    If n < 3 And Not Other Is Nothing Then
        Cross = n & ":" & Other.Cross() & ":" & n
    Else
        Cross = "(" & n & ")"
    End If
End Function

Public Property Get Size() As Long
    Static n As Long
    n = n + 2
    If n < 6 Then Size = Me.Size Else Size = n
End Property
