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
Private mWhen As Date
Private mDays(1 To 2) As Date
Private mNever As Date
Private mCosts() As Currency

Public Sub Store(ParamArray P())
    Dim i As Long
    For i = LBound(P) To UBound(P)
        P(i) = i + 70
    Next
End Sub

Public Function Inside() As String
    Count = 1
    Store Count, mWhen
    ReDim mCosts(1)
    Inside = Count & " " & CDbl(mWhen) & " " & TypeName(mDays(1)) & " " & _
        TypeName(mCosts(1)) & " " & TypeName(mNever)
End Function
