Attribute VB_Name = "MainMod"
Option Explicit
' A statement that starts with a function of the program and goes on with a
' member of the object it returns: Made.Add 5, Bx.Prop = 1, Set Bx.Obj = x,
' BxN(3).Prop = 1, Call Bx.Run(1), also a function of a class inside the
' class. Inside the function its bare name is its result and Name(...) calls
' it again. The expected output is that of Visual Basic 6 (there Say writes
' to a file).
Dim c As Collection
Dim n As Integer
Dim b As Box

Sub Say(ByVal s As String)
    Print s
End Sub

Function Made() As Object
    If c Is Nothing Then Set c = New Collection
    Set Made = c
End Function

Function Vr() As Variant
    If c Is Nothing Then Set c = New Collection
    Set Vr = c
End Function

Function Bx() As Box
    If b Is Nothing Then Set b = New Box
    Set Bx = b
End Function

Function BxN(ByVal i As Integer) As Box
    If b Is Nothing Then Set b = New Box
    b.Index = i
    Set BxN = b
End Function

Function Self() As Object
    Set Self = New Collection
    Self.Add 7
    Self.Add 8
End Function

Function SelfBox() As Box
    Set SelfBox = New Box
    SelfBox.Prop = 3
    Set SelfBox.Obj = New Collection
    SelfBox.Obj.Add 4
    SelfBox.Run 5
    SelfBox.Child.Prop = 6
End Function

Function Rec(ByVal n As Integer) As Box
    Set Rec = New Box
    Rec.Prop = n
    If n > 0 Then Rec(n - 1).Prop = 99
    If n > 0 Then Rec(n - 1).Run n
End Function

Function Nob() As Object
End Function

Function NumV() As Variant
    NumV = 3
End Function

Function Deep() As Object
    n = n + 1
    Set Deep = New Collection
    Deep.Add n
    If n < 3 Then Deep().Add 100
End Function

Sub Main()
    Dim r As Box, o As Object
    Made.Add 5
    Made().Add 6
    Made.Add Item:=7
    Vr.Add 9
    Say c.Count
    Bx.Prop = 10
    Say b.Prop
    Bx().Prop = 11
    Say b.Prop
    Let Bx.Prop = 12
    Say b.Prop
    Set Bx.Obj = New Collection
    Bx.Obj.Add 1
    Bx.Obj.Add 2, "k"
    Say b.Obj.Count
    BxN(3).Prop = 13
    Say b.Prop & " " & b.Index
    Set BxN(4).Obj = Nothing
    Say (b.Obj Is Nothing) & " " & b.Index
    Bx.Child.Prop = 14
    Say b.Child.Prop
    Bx.Child.Run 15
    Bx.Run 16
    Bx.Run (17)
    Bx.Twice 1, 2
    Call Bx.Run(18)
    Call Made.Add(19)
    Bx.Mine.Prop = 30
    Say b.Child.Prop
    If b.Index > 0 Then Bx.Prop = 31: Bx.Run 32
    Say Self.Count
    Set r = SelfBox
    Say r.Prop & " " & r.Obj.Count & " " & r.Child.Prop
    Set r = Rec(2)
    Say r.Prop
    Bx.Test
    Say c.Count
    MainMod.Made.Add 1
    Say c.Count
    Set o = Deep()
    Say o.Count
    Set o = b.Again()
    Say o.Count & " " & b.Index
    On Error Resume Next
    Nob.Add 1
    Say Err.Number
    Err.Clear
    Set Nob.Item = Nothing
    Say Err.Number
    Err.Clear
    NumV.Add 1
    Say Err.Number
    Err.Clear
End Sub
