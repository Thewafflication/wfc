Attribute VB_Name = "M"
Option Explicit
Private Type U
  S As IShape
End Type
Dim f As Integer
Function ObjArea(ByVal p As Object): ObjArea = p.Area(3): End Function
Function ObjHello(ByVal p As Object): ObjHello = p.Hello: End Function
Function VarArea(ByVal p As Variant): VarArea = p.Area(3): End Function
Function VarHello(ByVal p As Variant): VarHello = p.Hello: End Function
Function RefVarArea(p As Variant): RefVarArea = p.Area(3): End Function
Function ShapeArea(ByVal p As IShape): ShapeArea = p.Area(3): End Function
Function ShapeNone(ByVal p As IShape): ShapeNone = p Is Nothing: End Function
Function RefShape(p As IShape): RefShape = p.Area(3): End Function
Function RefNew(p As IShape): Set p = New Cart: RefNew = p.Area(1): End Function
Function RefBall(p As IShape): Set p = New Ball: RefBall = p.Area(1): End Function
Function RefNone(p As IShape): Set p = Nothing: RefNone = "n": End Function
Function MakeIt(ByVal p As Object) As IShape: Set MakeIt = p: End Function
Sub W(n As String, r As Variant): Print #f, n & ": " & r: End Sub
Sub T0()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = s.Area(3)
  W "s.Area", R: Exit Sub
h: W "s.Area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T1()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: s.Sides = 7: R = s.Sides
  W "s.Sides", R: Exit Sub
h: W "s.Sides", "err " & Err.Number & " " & Err.Description
End Sub
Sub T2()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set o = s: R = o.Area(3)
  W "o=s area", R: Exit Sub
h: W "o=s area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T3()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set o = s: R = o.Hello
  W "o=s hello", R: Exit Sub
h: W "o=s hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T4()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: R = v.Area(3)
  W "v=s area", R: Exit Sub
h: W "v=s area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T5()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: R = v.Hello
  W "v=s hello", R: Exit Sub
h: W "v=s hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T6()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: R = VarType(v)
  W "v=s vartype", R: Exit Sub
h: W "v=s vartype", "err " & Err.Number & " " & Err.Description
End Sub
Sub T7()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: Set o = v: R = o.Area(3)
  W "v=s o=v area", R: Exit Sub
h: W "v=s o=v area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T8()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: Set o = v: R = o.Hello
  W "v=s o=v hello", R: Exit Sub
h: W "v=s o=v hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T9()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: Set s2 = v: R = s2.Area(3)
  W "v=s s2=v", R: Exit Sub
h: W "v=s s2=v", "err " & Err.Number & " " & Err.Description
End Sub
Sub T10()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set v = c: Set s2 = v: R = s2.Area(3)
  W "v=c s2=v", R: Exit Sub
h: W "v=c s2=v", "err " & Err.Number & " " & Err.Description
End Sub
Sub T11()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: Set v2 = v: R = v2.Area(3)
  W "v=s v2=v area", R: Exit Sub
h: W "v=s v2=v area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T12()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set c2 = s: R = c2.Hello
  W "c2=s", R: Exit Sub
h: W "c2=s", "err " & Err.Number & " " & Err.Description
End Sub
Sub T13()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = ObjArea(s)
  W "byval obj area", R: Exit Sub
h: W "byval obj area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T14()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = ObjHello(s)
  W "byval obj hello", R: Exit Sub
h: W "byval obj hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T15()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = VarArea(s)
  W "byval var area", R: Exit Sub
h: W "byval var area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T16()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = VarHello(s)
  W "byval var hello", R: Exit Sub
h: W "byval var hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T17()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = RefVarArea(s)
  W "byref var area", R: Exit Sub
h: W "byref var area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T18()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = ShapeArea(c)
  W "byval shape from cart", R: Exit Sub
