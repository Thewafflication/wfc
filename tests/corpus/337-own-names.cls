VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "OwnNames"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Private Kept As Long
Private items(3) As Long
Private made1 As Collection

Private Sub Own(Optional ByVal n As Long)
    Say "class own" & n
End Sub

Private Function OwnF(Optional ByVal n As Long) As Long
    If n > 0 Then
        OwnF = n + OwnF(n - 1)
    Else
        OwnF = 2
    End If
End Function

Private Function OwnS$()
    OwnS = "class"
End Function

Private Property Get OwnP() As Long
    OwnP = 10 + Kept
End Property

Private Property Let OwnP(ByVal n As Long)
    Say "class let" & n
    Kept = n
End Property

Private Property Set OwnO(ByVal o As Object)
    Say "class set " & TypeName(o)
End Property

Private Function List(ByVal n As Long) As Variant
    List = Array(n, n + 1)
End Function

Private Function Made(Optional ByVal n As Long) As Collection
    If made1 Is Nothing Then Set made1 = New Collection
    Set Made = made1
End Function

Private Property Get Entry(ByVal n As Long) As Long
    Entry = items(n)
End Property

Private Property Let Entry(ByVal n As Long, ByVal v As Long)
    items(n) = v
End Property

Private Property Get Item(ByVal n As Long) As Long
    Item = items(n)
End Property

Private Property Let Item(ByVal n As Long, ByVal v As Long)
    items(n) = v * 2
End Property

Private Sub Shown(ByVal n As Long)
    Say "class shown" & n
End Sub

Public Property Get Word() As Long
    Word = 88
End Property

Public Sub Statements()
    Dim i As Long
    Own
    Own 3
    Own (4)
    Own (4) + 1
    Own(6)
    Call Own
    Call Own(7)
    Own n:=8
    If True Then Own 9
    If True Then Own Else Own 1
    For i = 1 To 2: Own i: Next
    With made1Count
        Own .Count
    End With
    OwnF
    OwnF 1
    Call OwnF(1)
End Sub

Private Function made1Count() As Collection
    Set made1Count = New Collection
    made1Count.Add 1
End Function

Public Sub Functions()
    Dim s As String
    Say "f" & OwnF() & OwnF & OwnF(2) & OwnF(n:=1)
    Say OwnS & OwnS() & OwnS$ & OwnS$()
    s = OwnS
    s = s & OwnF
    Say s
    If OwnF = 2 Then Say "two"
    Say List(5)(1)
End Sub

Public Sub Properties()
    OwnP = 20
    Let OwnP = OwnP + 1
    Say OwnP & "," & OwnP()
    Set OwnO = New Collection
    Entry(1) = 11
    Item(2) = 12
    Say Entry(1) & Item(2) & Item(1)
End Sub

Public Sub Objects()
    Made.Add "a"
    Made().Add "b"
    Made(1).Add "c"
    Call Made.Add("d")
    Say Made.Count & Made(1).Count & Made()(2)
End Sub

Public Sub CallModule()
    Back
End Sub

Public Sub CallCount()
    CountCalls
End Sub
