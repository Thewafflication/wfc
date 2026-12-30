Attribute VB_Name = "PvMain"
Option Explicit
Public Type Pair
    A As Long
    Items(3) As Long
End Type
Private store As Object
Private lets As String
Private nums(5) As Long
Private made As Long
Public Sub Say(ByVal s As String)
    Print s
End Sub
' Property Set, alone and beside a Let and a Get.
Public Property Get Box() As Object
    Set Box = store
End Property
Public Property Set Box(ByVal o As Object)
    Say "set box " & TypeName(o)
    Set store = o
End Property
Public Property Get Mix() As Variant
    If store Is Nothing Then Mix = lets Else Set Mix = store
End Property
Public Property Let Mix(ByVal v As Variant)
    Say "let mix " & v
    lets = v
    Set store = Nothing
End Property
Public Property Set Mix(ByVal v As Variant)
    Say "set mix " & TypeName(v)
    Set store = v
End Property
Public Property Set Slot(ByVal i As Long, ByVal o As Collection)
    Say "set slot " & i & " " & o.Count
    Set store = o
End Property
Public Property Set Only(ByVal o As PvItem)
    Say "set only " & o.V
End Property
' Functions without parameters, then an index.
Public Function Arr() As Variant
    made = made + 1
    Arr = Array(10, 20, Array(31, 32))
End Function
Public Function Longs() As Long()
    Dim a(2 To 4) As Long
    a(2) = 2: a(3) = 3: a(4) = 4
    Longs = a
End Function
Public Function Coll() As Collection
    Set Coll = New Collection
    Coll.Add "one"
    Coll.Add "two", "k"
End Function
Public Property Get PColl() As Collection
    Set PColl = Coll
End Property
Public Property Get PItem() As PvItem
    Set PItem = New PvItem
    PItem.V = 5
End Property
Public Function Grid() As Variant
    Dim g(1, 2) As String
    g(1, 2) = "g12"
    Grid = g
End Function
Public Function VObj() As Object
    Set VObj = Coll
End Function
Public Function Txt() As String()
    Txt = Split("a b c")
End Function
' Optional parameters before the value.
Public Property Get Cell(Optional ByVal i As Long = 2) As Long
    Cell = nums(i)
End Property
Public Property Let Cell(Optional ByVal i As Long = 2, ByVal n As Long)
    Say "let cell " & i & " " & n
    nums(i) = n
End Property
Public Property Get Opt(ByVal a As Long, Optional ByVal b As Variant, Optional c As String = "cc") As String
    Opt = a & IIf(IsMissing(b), "-", b) & c
End Property
Public Property Let Opt(ByVal a As Long, Optional ByVal b As Variant, Optional c As String = "cc", ByVal s As String)
    Say "let opt " & a & IIf(IsMissing(b), "-", b) & c & " " & s
End Property
Public Property Set Tie(Optional ByVal a As Long = 7, ByVal o As Collection)
    Say "set tie " & a & " " & o.Count
End Property
Public Sub Bump(n As Long)
    n = n + 1
End Sub
Sub Main()
    Dim c As New Collection, k As PvCls
    c.Add 1: c.Add 2
    Set Box = c
    Say "a " & Box.Count & " " & (Box Is c)
    Set Box = Nothing
    Say "b " & (Box Is Nothing)
    Mix = "text"
    Say "c " & Mix
    Set Mix = c
    Say "d " & Mix.Count
    Set Slot(3) = c
    Dim it As New PvItem
    it.V = 9
    Set Only = it
    Set PvMain.Box = it
    Say "e " & TypeName(Box)
    Indexes
    Optionals
    Set k = New PvCls
    k.Go
    k.Cell = 4
    k.Cell(3) = 5
    Say "z " & k.Cell & " " & k.Cell(3) & " " & k.Arr(1) & " " & k.Coll("k") & " " & k.Both
    k.Cell = k.Cell + 1
    Set k.Tie = c
    Set k.Tie(1) = c
    Dim l As Object
    Set l = k
    l.Cell = 6
    l.Cell(4) = 7
    Say "y " & l.Cell & " " & l.Cell(4)
    Set l.Tie = c
End Sub
Private Sub Indexes()
    Dim i As Long, x As Variant
    Say "f " & Arr(1) & " " & Arr()(0) & " " & Arr(2)(1) & " " & made
    Say "g " & Longs()(3) & " " & Longs()(4) & " " & Txt()(2)
    Say "h " & Coll(1) & " " & Coll("k") & " " & PColl(2) & " " & VObj(1)
    Say "i " & Grid(1, 2)
    For i = 1 To 3
        Bump i
        Say "j " & Longs()(i) + 1
    Next
    On Error Resume Next
    x = Arr(9): Say "k " & Err.Number: Err.Clear
    x = Coll(5): Say "l " & Err.Number: Err.Clear
    x = Grid(1): Say "m " & Err.Number: Err.Clear
    x = Longs()(1): Say "n " & Err.Number: Err.Clear
End Sub
Private Sub Optionals()
    Dim s As String
    s = "S"
    Cell = 11
    Cell(1) = 12
    Cell = Cell + Cell(1)
    Say "o " & Cell & " " & Cell(1)
    Opt(1) = "x"
    Opt(1, 2) = "y"
    Opt(1, , s) = "z"
    Opt(1, 2, s) = "w"
    Say "p " & Opt(1) & " " & Opt(1, 2) & " " & Opt(1, , s)
    Set Tie = New Collection
    Set Tie(2) = Coll
End Sub
