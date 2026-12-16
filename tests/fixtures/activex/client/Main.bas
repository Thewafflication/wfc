Attribute VB_Name = "MainMod"
Option Explicit
Public Sub Main()
    Dim late As Object
    Set late = CreateObject("Shop.Cart")
    Print late.Add("x", 2.5); late.Total
    Dim n As Long, s As String, v As Variant, i As Integer, b As Boolean, d As Date, c As Currency
    n = 1: s = "q": v = 5: i = 3: b = True: c = 2
    late.Bump n, s, v, i, b, d, c
    Print n; s; v; i; b; c
    On Error Resume Next
    late.Fail 1000
    Print Err.Number; Err.Source; "|"; Err.Description
    Err.Clear
    late.Div
    Print Err.Number; Err.Source; "|"; Err.Description
    Err.Clear
    late.Nope
    Print Err.Number; Err.Description
    On Error GoTo 0
    Dim e As Shop.Cart
    Set e = New Shop.Cart
    e.Owner = "Me"
    Print e.Owner; e.Add("y", Qty:=3); e.Total
    Dim w As New Watcher
    w.Run
    Print e.Log
    Dim it As Item
    Set it = e.MakeItem("thing")
    Print it.Name
    Print Join(e.Names, ",")
    Print e.Sum(1, 2, 3.5)
    Dim each1 As Variant
    For Each each1 In e
        Print each1;
    Next
    Print
End Sub
