' Variants assigned from Variants, through ByRef parameters and a ParamArray.
' The output is that of Visual Basic 6.
Private gLast As Variant

Private Sub PutIn(V As Variant, ByVal X As Variant)
    V = X
End Sub

Private Sub Swap(A As Variant, B As Variant)
    Dim T As Variant
    T = A
    A = B
    B = T
End Sub

Private Function Larger(ByVal A As Variant, ByVal B As Variant) As Variant
    If A > B Then Larger = A Else Larger = B
End Function

Private Sub Fill(ByVal X As Variant, ParamArray P())
    Dim i As Long
    For i = 0 To UBound(P)
        P(i) = X
        gLast = P(i)
    Next
End Sub

Private Sub Failing(V As Variant)
    V = 50
    Err.Raise 1000
End Sub

Sub Main()
    Dim L As Long, I As Integer, B As Byte, F As Boolean, G As Single
    Dim D As Double, S As String, X As String * 4, V As Variant, W As Variant
    PutIn L, "12": PutIn I, 13.6: PutIn B, "200": PutIn F, 5
    PutIn G, 1.5: PutIn D, "2.25": PutIn S, 14: PutIn X, "abcdef"
    Print L & " " & I & " " & B & " " & F
    Print G & " " & D & " " & S & " [" & X & "]"
    V = "text": W = V: V = 3
    Print V & " " & W
    Swap V, W
    Print V & " " & W
    Swap L, I
    Print L & " " & I
    Print Larger(2, 10) & " " & Larger("b", "a")
    Fill 7, L, S, V
    Print L & " " & S & " " & V & " " & gLast
    W = Null
    PutIn V, W
    Print IsNull(V) & " [" & V & "]"
    PutIn V, Empty
    Print IsEmpty(V) & " [" & V & "]"
    On Error Resume Next
    PutIn I, 40000
    Print Err.Number & " " & I
    Err.Clear
    PutIn B, 300
    Print Err.Number & " " & B
    Err.Clear
    PutIn L, "abc"
    Print Err.Number & " " & L
    Err.Clear
    PutIn S, Null
    Print Err.Number & " " & S
    Err.Clear
    Failing L
    Print Err.Number & " " & L
End Sub
