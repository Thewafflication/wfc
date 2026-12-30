VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Shelf"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private sum As Long

Public Sub Put(ByVal n As Long)
    sum = sum + n
End Sub

Public Property Get Total() As Long
    Total = sum
End Property
