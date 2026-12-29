Attribute VB_Name = "Main102"
Option Explicit
' An element of an array given ByRef to a routine of a DLL is a place in the
' memory of the array: the routine reaches the elements after it. So for
' arrays of records, arrays inside a record and arrays of more dimensions,
' where the first index runs fastest in memory. What is printed here was
' measured with Visual Basic 6.
Private Type Pt
    X As Long
    Y As Long
End Type
Private Type Small
    B As Byte
    I As Integer
    G As Single
End Type
Private Type Wide
    I As Integer
    D As Double
End Type
Private Type Flags
    B As Byte
    F As Boolean
End Type
Private Type Price
    F As Boolean
    C As Currency
    T As Date
End Type
Private Type Holder
    Before As Long
    L(0 To 4) As Long
    After As Long
    N(1 To 4) As Integer
    B(0 To 5) As Byte
    G(0 To 2) As Single
    D(0 To 2) As Double
    C(0 To 2) As Currency
    P(0 To 2) As Pt
    F(0 To 2) As Boolean
    Dyn() As Long
    DynG() As Single
    DynP() As Pt
    Grid() As Integer
    Name As String
End Type
Private Type Nest
    Tag As Long
    H As Holder
End Type
Private Declare Sub CopyAny Lib "kernel32" Alias "RtlMoveMemory" (Target As Any, Source As Any, ByVal Size As Long)
Private Declare Sub CopyLong Lib "kernel32" Alias "RtlMoveMemory" (Target As Long, Source As Long, ByVal Size As Long)
Private Declare Sub CopySingle Lib "kernel32" Alias "RtlMoveMemory" (Target As Single, Source As Single, ByVal Size As Long)
Private Declare Sub CopyDouble Lib "kernel32" Alias "RtlMoveMemory" (Target As Double, Source As Double, ByVal Size As Long)
Private Declare Sub CopyPt Lib "kernel32" Alias "RtlMoveMemory" (Target As Pt, Source As Pt, ByVal Size As Long)
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function SetViewportOrgEx Lib "gdi32" (ByVal hdc As Long, ByVal X As Long, ByVal Y As Long, old As Any) As Long
Private Declare Function LPtoDP Lib "gdi32" (ByVal hdc As Long, points As Pt, ByVal n As Long) As Long
Private pts() As Pt
Private fixedPts(1 To 4) As Pt
Private grid(0 To 2, 0 To 1) As Long
Private one As Holder
Private many() As Holder
Private calls As Long

Private Function Points(p() As Pt) As String
    Dim i As Long, s As String
    For i = LBound(p) To UBound(p)
        s = s & " " & p(i).X & "," & p(i).Y
    Next
    Points = s
End Function
Private Sub FillPoints(p() As Pt)
    Dim i As Long
    For i = LBound(p) To UBound(p)
        p(i).X = i * 10
        p(i).Y = i * 10 + 1
    Next
End Sub
Private Function Longs(h As Holder) As String
    Dim i As Long, s As String
    s = h.Before & ":"
    For i = 0 To 4
        s = s & " " & h.L(i)
    Next
    Longs = s & " :" & h.After
End Function
Private Sub FillHolder(h As Holder, ByVal n As Long)
    Dim i As Long
    h.Before = -1
    h.After = -2
    h.Name = "kept"
    ReDim h.Dyn(0 To 3)
    ReDim h.DynG(1 To 3)
    ReDim h.DynP(0 To 2)
    ReDim h.Grid(0 To 1, 0 To 2)
    For i = 0 To 4
        h.L(i) = n + i
    Next
    For i = 0 To 3
        h.N(i + 1) = n + i
        h.Dyn(i) = 100 + n + i
    Next
    For i = 0 To 5
        h.B(i) = n + i
        h.Grid(i Mod 2, i \ 2) = n + i
    Next
    For i = 0 To 2
        h.G(i) = n + i + 0.5
        h.D(i) = n + i + 0.25
        h.C(i) = n + i + 0.125
        h.P(i).X = n + i
        h.P(i).Y = -n - i
        h.DynG(i + 1) = n + i + 0.75
        h.DynP(i).X = 2 * n + i
        h.DynP(i).Y = -2 * n - i
    Next
End Sub
Private Function NextIndex() As Long
    calls = calls + 1
    NextIndex = 1
End Function
Private Function Changing(ByVal size As Long) As Long
    pts(2).X = 77
    Changing = size
End Function

