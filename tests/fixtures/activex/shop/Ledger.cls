VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Ledger"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Public Type Pair
    A As Long
    B As String
End Type
Public Type Page
    Small As Byte
    Short As Integer
    Whole As Long
    Real1 As Single
    Real2 As Double
    Money As Currency
    Day As Date
    Words As String
    Truth As Boolean
    Any2 As Variant
    Thing As Object
    Book As Ledger
    Feel As Mood
    One As Pair
    Three(1 To 3) As Integer
    Open2() As Long
    Pairs() As Pair
    Two(1) As Pair
    Last As Byte
End Type
Private Type Note
    Text As String * 4
    Where As Pair
End Type
Public Event Seen(P As Pair, ByVal N As Long)
Public Event Lots(P() As Pair)
Public Any1 As Variant
Private mPlace As Pair
Private mNote As Note
Public Function Make(ByVal N As Long, ByVal T As String) As Pair
    Make.A = N
    Make.B = T
End Function
Public Sub Swap(X As Pair, Y As Pair)
    Dim t As Pair
    t = X: X = Y: Y = t
End Sub
Public Function Sum(P As Pair) As Long
Attribute Sum.VB_Description = "Adds up a pair"
    Sum = P.A + Len(P.B)
    P.A = P.A + 1
    P.B = P.B & "+"
End Function
Public Property Get Place() As Pair
    Place = mPlace
End Property
Public Property Let Place(P As Pair)
    mPlace = P
    P.A = 77
End Property
Public Property Get Spot(ByVal I As Long) As Pair
    Spot = Place
    Spot.A = I
End Property
Public Property Let Spot(ByVal I As Long, P As Pair)
    Place = P
    mPlace.A = mPlace.A + I
    mNote.Text = "spotted": mNote.Where = P
End Property
Public Function Total(P() As Pair) As Long
    Dim i As Long
    For i = LBound(P) To UBound(P)
        Total = Total + P(i).A
        P(i).B = "t" & i
    Next
End Function
Public Function List(ByVal N As Long) As Pair()
    Dim r() As Pair, i As Long
    ReDim r(1 To N)
    For i = 1 To N
        r(i) = Make(i, "#" & i)
    Next
    List = r
End Function
Public Sub Grow(P() As Pair)
    ReDim Preserve P(1 To 5)
    P(5).A = 55
End Sub
Public Sub Reset(P() As Pair)
    ReDim P(1)
    P(1) = Make(1, "new")
End Sub
Public Function Boxed(ByVal N As Long) As Variant
    Boxed = Make(N, "boxed")
End Function
Public Function BoxedList() As Variant
    BoxedList = List(2)
End Function
Public Function What(V As Variant) As String
    What = TypeName(V) & " " & VarType(V)
End Function
Public Function Open1(ByVal V As Variant) As String
    Dim p As Pair
    p = V
    Open1 = p.A & ":" & p.B
End Function
Public Function Peek(V As Variant) As String
    Peek = V.A & ":" & V.B
    V.A = V.A + 1
End Function
Public Sub Fire()
    Dim p As Pair, q() As Pair
    p = Make(1, "one")
    RaiseEvent Seen(p, 2)
    Place = p
    ReDim q(1): q(1).A = 4
    RaiseEvent Lots(q)
    mPlace.A = p.A + q(1).A
End Sub
Public Function Fails(P As Pair) As Pair
    P.A = 100
    Fails.A = 5
    Err.Raise 1000, "Source", "Text", "my.hlp", 78
End Function
Public Function Full() As Page
    Full.Small = 200: Full.Short = -5: Full.Whole = 70000: Full.Real1 = 1.5: Full.Real2 = 2.25
    Full.Money = 3.5: Full.Day = 10.5: Full.Words = "text": Full.Truth = True: Full.Any2 = "var"
    Set Full.Book = Me: Full.Feel = Sad: Full.One = Make(9, "nine"): Full.Three(2) = 2
    ReDim Full.Open2(2): Full.Open2(1) = 11
    Full.Pairs = List(2)
    Full.Two(1).A = 31: Full.Last = 7
End Function
Public Function Describe(B As Page) As String
    Dim s As String
    s = B.Small & "," & B.Short & "," & B.Whole & "," & B.Real1 & "," & B.Real2 & "," & B.Money
    s = s & "," & CDbl(B.Day) & "," & B.Words & "," & B.Truth & "," & B.Any2
    s = s & "," & (B.Thing Is Nothing) & "," & (B.Book Is Nothing) & "," & B.Feel
    s = s & "," & B.One.A & "," & B.One.B & "," & B.Three(2) & "," & B.Two(1).A & "," & B.Last
    If Not B.Book Is Nothing Then s = s & "," & B.Open2(1) & "," & B.Pairs(2).B
    B.Three(3) = 3: B.One = Make(10, "ten")
    Describe = s
End Function
