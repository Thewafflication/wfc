Attribute VB_Name = "MainMod"
Option Explicit
' A procedure that calls itself shares its Static variables with the call
' that is still running: the inner call sees what the outer one wrote, and
' the outer one sees what the inner call wrote once it returns. Covered: a
' Static scalar, a Static array, a Static Function (all of its locals
' static), a Static of a Property Get, mutual recursion, and a class whose
' Static variables belong to each instance. The expected output is that of
' Visual Basic 6 (there Say writes to a file).

Sub Say(ByVal s As String)
    Print s
End Sub

Function Depth() As Long
    Static n As Long
    n = n + 1
    If n < 5 Then Depth = Depth() Else Depth = n
End Function

Sub Walk()
    Static n As Integer
    n = n + 1
    If n < 3 Then Walk
    n = n + 10
    Say "walk " & n
End Sub

Sub Fill(ByVal k As Long)
    Static a(1 To 4) As Long
    Static i As Long
    Dim j As Long, s As String
    i = i + 1
    a(i) = k
    If i < 4 Then Fill k * 2
    a(1) = a(1) + 1
    For j = 1 To 4
        s = s & " " & a(j)
    Next
    Say "fill" & s
End Sub

Static Function Count() As Long
    Dim n As Long
    Dim t As String
    n = n + 1
    t = t & n
    If n < 4 Then Count = Count() Else Count = n * 100
    Count = Count + Len(t)
    t = t & "."
End Function

Static Function Trail() As String
    Dim t As String
    t = t & "x"
    If Len(t) < 3 Then Trail = Trail() & "-" & t Else Trail = t
End Function

Property Get Level(ByVal k As Long) As Long
    Static n As Long
    n = n + k
    If n < 10 Then Level = Level(k) Else Level = n
End Property

Function Ping() As Long
    Static n As Long
    n = n + 1
    If n < 6 Then Ping = Pong() Else Ping = n
End Function

Function Pong() As Long
    Pong = Ping()
End Function

Sub Main()
    Dim a As Counter, b As Counter
    Say "depth " & Depth()
    Say "depth again " & Depth()
    Walk
    Fill 1
    Say "count " & Count()
    Say "trail " & Trail()
    Say "level " & Level(3)
    Say "level again " & Level(1)
    Say "ping " & Ping()
    Set a = New Counter
    Set b = New Counter
    Say "a deep " & a.Deep()
    Say "a deep again " & a.Deep()
    Say "b deep " & b.Deep()
    Set a.Other = b
    Say "a cross " & a.Cross()
    Say "b cross " & b.Cross()
    Say "a size " & a.Size
    Say "b size " & b.Size
    Say "a size again " & a.Size
End Sub