Private Sub Records()
    Dim local1(0 To 3) As Pt, dc As Long, n As Long, l(0 To 3) As Long
    ReDim pts(0 To 3)
    FillPoints pts
    dc = CreateCompatibleDC(0)
    SetViewportOrgEx dc, 100, 200, ByVal 0&
    n = LPtoDP(dc, pts(0), 4)
    Print "all:"; Points(pts)
    LPtoDP dc, pts(2), 2
    Print "from the third:"; Points(pts)
    FillPoints fixedPts
    LPtoDP dc, fixedPts(2), 2
    Print "fixed:"; Points(fixedPts)
    FillPoints local1
    LPtoDP dc, local1(1), 2
    Print "local:"; Points(local1)
    DeleteDC dc
    CopyAny local1(0), pts(1), 24
    Print "As Any:"; Points(local1)
    CopyPt pts(1), pts(0), 24
    Print "one array twice:"; Points(pts)
    CopyAny l(0), fixedPts(3), 16
    Print "to numbers:"; l(0); l(1); l(2); l(3)
    CopyAny fixedPts(1), l(1), 12
    Print "from numbers:"; Points(fixedPts)
    CopyPt pts(NextIndex()), fixedPts(1), 16
    Print "index once:"; Points(pts); calls
    CopyPt pts(0), fixedPts(1), Changing(8)
    Print "changed by an argument:"; Points(pts)
End Sub

Private Sub Layout()
    Dim s(0 To 2) As Small, b(0 To 23) As Byte, i As Long
    For i = 0 To 2
        s(i).B = i + 1
        s(i).I = 256 * i + 7
        s(i).G = i + 0.5
    Next
    CopyAny b(0), s(0), 24
    For i = 0 To 23
        If i Mod 8 <> 1 Then Print b(i);
    Next
    Print
    b(8) = 99
    b(16) = 98
    CopyAny s(0), b(0), 24
    Print "back:"; s(0).B; s(1).B; s(2).B; s(2).I; s(2).G
End Sub

Private Sub InRecords()
    Dim h As Holder, n As Nest, l(0 To 4) As Long, i As Long
    Dim t(0 To 2) As Integer, g(0 To 2) As Single, d(0 To 2) As Double
    Dim c(0 To 2) As Currency, b(0 To 5) As Byte, p(0 To 2) As Pt
    FillHolder h, 1
    FillHolder one, 20
    FillHolder n.H, 40
    CopyAny l(0), h.L(1), 16
    Print "read:"; l(0); l(1); l(2); l(3); l(4)
    CopyLong h.L(2), one.L(0), 12
    Print "write: "; Longs(h)
    CopyAny h.L(0), h.L(1), 16
    Print "one array twice: "; Longs(h)
    CopyAny n.H.L(1), l(0), 8
    Print "nested: "; Longs(n.H); n.Tag; " "; n.H.Name
    CopyAny t(0), h.N(2), 6
    Print "Integer:"; t(0); t(1); t(2)
    CopyAny b(1), h.B(1), 5
    Print "Byte:"; b(0); b(1); b(5)
    CopySingle g(0), h.G(1), 8
    Print "Single:"; g(0); g(1); g(2)
    CopyDouble h.D(1), one.D(0), 16
    Print "Double:"; h.D(0); h.D(1); h.D(2)
    CopyAny c(1), h.C(1), 16
    Print "Currency:"; c(0); c(1); c(2)
    CopyPt h.P(1), one.P(0), 16
    Print "records:"; h.P(0).X; h.P(1).X; h.P(1).Y; h.P(2).X; h.P(2).Y
    CopyAny h.Dyn(1), one.Dyn(0), 12
    Print "dynamic:"; h.Dyn(0); h.Dyn(1); h.Dyn(2); h.Dyn(3)
    CopyAny g(0), h.DynG(2), 8
    Print "dynamic Single:"; g(0); g(1); g(2)
    CopyPt h.DynP(0), h.DynP(1), 16
    Print "dynamic records:"; h.DynP(0).X; h.DynP(1).X; h.DynP(1).Y; h.DynP(2).X
    CopyAny t(0), h.Grid(1, 0), 6
    Print "grid:"; t(0); t(1); t(2)
    ReDim many(0 To 1)
    FillHolder many(1), 60
    i = 1
    CopyAny many(i).L(3), many(i).L(0), 8
    CopyAny many(NextIndex()).N(1), t(0), 6
    Print "in an array: "; Longs(many(1)); many(1).N(1); many(1).N(3); many(1).N(4); calls
    With many(1)
        CopyAny .L(0), .L(3), 8
        CopyAny .Dyn(0), .Dyn(2), 8
        Print "With: "; Longs(many(1)); .Dyn(0); .Dyn(1); .Dyn(2); " "; .Name
        With .P(1)
            CopyAny .X, many(1).P(2), 4
        End With
        CopyAny p(0), .P(0), 24
        Print Points(p)
    End With
End Sub

