Attribute VB_Name = "OwnNamesMain"
Option Explicit

Private Kept As Long

Sub Main()
    Dim o As OwnNames
    Set o = New OwnNames
    Kept = 300
    o.Statements
    o.Functions
    o.Properties
    o.Objects
    o.CallModule
    Say "kept" & Kept
    Say "module" & OwnF() & OwnF
    Own
    Own 5
    OwnP = 6
    Say OwnP
    CountCalls
    Set o = New OwnNames
    o.CallCount
    Set o = New OwnNames
    o.CallCount
End Sub

Private Sub Own(Optional ByVal n As Long)
    Say "module own" & n
End Sub

Private Function OwnF(Optional ByVal n As Long) As Long
    OwnF = 1
End Function

Private Function OwnS() As String
    OwnS = "module"
End Function

Private Property Get OwnP() As Long
    OwnP = 1000 + Kept
End Property

Private Property Let OwnP(ByVal n As Long)
    Say "module let" & n
    Kept = n
End Property

Private Property Set OwnO(ByVal o As Object)
    Say "module set"
End Property

Private Function List(ByVal n As Long) As Variant
    List = Array(-1, -2)
End Function

Private Function Made(Optional ByVal n As Long) As Collection
    Set Made = New Collection
    Made.Add "module"
End Function

Private Sub Entry(ByVal n As Long)
    Say "module entry" & n
End Sub

Private Function Item(ByVal n As Long) As Long
    Item = -n
End Function
