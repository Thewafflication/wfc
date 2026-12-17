Attribute VB_Name = "Main291"
Option Explicit
' The elements of a ParamArray are the variables of the caller, and the
' elements of a Date or Currency array start as a zero of that type. The
' expected output is that of the program built with Visual Basic 6 (with Say
' writing to a file).
Private Type Rec
    L As Long
    S As String
    W As Date
    C As Currency
    X As String * 4
    A(1 To 2) As Long
    Days(1 To 2) As Date
    Costs() As Currency
End Type
Private gLong As Long
Private gCalls As Long
Private gDays(1 To 2) As Date
Private gCosts() As Currency

Public Sub Say(ByVal S As String)
    Print S
End Sub

Private Sub Fill(ByVal X As Variant, ParamArray P())
    Dim i As Long
    For i = LBound(P) To UBound(P)
        P(i) = X
    Next
End Sub

Private Function Bump(ParamArray P()) As Long
    Dim i As Long
    For i = 0 To UBound(P)
        P(i) = P(i) + 1
    Next
    Bump = UBound(P)
End Function

Private Sub First(N As Long, ParamArray P())
    N = N + 10
    P(0) = P(0) & "!"
End Sub

Private Sub Failing(ParamArray P())
    P(0) = 50
    Err.Raise 1000
End Sub

Private Sub OnePut(V As Variant)
    V = V + 100
End Sub

Private Sub PassOn(ParamArray P())
    OnePut P(0)
    Fill 9, P(1)
End Sub

Private Sub SetNew(ParamArray P())
    Dim k As Keeper
    Set k = New Keeper
    k.Count = 5
    Set P(0) = k
End Sub

Private Function NextIndex() As Long
    gCalls = gCalls + 1
    NextIndex = 1
End Function

Private Sub Scalars()
    Dim L As Long, I As Integer, B As Byte, F As Boolean, G As Single
    Dim D As Double, C As Currency, W As Date, S As String, V As Variant
    Dim X As String * 4, n As Long
    Fill "12", L, I, B, F, G, D, C, W, S, V, X
    Say "text: " & L & " " & I & " " & B & " " & F & " " & G & " " & D & _
        " " & C & " " & CDbl(W) & " " & S & " " & V & " [" & X & "]"
    Say "types: " & TypeName(L) & " " & TypeName(C) & " " & TypeName(W) & _
        " " & TypeName(S) & " " & TypeName(V)
    n = Bump(L, I, D, V)
    Say "function: " & n & " " & L & " " & I & " " & D & " " & V
    n = Bump((L), I + 0, 5)
    Say "parentheses: " & n & " " & L & " " & I
    n = Bump()
    Say "none: " & n
    First L, S
    Say "with a parameter: " & L & " " & S
    Call Fill(3, L, V)
    Say "Call: " & L & " " & V
    L = 1: V = 2
    PassOn L, V
    Say "passed on: " & L & " " & V
    Fill 4, gLong
    Say "module: " & gLong
End Sub

Private Sub Places()
    Dim a(1 To 3) As Long, t() As String, r As Rec, rs(1 To 2) As Rec
    Dim k As Keeper, o As Object, v(1) As Variant, w(1 To 2) As Date
    ReDim t(2)
    Fill 21, a(2), t(1), v(1), w(1)
    Say "elements: " & a(2) & " " & t(1) & " " & v(1) & " " & CDbl(w(1))
    Fill 22, a(NextIndex())
    Say "index: " & a(1) & " " & gCalls
    Fill 23, r.L, r.S, r.W, r.C, r.X, r.A(2), rs(1).L, rs(2).S
    Say "fields: " & r.L & " " & r.S & " " & CDbl(r.W) & " " & r.C & " [" & _
        r.X & "] " & r.A(2) & " " & rs(1).L & " " & rs(2).S
    With rs(2)
        Fill 24, .L
    End With
    Say "With: " & rs(2).L
    Set k = New Keeper
    k.Store a(1), r.L, t(0)
    Say "method: " & a(1) & " " & r.L & " " & t(0)
    Set o = k
    o.Store a(2), r.S
    Say "late method: " & a(2) & " " & r.S
    k.Count = 3
    Fill 25, k.Count
    Say "field of an object: " & k.Count
    Say "class: " & k.Inside
    Dim n As Variant
    SetNew n
    Say "Set: " & TypeName(n) & " " & n.Count
    Set k = Nothing
    SetNew k
    Say "Set, of a class: " & k.Count
    Set o = Nothing
    SetNew o
    Say "Set, As Object: " & TypeName(o) & " " & o.Count
End Sub

Private Sub Errors()
    Dim L As Long, I As Integer, S As String
    On Error Resume Next
    L = 1
    Fill "abc", L
    Say "text into a Long: " & Err.Number & " " & L
    Err.Clear
    I = 1
    Fill 40000, I
    Say "40000 into an Integer: " & Err.Number & " " & I
    Err.Clear
    S = "s"
    Fill Null, S
    Say "Null into a String: " & Err.Number & " " & S
    Err.Clear
    L = 1
    Failing L
    Say "failing: " & Err.Number & " " & L
End Sub

Private Function Week() As Date()
    Dim d() As Date
    ReDim d(1)
    Week = d
End Function

Private Sub Grow(D() As Date)
    ReDim Preserve D(3)
End Sub

Private Function Both(V As Variant) As String
    Both = TypeName(V) & " " & CDbl(V)
End Function

Private Function Never() As Date
End Function

Private Sub Arrays()
    Dim d(1 To 2) As Date, c(1, 1) As Currency, e() As Date, r As Rec
    Dim v As Variant, rs(1) As Rec, f() As Currency
    Say "Date: " & Both(d(1)) & " " & Both(d(1) + 1) & " " & (d(1) = 0) & _
        " " & IsEmpty(d(1)) & " " & VarType(d(2))
    Say "Currency: " & Both(c(1, 0)) & " " & Both(c(1, 0) + 1) & " [" & _
        c(1, 1) & "]"
    ReDim e(2)
    e(1) = 5
    ReDim Preserve e(4)
    Say "ReDim: " & Both(e(0)) & " " & Both(e(1)) & " " & Both(e(4))
    Grow e
    Say "by a procedure: " & UBound(e) & " " & Both(e(1)) & " " & Both(e(3))
    d(1) = 7
    Erase d
    Say "Erase: " & Both(d(1))
    e = Week()
    Say "from a function: " & Both(e(1))
    v = d
    Say "in a Variant: " & TypeName(v) & " " & VarType(v) & " " & Both(v(1))
    Say "record: " & Both(r.W) & " " & Both(r.C) & " " & Both(r.Days(1))
    ReDim r.Costs(1)
    Say "array of a record: " & Both(r.Costs(1))
    Say "records: " & Both(rs(1).W) & " " & Both(rs(1).Days(2))
    ReDim gCosts(1)
    Say "module: " & Both(gDays(2)) & " " & Both(gCosts(0))
    Say "function: " & Both(Never())
    ReDim f(1)
    f(0) = "1.25"
    f(1) = f(0) + f(1)
    Say "sum: " & Both(f(1))
    For Each v In d
        Say "  " & Both(v)
    Next
End Sub

Public Sub Main()
    Scalars
    Places
    Errors
    Arrays
End Sub
