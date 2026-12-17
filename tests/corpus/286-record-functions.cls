VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Keeper"
Option Explicit
Private Type Hidden
    Count As Long
    Last As Pair
End Type
Private mKept As Pair
Private mHidden As Hidden
Private mBook As Book

Friend Property Get Place() As Pair
    Place = mKept
End Property

Friend Property Let Place(Value As Pair)
    mKept = Value
    mHidden.Count = mHidden.Count + 1
    mHidden.Last = Value
    Value.A = Value.A + 70
End Property

Friend Property Get Spot(ByVal Index As Long) As Pair
    Spot = mHidden.Last
    Spot.A = Spot.A * Index
End Property

Friend Property Let Spot(ByVal Index As Long, Value As Pair)
    mKept = Value
    mKept.A = mKept.A * Index
End Property

Friend Function Twice(P As Pair) As Pair
    Twice.A = P.A * 2
    Twice.Name = P.Name & P.Name
End Function

Friend Function Uses() As Long
    Uses = mHidden.Count
End Function

Friend Function Again(ByVal N As Long) As Pair
    If N > 0 Then
        Again = Again(N - 1)
    End If
    Again.A = Again.A + N
    Again.Name = Again.Name & CStr(N)
End Function

Friend Function Whole() As Book
    mBook.Title = "T" & CStr(mHidden.Count)
    mBook.Cover = Place
    mBook.Price = 2.5
    mBook.Pages(2) = Twice(mKept)
    ReDim mBook.Notes(1 To 2)
    mBook.Notes(2) = "note"
    Whole = mBook
End Function
