' LSet of one record to another of a different type copies the bytes of the
' first into the second, as many as both have (measured under Visual Basic 6).
Private Type D8
    V As Double
End Type
Private Type L2
    A As Long
    B As Long
End Type
Private Type M1
    X As Byte
    Y As Integer
    Z As Byte
    W As Long
    S As Single
End Type
Private Type B20
    B(0 To 19) As Byte
End Type
Private Type Inner
    P As Integer
    Q As Long
End Type
Private Type Nest
    K As Byte
    N As Inner
    F As String * 3
    C As Currency
End Type
Private Type B64
    B(0 To 39) As Byte
End Type
Private Type FS
    T As String * 5
End Type
Private Type FL
    G As Boolean
    H As Date
    I(1) As Inner
End Type
Sub Main()
    Dim D As D8, L As L2, M As M1, B As B20, N As Nest, G As B64, F As FS, H As FL
    Dim I As Long, S As String
    D.V = 1.5
    LSet L = D
    Print L.A; L.B
    L.A = 1: L.B = 2
    LSet D = L
    Print D.V
    M.X = 1: M.Y = 515: M.Z = 4: M.W = 84281096: M.S = 1.25
    For I = 0 To 19: B.B(I) = 99: Next
    LSet B = M
    S = "": For I = 0 To 19: S = S & " " & B.B(I): Next: Print S
    For I = 0 To 19: B.B(I) = I + 1: Next
    LSet M = B
    Print M.X; M.Y; M.Z; M.W; M.S
    N.K = 7: N.N.P = -2: N.N.Q = 65537: N.F = "ab": N.C = 1.0001
    For I = 0 To 39: G.B(I) = 99: Next
    LSet G = N
    S = "": For I = 0 To 39: S = S & " " & G.B(I): Next: Print S
    LSet F = N
    For I = 1 To 5: Print AscW(Mid$(F.T, I, 1));: Next: Print
    For I = 0 To 39: G.B(I) = I * 2 Mod 70: Next
    LSet N = G
    Print N.K; N.N.P; N.N.Q; N.C; AscW(N.F); AscW(Mid$(N.F, 3, 1)); Len(N.F)
    H.G = True: H.H = 2.5: H.I(0).P = 3: H.I(1).Q = 4
    For I = 0 To 39: G.B(I) = 99: Next
    LSet G = H
    S = "": For I = 0 To 39: S = S & " " & G.B(I): Next: Print S
    LSet H = G
    Print H.G; CInt(H.G); CDbl(H.H); H.I(0).P; H.I(1).Q
    Print Len(M); LenB(M); Len(N); LenB(N); Len(H); LenB(H)
End Sub
