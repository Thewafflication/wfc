VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Cart"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Public Enum Mood
    Happy = 1
    Sad = 5
End Enum
Public Event Added(ByVal Name As String, Cancel As Boolean)
Public Event Emptied()
Public Owner As String
Public Count As Long
Public Tag As Variant
Public Friend1 As Item
Implements IShape
Private mTotal As Double
Private mNumbers As Collection

Private Sub Class_Initialize()
    Trace "Cart.Init"
End Sub
Private Sub Class_Terminate()
    Trace "Cart.Term"
End Sub
Public Function Add(ByVal Name As String, Optional ByVal Price As Double = 1.5, Optional Qty As Variant) As Long
Attribute Add.VB_Description = "Adds an item"
    Dim Cancel As Boolean
    RaiseEvent Added(Name, Cancel)
    If Cancel Then Add = -1: Exit Function
    Count = Count + 1
    mTotal = mTotal + Price
    If Not IsMissing(Qty) Then mTotal = mTotal + Price * (Qty - 1)
    Add = Count
End Function
Public Sub Bump(N As Long, S As String, V As Variant, I As Integer, B As Boolean, D As Date, C As Currency)
    N = N + 1: S = S & "!": V = V & "?": I = I + 2: B = Not B: D = D + 1: C = C * 2
End Sub
Public Property Get Total() As Double
Attribute Total.VB_UserMemId = 0
    Total = mTotal
End Property
Public Property Let Total(ByVal v As Double)
    mTotal = v
End Property
Public Property Get Extra() As Variant
    Extra = Tag
End Property
Public Property Let Extra(ByVal v As Variant)
    Tag = v
End Property
Public Property Set Extra(ByVal v As Variant)
    Set Tag = v
End Property
Public Property Get Cell(ByVal Row As Long, Col As String) As Mood
    Cell = Row
End Property
Public Property Let Cell(ByVal Row As Long, Col As String, ByVal v As Mood)
    mTotal = Row + v
End Property
Public Function MakeItem(ByVal n As String) As Item
    Set MakeItem = New Item
    MakeItem.Name = n
End Function
Public Function Same(i As Item) As Boolean
    Same = (i.Name = "same")
End Function
Public Sub Fail(ByVal n As Long)
    Err.Raise n, "MySource", "My text", "my.hlp", 77
End Sub
Public Sub Div()
    Dim z As Long
    z = 1 \ z
End Sub
Public Function Sum(ParamArray a() As Variant) As Double
    Dim i As Long
    For i = LBound(a) To UBound(a): Sum = Sum + a(i): Next
End Function
Public Function Arr(a() As Long) As Long
    Arr = UBound(a)
    a(0) = 99
End Function
Public Function Names() As String()
    Dim s(1) As String
    s(0) = "a": s(1) = "b"
    Names = s
End Function
Public Function Obj(o As Object, ByVal u As stdole.IUnknown) As Object
    Set Obj = o
End Function
Public Function Where() As String
    Where = App.Path & "|" & App.EXEName & "|" & App.Title & "|" & App.StartMode
End Function
Public Function Log() As String
    Log = gTrace
End Function
Public Function ByteFn(ByVal b As Byte, ByRef s As Single) As Single
    ByteFn = b + s
End Function
Friend Sub Secret()
End Sub
Public Function Options(Optional ByVal a As Long, Optional b As String, Optional ByVal c As Boolean = True, Optional ByVal d As String = "dd", Optional e As Object, Optional ByVal f As Date, Optional ByVal g As IShape) As String
    Options = a & "," & b & "," & c & "," & d & "," & (e Is Nothing) & "," & CDbl(f) & "," & (g Is Nothing)
End Function
Public Function Compare(a As String, b As String, Optional ByVal How As VbCompareMethod = vbTextCompare) As Long
    Compare = StrComp(a, b, How)
End Function
Public Function Inner() As Object
    Set Inner = New Hidden
End Function
Public Function List() As Collection
    Set List = New Collection
    List.Add 1
    List.Add "two"
End Function
Public Property Get NewEnum() As IUnknown
Attribute NewEnum.VB_UserMemId = -4
Attribute NewEnum.VB_MemberFlags = "40"
    Set mNumbers = New Collection
    mNumbers.Add 5: mNumbers.Add 6
    Set NewEnum = mNumbers.[_NewEnum]
End Property
Public Function Tell(ByVal Who As Object, ByVal What As String) As String
    Tell = Who.Hear(What)
End Function
Public Sub Hold(ByVal What As Object)
    Set gHeld = What
End Sub
Public Sub Nest(ByVal n As Long)
    If n = 0 Then Err.Raise vbObjectError + 5, , "deep"
    Nest n - 1
End Sub
Public Function Deep(ByVal n As Long) As Long
    Deep = Deep(n + 1) + 1
End Function
Public Sub Quiet()
    On Error Resume Next
    Err.Raise 5
End Sub
Public Function Ask() As String
    Sheet.Show vbModal
    Ask = Sheet.Answer
    Unload Sheet
End Function
Public Sub Loose()
    Sheet.Show
End Sub
Private Function Priv() As Long
End Function
Private Function IShape_Area(ByVal w As Double) As Double
    IShape_Area = w * 2
End Function
Private Property Get IShape_Sides() As Long
    IShape_Sides = 4
End Property
Private Property Let IShape_Sides(ByVal v As Long)
End Property
