Attribute VB_Name = "Main290"
Option Explicit
' A typed variable, array element or field of a record given to a ByRef Variant
' parameter, or to a parameter `As Any` of a DLL routine, takes what is left
' there. The expected output is that of the program built with Visual Basic 6
' (with Say writing to a file).
Private Declare Sub CopyAny Lib "kernel32" Alias "RtlMoveMemory" _
    (Target As Any, Source As Any, ByVal Size As Long)
Private Declare Function CopyText Lib "kernel32" Alias "lstrcpyA" _
    (ByVal Target As String, ByVal Source As String) As Long
Private Declare Sub CopyLong Lib "kernel32" Alias "RtlMoveMemory" _
    (Target As Long, Source As Long, ByVal Size As Long)

Private Type Inner
    Z As Long
End Type
Private Type Rec
    L As Long
    I As Integer
    B As Byte
    F As Boolean
    G As Single
    D As Double
    C As Currency
    W As Date
    S As String
    V As Variant
    X As String * 4
    A(1 To 2) As Long
    N As Inner
End Type
Private gLong As Long
Private gText As String
Private gRec As Rec
Private gCalls As Long

Public Sub Say(ByVal S As String)
    Print S
End Sub

Public Sub PutIn(V As Variant, ByVal X As Variant)
    V = X
End Sub

Private Sub Twice(A As Variant, B As Variant)
    A = A * 2
    B = B & "!"
End Sub

Private Sub Through(V As Variant, ByVal X As Variant)
    PutIn V, X
End Sub

Private Sub AddText(S As String)
    S = S & "!"
End Sub

Private Sub Shorten(S As String)
    S = Left$(S, 1)
End Sub

Private Sub Opt(Optional V As Variant)
    If IsMissing(V) Then Say "  missing" Else V = V + 1
End Sub

Private Sub Failing(V As Variant)
    V = 50
    Err.Raise 1000
End Sub

Private Sub Kinds(V As Variant)
    Say "  " & TypeName(V) & " " & VarType(V)
End Sub

Private Function NextIndex() As Long
    gCalls = gCalls + 1
    NextIndex = 1
End Function

Private Function Day0(ByVal W As Date) As String
    Day0 = Year(W) & "-" & Month(W) & "-" & Day(W)
End Function

Private Sub Variables()
    Dim L As Long, I As Integer, B As Byte, F As Boolean, G As Single
    Dim D As Double, C As Currency, W As Date, S As String, V As Variant
    Dim X As String * 4, O As Object
    PutIn L, "12"
    PutIn I, 13.6
    PutIn B, "200"
    PutIn F, 5
    PutIn G, 1.5
    PutIn D, "2.25"
    PutIn C, "3.125"
    PutIn W, "1/2/2003"
    PutIn S, 14
    PutIn V, 15
    Say "variables: " & L & " " & I & " " & B & " " & F & " " & G & " " & D & _
        " " & C & " " & Day0(W) & " " & S & " " & V
    PutIn X, "abcdefg"
    Say "fixed string: [" & X & "]"
    Shorten X
    Say "fixed string, As String: [" & X & "]"
    PutIn X, 7
    AddText X
    Say "fixed string, number: [" & X & "]"
    Kinds L: Kinds I: Kinds B: Kinds F: Kinds G: Kinds D: Kinds C: Kinds W
    Kinds S: Kinds V
    Call PutIn(L, 16)
    Say "Call: " & L
    PutIn (L), 17
    Say "parentheses: " & L
    PutIn L + 0, 18
    Say "expression: " & L
    Twice L, S
    Say "twice: " & L & " " & S
End Sub

Private Sub Errors()
    Dim L As Long, I As Integer, S As String
    On Error Resume Next
    L = 1
    PutIn L, "abc"
    Say "text into a Long: " & Err.Number & " " & L
    Err.Clear
    I = 1
    PutIn I, 40000
    Say "40000 into an Integer: " & Err.Number & " " & I
    Err.Clear
    L = 1
    PutIn L, Null
    Say "Null into a Long: " & Err.Number & " " & L
    Err.Clear
    S = "s"
    PutIn S, Null
    Say "Null into a String: " & Err.Number & " " & S
    Err.Clear
    L = 1
    PutIn L, Empty
    Say "Empty into a Long: " & Err.Number & " " & L
    Err.Clear
    L = 1
    Failing L
    Say "failing: " & Err.Number & " " & L
    Err.Clear
    L = 1
    Twice L, L
    Say "the same twice: " & Err.Number & " " & L
