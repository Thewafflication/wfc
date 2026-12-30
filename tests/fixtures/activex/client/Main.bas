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
    Dim typed() As String
    typed = e.Names
    Print UBound(typed); typed(0); typed(1)
    typed = late.Names
    Print typed(1); typed(0)
    Print e.Sum(1, 2, 3.5)
    Dim each1 As Variant
    For Each each1 In e
        Print each1;
    Next
    Print
    Interfaces e
    Names
    ByName
End Sub
' Arguments given by name in late-bound calls.
Private Sub Names()
    Dim c As Object, n As Long, s As String
    Print "Names"
    Set c = CreateObject("Shop.Cart")
    Print c.Add(Qty:=2, Name:="n"); c.Total
    Print c.Add("p", Qty:=2, Price:=10); c.Total
    Print c.Add("o", , Qty:=3); c.Total
    Print c.Options(1, g:=c, d:="D"); c.Options(c:=False)
    c.Cell(Col:="x", Row:=3) = 4
    Print c.Total; c.Cell(Col:="x", Row:=6)
    n = 1: s = "q"
    c.Bump C:=5, D:=1, B:=True, I:=2, V:=3, S:=s, N:=n
    Print n; s
    On Error Resume Next
    Print c.Add("x", Nope:=1)
    Print Err.Number; Err.Description
    Err.Clear
    c.Cell(1, Nope:=2) = 3
    Print Err.Number
    Err.Clear
    Print c.Nope(Qty:=1)
    Print Err.Number
End Sub
' CallByName: the call type is exact, arguments go by reference, and an error
' has only its number.
Private Sub ByName()
    Dim c As Shop.Cart, o As Object, n As Long, s As String, i As Shop.IShape
    Print "CallByName"
    Set c = New Shop.Cart
    Print CallByName(c, "Add", vbMethod, "a", 2, 3); CallByName(c, "total", vbGet)
    Print CallByName(c, "Add", vbMethod, "a", , 2); c.Total
    CallByName c, "Total", vbLet, 7
    Print c.Total
    CallByName c, "Cell", vbLet, 2, "x", 3
    Print c.Total; CallByName(c, "Cell", vbGet, 4, "x")
    CallByName c, "Extra", vbLet, "text"
    Print CallByName(c, "Extra", vbGet)
    CallByName c, "Friend1", vbSet, c.MakeItem("it")
    Set o = CallByName(c, "Friend1", vbGet)
    Print o.Name
    n = 1: s = "q"
    CallByName c, "Bump", vbMethod, n, s, 3, 2, True, 1, 5
    Print n; s
    CallByName c, "Bump", vbMethod, (n), (s), 3, 2, True, 1, 5
    Print n; s
    Set i = c
    Print CallByName(i, "Area", vbMethod, 3)
    On Error Resume Next
    Print CallByName(i, "Add", vbMethod, "a")
    Print Err.Number; Err.Description
    Err.Clear
    Print CallByName(c, "Nope", vbMethod)
    Print Err.Number; Err.Description
    Err.Clear
    CallByName c, "Total", vbLet
    Print Err.Number; Err.Description
    Err.Clear
    CallByName c, "Fail", vbMethod, 1000
    Print Err.Number; Err.Description
    Err.Clear
    CallByName c, "Nest", vbMethod, 0
    Print Err.Number; Err.Description
    Err.Clear
    Set o = Nothing
    CallByName o, "Add", vbMethod
    Print Err.Number; Err.Description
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
