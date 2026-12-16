VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Owner"
Option Explicit
Private mItem As First
Public Open1 As First
Private WithEvents mHeard As First
Public Shown As Form1
Public Log As String
Public Property Get Item() As First
    Set Item = mItem
End Property
Public Property Set Item(ByVal Value As First)
    Log = Log & "s"
    Set mItem = Value
End Property
Public Property Get Other() As First
    Set Other = mItem
End Property
Public Property Set Other(Value As First)
    Log = Log & "o"
    Set mItem = Value
End Property
Public Sub Hear(ByVal What As Object)
    Set mHeard = What
End Sub
Public Sub Take(ByVal What As First)
    Log = Log & "t" & What.Name
End Sub
Public Sub TakeRef(What As First)
    Log = Log & "r" & What.Name
End Sub
Private Sub mHeard_Rang(ByVal N As Long)
    Log = Log & "h" & N
End Sub