End Sub

Private Sub Places()
    Dim a(1 To 3) As Long, t() As String, r As Rec, rs(1 To 2) As Rec
    Dim k As Keeper, o As Object, w(1 To 2) As Date, x(1 To 2) As String * 4
    ReDim t(2)
    PutIn a(2), "21"
    PutIn t(1), 22
    Say "elements: " & a(2) & " " & t(1)
    gCalls = 0
    PutIn a(NextIndex()), 23
    Say "index: " & a(1) & " " & gCalls
    PutIn r.L, "31"
    PutIn r.I, 32
    PutIn r.B, 33
    PutIn r.F, 1
    PutIn r.G, 3.5
    PutIn r.D, 3.25
    PutIn r.C, 34
    PutIn r.W, "1/2/2004"
    PutIn r.S, 35
    PutIn r.V, 36
    PutIn r.X, "wxyz1"
    PutIn r.A(2), 37
    PutIn r.N.Z, 38
    Say "record: " & r.L & " " & r.I & " " & r.B & " " & r.F & " " & r.G & _
        " " & r.D & " " & r.C & " " & Day0(r.W) & " " & r.S & " " & r.V & _
        " " & r.X & " " & r.A(2) & " " & r.N.Z
    Shorten r.X
    Say "record, As String: [" & r.X & "]"
    PutIn rs(2).L, 41
    With rs(2)
        PutIn .S, 42
    End With
    Say "records: " & rs(2).L & " " & rs(2).S
    PutIn gLong, 43
    PutIn gText, 44
    PutIn gRec.L, 45
    Say "module: " & gLong & " " & gText & " " & gRec.L
    Through r.L, 46
    Say "through: " & r.L
    Opt r.L
    Opt
    Say "optional: " & r.L
    Set k = New Keeper
    k.Store r.L, 47
    Say "method: " & r.L
    k.Store a(3), 48
    Say "method, element: " & a(3)
    Set o = k
    o.Store r.L, 49
    Say "late method: " & r.L
    o.Store rs(1).S, 50
    o.Store r.D, "5.5"
    Say "late method, fields: " & rs(1).S & " " & r.D
    PutIn w(1), "3/4/2005"
    PutIn w(1), w(1) + 1
    PutIn x(1), "long text"
    PutIn x(2), 8
    Say "dates, fixed strings: " & Day0(w(1)) & " [" & x(1) & "] [" & x(2) & "]"
    Say "class: " & k.Inside
End Sub

Private Sub Routines()
    Dim L As Long, a(1 To 2) As Long, r As Rec, rs(1 To 2) As Rec
    Dim d(1 To 2) As Double, t(1 To 2) As String, n As Long
    CopyAny L, 51&, 4
    CopyAny a(2), 52&, 4
    CopyAny r.L, 53&, 4
    CopyAny r.I, 54, 2
    CopyAny r.D, 5.5, 8
    CopyAny r.A(2), 55&, 4
    CopyAny r.N.Z, 56&, 4
    CopyAny rs(2).L, 57&, 4
    CopyAny gRec.L, 58&, 4
    CopyAny d(2), 6.5, 8
    Say "Any: " & L & " " & a(2) & " " & r.L & " " & r.I & " " & r.D & " " & _
        r.A(2) & " " & r.N.Z & " " & rs(2).L & " " & gRec.L & " " & d(2)
    With rs(1)
        CopyAny .L, 59&, 4
    End With
    Say "With: " & rs(1).L
    CopyLong r.L, rs(1).L, 4
    CopyLong a(1), r.L, 4
    Say "ByRef Long: " & r.L & " " & a(1)
    r.S = "12345"
    t(1) = "12345"
    r.X = "1234"
    n = CopyText(r.S, "abc")
    n = CopyText(t(1), "abc")
    n = CopyText(r.X, "ab")
    Say "ByVal String: " & Replace(r.S, Chr$(0), ".") & " " & _
        Replace(t(1), Chr$(0), ".") & " " & Replace(r.X, Chr$(0), ".")
    CopyAny n, r.L, 4
    Say "source: " & n
End Sub

Public Sub Main()
    Variables
    Errors
    Places
    Routines
End Sub
