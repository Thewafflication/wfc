VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "NMore"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private Type Rec
    C As New XItem
    L(1) As New XItem
End Type
Public Kids As New Collection
Public Val1 As New XItem
Public Font1 As New StdFont
Private r As Rec
Private Rs(1) As Rec
Private d() As New XItem
Public Function Counted() As Long
    Static s As New XItem, a(1) As New XItem
    s.V = s.V + 1
    a(1).V = a(1).V + s.V
    If s.V = 3 Then Set s = Nothing: Set a(1) = Nothing
    Counted = s.V * 100 + a(1).V
End Function
Public Sub Records()
    r.C.V = 1
    Set r.C = Nothing
    Bump r.C
    r.L(1).V = r.L(0).V + 7
    Rs(1).L(1).V = 5
    Rs(0).C = 6
    Say "records " & r.C.V & " " & r.L(1).V & " " & Rs(1).L(1).V & " " & Rs(0).C.V
    ReDim d(1)
    Bump d(1)
    Whole d
    Say "records2 " & d(1).V & " " & (d(0) Is Nothing)
    Set r.L(1) = Nothing
    With r.L(1)
        .V = .V + 2
    End With
    Say "records3 " & r.L(1).V
End Sub
Public Sub Late()
    Dim o As Object, v As Variant, n As Long
    Set o = Me
    o.Val1.V = 3
    Say "late " & o.Val1.V
    Set o.Val1 = Nothing
    Say "late2 " & (o.Val1 Is Nothing) & " " & o.Val1.V
    Set o.Font1 = Nothing
    o.Font1.Bold = True
    Say "late3 " & Font1.Bold
    Set Kids = Nothing
    For Each v In Kids
        n = n + 1
    Next
    Kids.Add "a", "k"
    Say "late4 " & n & " " & Kids(1) & " " & Me.Kids("k") & " " & o.Kids(1) & " " & Kids.Count
    Set Val1 = Nothing
    Say "late5 " & CallByName(Me, "Val1", VbGet).V
End Sub