Private Sub Dimensions()
    Dim l(0 To 5) As Long, i As Long, j As Long, k As Long
    Dim c(1 To 2, 1 To 2, 1 To 2) As Integer, t(0 To 7) As Integer
    Dim p() As Pt, d() As Double, e(0 To 3) As Double
    For i = 0 To 2
        For j = 0 To 1
            grid(i, j) = 10 * i + j
        Next
    Next
    CopyAny l(0), grid(0, 0), 24
    Print "columns first:"; l(0); l(1); l(2); l(3); l(4); l(5)
    CopyAny l(0), grid(1, 0), 12
    Print "from (1, 0):"; l(0); l(1); l(2)
    l(0) = 7: l(1) = 8: l(2) = 9
    CopyLong grid(2, 0), l(0), 12
    Print "write:"; grid(0, 0); grid(1, 0); grid(2, 0); grid(0, 1); grid(1, 1); grid(2, 1)
    CopyAny grid(0, 1), grid(0, 0), 12
    Print "one array twice:"; grid(0, 0); grid(1, 0); grid(2, 0); grid(0, 1); grid(1, 1); grid(2, 1)
    For i = 1 To 2: For j = 1 To 2: For k = 1 To 2
        c(i, j, k) = 100 * i + 10 * j + k
    Next: Next: Next
    CopyAny t(0), c(1, 1, 1), 16
    Print "three:"; t(0); t(1); t(2); t(3); t(4); t(5); t(6); t(7)
    CopyAny c(2, 1, 2), t(0), 6
    Print c(1, 1, 2); c(2, 1, 2); c(1, 2, 2); c(2, 2, 2); c(2, 2, 1)
    ReDim p(0 To 1, 1 To 2)
    For i = 0 To 1: For j = 1 To 2
        p(i, j).X = 10 * i + j
        p(i, j).Y = -p(i, j).X
    Next: Next
    CopyAny l(0), p(1, 1), 24
    Print "records:"; l(0); l(1); l(2); l(3); l(4); l(5)
    CopyPt p(0, 1), p(1, 1), 16
    Print p(0, 1).X; p(1, 1).X; p(0, 2).X; p(1, 2).X
    ReDim d(0 To 1, 0 To 1)
    d(0, 0) = 0.5: d(1, 0) = 1.5: d(0, 1) = 2.5: d(1, 1) = 3.5
    CopyAny e(0), d(0, 0), 32
    Print "Double:"; e(0); e(1); e(2); e(3)
End Sub

' A place in the array beside the array itself: both keep what was written.
Private Sub Both()
    ReDim pts(0 To 1)
    FillPoints pts
    CopyAny pts(1).Y, pts(0), 4
    CopyAny pts(0), pts(1).X, 4
    Print "beside a field:"; Points(pts)
End Sub

Private Sub Unset()
    Dim h As Holder, p() As Pt, g() As Long
    On Error Resume Next
    CopyAny h.Dyn(0), 1&, 4
    Print "no elements:"; Err.Number;
    Err.Clear
    CopyAny h.DynP(0), 1&, 4
    Print Err.Number;
    Err.Clear
    CopyAny h.L(5), 1&, 4
    Print Err.Number;
    Err.Clear
    ReDim g(0 To 1, 0 To 1)
    CopyAny g(0, 2), 1&, 4
    Print Err.Number
End Sub

Private Sub Kinds()
    Dim w(0 To 2) As Wide, v As Wide, h As Holder, i As Long
    Dim f(0 To 2) As Boolean, t(0 To 5) As Date, n(0 To 2) As Integer
    For i = 0 To 2
        w(i).I = i + 1
        w(i).D = i + 0.5
        t(i) = i + 0.25
    Next
    Print "size:"; LenB(w(0))
    CopyAny v, w(2), LenB(v)
    Print "to a variable:"; v.I; v.D
    CopyAny w(0), w(1), 2 * LenB(v)
    Print "Double inside:"; w(0).I; w(0).D; w(1).I; w(1).D; w(2).I; w(2).D
    n(1) = 1
    CopyAny f(0), n(0), 6
    CopyAny h.F(1), f(1), 4
    Print "Boolean: "; f(0); " "; f(1); " "; f(2); " "; h.F(0); " "; h.F(1); " "; h.F(2)
    CopyAny t(3), t(0), 24
    Print "Date:"; CDbl(t(3)); CDbl(t(4)); CDbl(t(5))
End Sub

Private Sub Mixtures()
    Dim f(0 To 2) As Flags, p(0 To 2) As Price, n(0 To 5) As Integer, i As Long
    For i = 0 To 2
        f(i).B = 200 + i
        f(i).F = (i = 1)
        p(i).F = (i <> 1)
        p(i).C = i + 0.0625
        p(i).T = i + 0.75
    Next
    CopyAny n(0), f(0), 3 * LenB(f(0))
    Print "flags:"; n(0) And 255; n(1); n(2) And 255; n(3); n(4) And 255; n(5)
    CopyAny f(0), f(1), 2 * LenB(f(0))
    Print "flags moved:"; f(0).B; " "; f(0).F; f(1).B; " "; f(1).F; f(2).B; " "; f(2).F
    CopyAny p(0), p(1), 2 * LenB(p(0))
    Print "prices moved: "; p(0).F; p(0).C; CDbl(p(0).T); " "; p(1).F; p(1).C; CDbl(p(1).T); LenB(p(0))
End Sub

Public Sub Main()
    Records
    Layout
    InRecords
    Dimensions
    Both
    Kinds
    Mixtures
    Unset
End Sub
