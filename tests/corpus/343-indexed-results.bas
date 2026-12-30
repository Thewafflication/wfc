Attribute VB_Name = "PM"
Private keep As Variant
Private kc As Collection
Private s0 As String
Public Function Arr() As Variant
    Print "arr"
    Arr = Array(10, 20, Array(1, 2))
End Function
Public Function KColl() As Collection
    Set KColl = kc
End Function
Public Function NoObj() As Collection
End Function
Public Function Obj() As Object
    Set Obj = kc
End Function
Public Property Get PV() As Variant
    PV = Array(5, 6)
End Property
Public Property Let N(Optional ByVal a As Long = 3, Optional ByVal b As String = "bb", ByVal v As Variant)
    s0 = s0 & "[" & a & b & v & "]"
End Property
Public Property Get N(Optional ByVal a As Long = 3, Optional ByVal b As String = "bb") As Variant
    N = a & b
End Property
Public Property Set Ob(Optional ByVal a As Long = 3, ByVal v As Object)
    s0 = s0 & "{" & a & TypeName(v) & "}"
End Property
Public Property Let ByR(Optional a As Long = 3, v As Long)
    a = a + 1
    v = v + 1
    s0 = s0 & "<" & a & v & ">"
End Property
Sub Main()
    Dim i As Long, x As Variant, q As Long
    Set kc = New Collection
    kc.Add New Collection, "a"
    kc.Add 7
    If i = 1 Then Arr(1) = 5
    If i = 1 Then
        Arr(1) = 6
        KColl(1).Add 1
        x = Arr(1)
        x = KColl(1).Count
        N(b:="x") = 1
        N = 2
        Set Ob = kc
        Set Arr(1) = kc
    End If
    Arr(0) = 1
    Set Arr(0) = kc
    Arr(2)(0) = 3
    KColl(1).Add "in"
    KColl("a").Add "in2"
    Call KColl(1).Add("in3")
    Print KColl(1).Count; KColl(1)(2); Obj(1)(3); PV(1); PV()(0)
    For Each x In KColl(1)
        Print x;
    Next
    Print
    N(b:="x") = 1
    N(5) = 2
    N(b:="y", a:=6) = 3
    N = N & "!"
    PM.N = 4
    PM.N(8) = 5
    Set Ob = kc
    Set Ob(4) = kc
    Set PM.Ob = Nothing
    i = 10: q = 20
    ByR(i) = q
    ByR = q
    Print s0; i; q
    On Error Resume Next
    x = 0
    x = NoObj(1): Print Err.Number: Err.Clear
    x = KColl(9): Print Err.Number: Err.Clear
    x = KColl(2).Count: Print Err.Number: Err.Clear
    KColl(2).Add 1: Print Err.Number: Err.Clear
    NoObj(2).Add 1: Print Err.Number: Err.Clear
    x = Arr(7): Print Err.Number: Err.Clear
    Arr(7) = 1: Print Err.Number: Err.Clear
End Sub