h: W "byval shape from cart", "err " & Err.Number & " " & Err.Description
End Sub
Sub T19()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = ShapeArea(x)
  W "byval shape from other", R: Exit Sub
h: W "byval shape from other", "err " & Err.Number & " " & Err.Description
End Sub
Sub T20()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set v = x: R = ShapeArea(v)
  W "byval shape from var other", R: Exit Sub
h: W "byval shape from var other", "err " & Err.Number & " " & Err.Description
End Sub
Sub T21()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = ShapeNone(Nothing)
  W "byval shape nothing", R: Exit Sub
h: W "byval shape nothing", "err " & Err.Number & " " & Err.Description
End Sub
Sub T22()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = RefShape(c) & c.Hello
  W "byref shape from cart", R: Exit Sub
h: W "byref shape from cart", "err " & Err.Number & " " & Err.Description
End Sub
Sub T23()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set c2 = c: R = RefNew(c2): R = R & c2.Hello & (c2 Is c)
  W "byref shape changes", R: Exit Sub
h: W "byref shape changes", "err " & Err.Number & " " & Err.Description
End Sub
Sub T24()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set c2 = c: R = RefBall(c2): R = R & c2.Hello
  W "byref shape to ball", R: Exit Sub
h: W "byref shape to ball", "err " & Err.Number & " " & Err.Description
End Sub
Sub T25()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set c2 = c: On Error Resume Next: R = RefBall(c2): R = R & Err.Number & c2.Hello
  W "byref shape to ball after", R: Exit Sub
h: W "byref shape to ball after", "err " & Err.Number & " " & Err.Description
End Sub
Sub T26()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = c: R = RefShape(o) & o.Hello
  W "byref shape from obj", R: Exit Sub
h: W "byref shape from obj", "err " & Err.Number & " " & Err.Description
End Sub
Sub T27()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = c: R = RefBall(o): R = R & o.Hello
  W "byref shape from obj changes", R: Exit Sub
h: W "byref shape from obj changes", "err " & Err.Number & " " & Err.Description
End Sub
Sub T28()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set c2 = c: R = RefNone(c2): R = R & (c2 Is Nothing)
  W "byref shape to none", R: Exit Sub
h: W "byref shape to none", "err " & Err.Number & " " & Err.Description
End Sub
Sub T29()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = (s Is c) & (c Is s)
  W "s is c", R: Exit Sub
h: W "s is c", "err " & Err.Number & " " & Err.Description
End Sub
Sub T30()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: R = (v Is c) & (v Is s)
  W "v is c", R: Exit Sub
h: W "v is c", "err " & Err.Number & " " & Err.Description
End Sub
Sub T31()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set o = s: R = (o Is s)
  W "o is s", R: Exit Sub
h: W "o is s", "err " & Err.Number & " " & Err.Description
End Sub
Sub T32()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = New Ball: R = (s Is c)
  W "s is other", R: Exit Sub
h: W "s is other", "err " & Err.Number & " " & Err.Description
End Sub
Sub T33()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = TypeName(s)
  W "typename", R: Exit Sub
h: W "typename", "err " & Err.Number & " " & Err.Description
End Sub
Sub T34()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = s: R = TypeName(v)
  W "typename v", R: Exit Sub
h: W "typename v", "err " & Err.Number & " " & Err.Description
End Sub
Sub T35()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = TypeOf s Is Cart
  W "typeof s is cart", R: Exit Sub
h: W "typeof s is cart", "err " & Err.Number & " " & Err.Description
End Sub
Sub T36()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = TypeOf s Is IShape
  W "typeof s is ishape", R: Exit Sub
h: W "typeof s is ishape", "err " & Err.Number & " " & Err.Description
End Sub
Sub T37()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = TypeOf c Is IShape
  W "typeof c is ishape", R: Exit Sub
h: W "typeof c is ishape", "err " & Err.Number & " " & Err.Description
End Sub
Sub T38()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = x: R = TypeOf o Is IShape
  W "typeof x is ishape", R: Exit Sub
