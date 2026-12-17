VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Keeper"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Count As Long
Private mText As String

Public Sub Store(V As Variant, ByVal X As Variant)
    V = X
End Sub

Public Function Inside() As String
    Count = 1
    mText = "t"
    PutIn Count, "5"
    PutIn mText, 6
    Store Count, Count + 1
    Inside = Count & " " & mText
    PutIn Me.Count, 9
    Inside = Inside & " " & Count
End Function
