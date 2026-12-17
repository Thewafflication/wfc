VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Shelf"
Option Explicit
Public Name As String
Private mBest As Shelf
Private mAll(1 To 3) As Object
Private mAny As Variant
Private mSets As Long

Public Property Get Best() As Shelf
    ' Here the name is the result, not the Property Set.
    Set Best = mBest
End Property

Public Property Set Best(Value As Shelf)
    mSets = mSets + 1
    Set mBest = Value
End Property

Public Property Get Place(ByVal Index As Long) As Object
    Set Place = mAll(Index)
End Property

Public Property Set Place(ByVal Index As Long, ByVal Value As Object)
    If Index > 3 Then
        Set Place(Index - 3) = Value
        Exit Property
    End If
    Set mAll(Index) = Value
End Property

Public Property Get Any1() As Variant
    If IsObject(mAny) Then Set Any1 = mAny Else Any1 = mAny
End Property

Public Property Let Any1(Value As Variant)
    mAny = "let " & Value
End Property

Public Property Set Any1(Value As Variant)
    Set mAny = Value
End Property

Private Function NextIndex() As Long
    mSets = mSets + 10
    NextIndex = 5
End Function

Public Sub Fill(Other As Shelf)
    Dim held As Variant
    Set Best = Other
    Print Best.Name; mSets
    Set Best = Nothing
    Print Best Is Nothing; mSets
    Set Place(1) = Me
    Set Place(NextIndex()) = Other
    Print Place(1).Name; " "; Place(2).Name; mSets
    Any1 = "text"
    Print Any1
    Set Any1 = Other
    Print Any1.Name
    Set held = Other
    Set Best = held
    Print Best.Name
End Sub

Public Sub Wrong()
    Dim held As Variant
    held = 5
    On Error Resume Next
    Set Best = held
    Print Err.Number
    Err.Clear
    Set held = New Collection
    Set Best = held
    Print Err.Number; Best.Name
End Sub

Public Sub Finish()
    Set Best = Nothing
    Set Place(1) = Nothing
End Sub