h: W "typeof x is ishape", "err " & Err.Number & " " & Err.Description
End Sub
Sub T39()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = x: Set s = o: R = "ok"
  W "s=x obj", R: Exit Sub
h: W "s=x obj", "err " & Err.Number & " " & Err.Description
End Sub
Sub T40()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set v = x: Set s = v: R = "ok"
  W "s=x var", R: Exit Sub
h: W "s=x var", "err " & Err.Number & " " & Err.Description
End Sub
Sub T41()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set o = x: On Error Resume Next: Set s = o: R = Err.Number & Err.Description & Err.Source & s.Area(1)
  W "s kept after 13", R: Exit Sub
h: W "s kept after 13", "err " & Err.Number & " " & Err.Description
End Sub
Sub T42()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = New Ball: Set c2 = s: R = "ok"
  W "c=ball", R: Exit Sub
h: W "c=ball", "err " & Err.Number & " " & Err.Description
End Sub
Sub T43()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  v = 5: Set s = v: R = "ok"
  W "s=5", R: Exit Sub
h: W "s=5", "err " & Err.Number & " " & Err.Description
End Sub
Sub T44()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  v = Empty: Set s = v: R = "ok"
  W "s=empty", R: Exit Sub
h: W "s=empty", "err " & Err.Number & " " & Err.Description
End Sub
Sub T45()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = c.MakeShape.Area(3)
  W "chain typed", R: Exit Sub
h: W "chain typed", "err " & Err.Number & " " & Err.Description
End Sub
Sub T46()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = c: R = o.MakeShape.Area(3)
  W "chain late area", R: Exit Sub
h: W "chain late area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T47()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = c: R = o.MakeShape.Hello
  W "chain late hello", R: Exit Sub
h: W "chain late hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T48()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = c.AsVar.Area(3)
  W "chain var area", R: Exit Sub
h: W "chain var area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T49()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = c.AsVar.Hello
  W "chain var hello", R: Exit Sub
h: W "chain var hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T50()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = c: Set o2 = o.MakeShape: R = o2.Area(3)
  W "late o=late", R: Exit Sub
h: W "late o=late", "err " & Err.Number & " " & Err.Description
End Sub
Sub T51()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = c: Set o2 = o.MakeShape: R = o2.Hello
  W "late o=late hello", R: Exit Sub
h: W "late o=late hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T52()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o2 = c.MakeShape: R = o2.Hello
  W "typed o=typed", R: Exit Sub
h: W "typed o=typed", "err " & Err.Number & " " & Err.Description
End Sub
Sub T53()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: col.Add s: R = col(1).Area(3)
  W "coll area", R: Exit Sub
h: W "coll area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T54()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: col.Add s: R = col(1).Hello
  W "coll hello", R: Exit Sub
h: W "coll hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T55()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  col.Add c: Set s = col(1): R = s.Area(3)
  W "coll s=", R: Exit Sub
h: W "coll s=", "err " & Err.Number & " " & Err.Description
End Sub
Sub T56()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  col.Add c: For Each s In col: R = R & s.Area(3): Next
  W "for each s", R: Exit Sub
h: W "for each s", "err " & Err.Number & " " & Err.Description
End Sub
Sub T57()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  col.Add x: For Each s In col: R = R & "in": Next
  W "for each s bad", R: Exit Sub
h: W "for each s bad", "err " & Err.Number & " " & Err.Description
End Sub
Sub T58()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: col.Add s: For Each v In col: R = R & v.Hello: Next
  W "for each v", R: Exit Sub
h: W "for each v", "err " & Err.Number & " " & Err.Description
End Sub
Sub T59()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: v = Array(s): R = v(0).Area(3)
  W "array", R: Exit Sub
h: W "array", "err " & Err.Number & " " & Err.Description
End Sub
Sub T60()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: v = Array(s): R = v(0).Hello
  W "array hello", R: Exit Sub
