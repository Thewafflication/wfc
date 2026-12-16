VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Watcher"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private WithEvents mCart As Shop.Cart
Attribute mCart.VB_VarHelpID = -1
Public Sub Run()
    Set mCart = New Shop.Cart
    Print "added"; mCart.Add("good")
    Print "added"; mCart.Add("bad")
End Sub
Private Sub mCart_Added(ByVal Name As String, Cancel As Boolean)
    Print "event "; Name
    If Name = "bad" Then Cancel = True
End Sub
