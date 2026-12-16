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
    Interfaces e
End Sub
' The second interface of Cart: a variable As IShape holds that one.
Private Sub Interfaces(ByVal c As Shop.Cart)
    Dim s As IShape, o As Object, v As Variant, back As Shop.Cart
    Print "IShape"
    Set s = c
    Print s.Area(3); s.Sides
    s.Sides = 5
    Dim w As Single
    w = 1.5
    Print s.Area(w); w
    Set back = New Shop.Cart
    Print s Is c; c Is s; s Is back
    ' Another variable keeps the interface it is given.
    Set o = s
    Set v = s
    Print o.Area(4); v.Area(5); o Is c; TypeName(s)
    On Error Resume Next
    Print o.Owner
    Print Err.Number; Err.Description
    Err.Clear
    Set back = o
    Print back.Owner; TypeOf s Is Shop.Cart; TypeOf c Is IShape
    ' An object without the interface: the variable keeps what it has.
    Set o = c.MakeItem("thing")
    Print TypeOf o Is IShape
    Set s = o
    Print Err.Number; Err.Description; s.Area(6)
    Err.Clear
    Print AreaOf(o)
    Print Err.Number
    Err.Clear
    ' A parameter of the interface takes the class, by reference too.
    Print AreaOf(c); AreaRef(c); c.Owner
    Dim shapes(1) As IShape, list As New Collection
    Set shapes(1) = c
    Print shapes(1).Area(7); ShapeOf(c).Area(8)
    list.Add c
    For Each s In list
        Print s.Area(9)
    Next
    With s
        .Sides = 1
        Print .Sides
    End With
    ' A variable of the interface goes to the DLL as that interface.
    Print c.Options(1, "b", , , , , shapes(1))
    Print Err.Number
End Sub
Private Function AreaOf(ByVal s As IShape) As Double
    AreaOf = s.Area(10)
End Function
Private Function AreaRef(s As IShape) As Double
    AreaRef = s.Area(11)
End Function
Private Function ShapeOf(ByVal o As Object) As IShape
    Set ShapeOf = o
End Function
