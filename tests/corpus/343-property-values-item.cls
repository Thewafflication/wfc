VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "PvItem"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public V As Long
Public Property Get Item(ByVal n As Long) As Long
Attribute Item.VB_UserMemId = 0
    Item = V * n
End Property
