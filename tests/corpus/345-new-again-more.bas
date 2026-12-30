Attribute VB_Name = "NMoreTest"
Option Explicit
Private Cs(1) As New Collection
Private Function None() As XItem
End Function
Private Sub Take(c As XItem, ByVal o As Object, v As Variant)
    Say "take " & (c Is Nothing) & " " & (o Is Nothing) & " " & TypeName(v)
End Sub
Private Sub Lose(c As XItem)
    Set c = Nothing
    Say "lose " & (c Is Nothing)
End Sub
Private Sub Statics()
    Static f(1) As New StdFont, g() As New XItem, n As Long
    n = n + 1
    If n = 1 Then ReDim g(1)
    g(1).V = g(1).V + n
    Say "statics " & f(1).Bold & " " & g(1).V
    f(1).Bold = True
    If n = 2 Then Set f(1) = Nothing: Erase g: ReDim g(2)
End Sub
Public Sub TestMore()
    Dim m As NMore, a(1 To 2) As New XItem, i As Long, x As New XItem, e() As New XItem
    Set m = New NMore
    Say "more " & m.Counted & " " & m.Counted & " " & m.Counted & " " & m.Counted
    m.Records
    m.Late
    Take a(1), a(2), a(1)
    Set a(1) = None()
    Say "none " & a(1).V
    Lose a(1)
    Say "lost " & (a(1) Is Nothing)
    Lose x
    Say "lost2 " & (x Is Nothing)
    Cs(1).Add 3, "k"
    Say "cs " & Cs(1)("k") & " " & Cs(1)(1) & " " & Cs(0).Count
    For i = 1 To 2
        Set a(i) = Nothing
        If a(i).V = 0 Then a(i).V = i
    Next
    Say "loop " & a(1).V & a(2).V
    Statics
    Statics
    Statics
    ReDim e(1 To 2)
    e(1).Name = "one"
    ReDim Preserve e(1 To 3)
    e(3).Name = "three"
    Say "names " & e(1).Name & e(2).Name & e(3).Name
    If False Then
        a(1) = 4
        a(1).V = 3
        a(1).Name = "x"
    End If
    On Error Resume Next
    i = 3
    Set a(i) = Nothing
    Say "err " & Err.Number
End Sub
