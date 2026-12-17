Attribute VB_Name = "Main286"
Option Explicit
' Functions and Property Gets that give a record, as assigned, read in place,
' passed on and used in With; records given to a Property Let; arrays of
' records as the result of a Function.

Public Type Pair
    A As Long
    Name As String
End Type

Public Type Book
    Title As String
    Cover As Pair
    Pages(1 To 3) As Pair
    Notes() As String
    Price As Currency
    Any1 As Variant
    Owner As Object
End Type

Private mCalls As Long

Public Function Make(ByVal A As Long, ByVal Name As String) As Pair
    mCalls = mCalls + 1
    Make.A = A
    Make.Name = Name
End Function

Public Function Blank() As Pair
End Function

Public Function Fails(ByVal A As Long) As Pair
    Fails.A = A
    If A > 5 Then Err.Raise 1000 + A, "Main286", "too big"
    Fails.Name = "fine"
End Function

Public Function Text(P As Pair) As String
    Text = P.A & ":" & P.Name
End Function

Public Sub Change(P As Pair)
    P.A = P.A + 1
    P.Name = P.Name & "!"
End Sub

Public Function Both(L As Pair, R As Pair) As Pair
    Both.A = L.A + R.A
    Both.Name = L.Name & R.Name
End Function

Public Function List(ByVal N As Long) As Pair()
    Dim r() As Pair
    Dim i As Long
    ReDim r(1 To N)
    For i = 1 To N
        r(i) = Make(i * i, "r" & i)
    Next
    List = r
End Function

Public Function Total(P() As Pair) As Long
    Dim i As Long
    For i = LBound(P) To UBound(P)
        Total = Total + P(i).A
    Next
End Function

Public Sub Echo(ByVal A As Variant, ByVal B As Variant)
    Say A & "," & B
End Sub

Public Sub Say(ByVal S As String)
    Print S
End Sub

Sub Main()
    Dim p As Pair, q As Pair, b As Book, c As Book
    Dim k As Keeper, l() As Pair, i As Long

    p = Make(3, "three")
    Say Text(p)
    Say Make(4, "four").Name & Make(5, "five").A
    Say Text(Make(6, "six"))
    Change Make(7, "seven")
    Say Text(Both(Make(1, "x"), Make(2, "y")))
    Say Text(Both(Both(p, p), Both(p, Make(9, "n"))))
    Say "[" & Text(Blank) & "] [" & Text(Blank()) & "]"
    q = p
    q = Both(q, q)
    Say Text(q) & " " & Text(p)
    With Make(8, "eight")
        Say .A & .Name
        Echo .A, .Name
        Echo .A = 8, "x" & .Name
        If .A = 8 Then .Name = .Name & .A
        Echo .Name, .A
        q = Make(1, "other")
        Say .A & .Name
    End With

    For i = 1 To 3
        If Make(i, "loop").A = 2 Then Say "two " & Make(i, "loop" & i).Name
    Next
    i = 0
    Do While Make(i, "w").A < 3
        i = i + 1
    Loop
    Say "i " & i & " calls " & mCalls

    On Error Resume Next
    q = Make(1, "before")
    q = Fails(6)
    Say Err.Number & " " & Err.Description & " " & Text(q)
    Err.Clear
    q = Fails(5)
    Say Err.Number & " " & Text(q)
    On Error GoTo 0

    Set k = New Keeper
    k.Place = p
    Say Text(p) & " " & Text(k.Place) & " " & k.Uses
    k.Place = Make(20, "t")
    Say Text(k.Place) & " " & k.Place.A & " " & k.Uses
    k.Spot(3) = Make(5, "five")
    Say Text(k.Place) & " " & Text(k.Spot(2)) & " " & k.Spot(4).A
    p = k.Twice(k.Place)
    Say Text(p) & " " & k.Twice(k.Twice(p)).Name
    Say Text(k.Again(4))
    With k.Twice(Make(2, "w"))
        Say .A & .Name
    End With

    b = k.Whole
    Say b.Title & " " & Text(b.Cover) & " " & Text(b.Pages(2)) & " " & _
        UBound(b.Notes) & b.Notes(2) & " " & b.Price & " " & _
        IsEmpty(b.Any1) & (b.Owner Is Nothing)
    c = b
    c.Notes(2) = "changed"
    c.Pages(2).A = 1
    Set c.Owner = k
    c.Any1 = "any"
    Say b.Notes(2) & b.Pages(2).A & " " & c.Notes(2) & c.Pages(2).A & " " & _
        (c.Owner Is k) & c.Any1
    Say k.Whole.Title & k.Whole.Pages(2).Name & k.Whole.Notes(2)

    l = List(3)
    Say LBound(l) & UBound(l) & Text(l(3)) & " " & Total(l)
    Say "total " & Total(List(4))
    l(2) = Make(100, "hundred")
    Change l(2)
    Say Text(l(2)) & " " & Total(l)
    l(1) = k.Twice(l(2))
    Say Text(l(1))
End Sub
