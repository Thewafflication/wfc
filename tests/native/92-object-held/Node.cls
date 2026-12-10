VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Node"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Tag As String
Public Note As String
Public Item As Object

Public Sub DropSelf()
    Set G = Nothing
    Churn
    Print "self "; Tag
End Sub

Public Sub Show(ByVal text As String)
    Print "show "; Tag; text
End Sub

Public Sub Fail(ByVal other As Node)
    Err.Raise 5
End Sub

Private Sub Class_Terminate()
    If Len(Tag) > 0 Then Print "terminate "; Tag
End Sub
