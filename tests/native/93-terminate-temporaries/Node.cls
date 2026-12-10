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
Private heldChild As Node

Public Property Get Child() As Node
    Set Child = heldChild
End Property

Public Property Set Child(ByVal other As Node)
    Set heldChild = other
End Property

Public Property Get Size() As Long
    Set G = Nothing
    Size = Len(Tag)
End Property

Public Property Let Size(ByVal value As Long)
    Set G = Nothing
    Print "size "; Tag; value
End Property

Public Sub DropSelf()
    Set G = Nothing
    Print "self "; Tag
End Sub

Public Sub Show(ByVal text As String)
    Print "show "; Tag; " "; text
End Sub

Public Function Myself() As Node
    Set Myself = Me
End Function

Public Sub Fail()
    Set G = Nothing
    Err.Raise 5
End Sub

Private Sub Class_Terminate()
    Print "terminate "; Tag
End Sub