h: W "array hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T61()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set sa(1) = c: R = sa(1).Area(3)
  W "array elem", R: Exit Sub
h: W "array elem", "err " & Err.Number & " " & Err.Description
End Sub
Sub T62()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = x: Set sa(1) = o: R = "ok"
  W "array elem bad", R: Exit Sub
h: W "array elem bad", "err " & Err.Number & " " & Err.Description
End Sub
Sub T63()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = CallByName(s, "Area", VbMethod, 3)
  W "callbyname area", R: Exit Sub
h: W "callbyname area", "err " & Err.Number & " " & Err.Description
End Sub
Sub T64()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = CallByName(s, "Hello", VbMethod)
  W "callbyname hello", R: Exit Sub
h: W "callbyname hello", "err " & Err.Number & " " & Err.Description
End Sub
Sub T65()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: With s: R = .Area(3): End With
  W "with", R: Exit Sub
h: W "with", "err " & Err.Number & " " & Err.Description
End Sub
Sub T66()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set o = s: With o: R = .Hello: End With
  W "with o", R: Exit Sub
h: W "with o", "err " & Err.Number & " " & Err.Description
End Sub
Sub T67()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set u.S = c: R = u.S.Area(3)
  W "udt", R: Exit Sub
h: W "udt", "err " & Err.Number & " " & Err.Description
End Sub
Sub T68()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = MakeIt(c).Area(3)
  W "func ret", R: Exit Sub
h: W "func ret", "err " & Err.Number & " " & Err.Description
End Sub
Sub T69()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  R = MakeIt(x).Area(3)
  W "func ret bad", R: Exit Sub
h: W "func ret bad", "err " & Err.Number & " " & Err.Description
End Sub
Sub T70()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set v = MakeIt(c): R = v.Area(3)
  W "func ret var", R: Exit Sub
h: W "func ret var", "err " & Err.Number & " " & Err.Description
End Sub
Sub T71()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set o = MakeIt(c): R = o.Hello
  W "func ret obj", R: Exit Sub
h: W "func ret obj", "err " & Err.Number & " " & Err.Description
End Sub
Sub T72()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: Set v = IIf(True, s, s): R = v.Area(3)
  W "iif", R: Exit Sub
h: W "iif", "err " & Err.Number & " " & Err.Description
End Sub
Sub T73()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: R = (ObjPtr(s) = ObjPtr(c))
  W "objptr", R: Exit Sub
h: W "objptr", "err " & Err.Number & " " & Err.Description
End Sub
Sub T74()
  Dim c As Cart, c2 As Cart, s As IShape, s2 As IShape, o As Object, o2 As Object, v As Variant, v2 As Variant, x As Other, R As Variant, u As U, sa(2) As IShape, col As New Collection
  Set c = New Cart: c.Id = 1: Set x = New Other
  On Error GoTo h
  Set s = c: v = s: R = "ok"
  W "print s", R: Exit Sub
h: W "print s", "err " & Err.Number & " " & Err.Description
End Sub
Sub Main()
  f = FreeFile
  Open App.Path & "\probe.txt" For Output As #f
  T0
  T1
  T2
  T3
  T4
  T5
  T6
  T7
  T8
  T9
  T10
  T11
  T12
  T13
  T14
  T15
  T16
  T17
  T18
  T19
  T20
  T21
  T22
  T23
  T24
  T25
  T26
  T27
  T28
  T29
  T30
  T31
  T32
  T33
  T34
  T35
  T36
  T37
  T38
  T39
  T40
  T41
  T42
  T43
  T44
  T45
  T46
  T47
  T48
  T49
  T50
  T51
  T52
  T53
  T54
  T55
  T56
  T57
  T58
  T59
  T60
  T61
  T62
  T63
  T64
  T65
  T66
  T67
  T68
  T69
  T70
  T71
  T72
  T73
  T74
  Close #f
End Sub
