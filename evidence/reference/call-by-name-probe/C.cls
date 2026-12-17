VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "C"
Attribute VB_Exposed = False
Option Explicit
Public Fld As Long
Public Obj As Object
Public VF As Variant
Public SF As String
Private mP As Variant
Private mC As Variant
Public Function Add(ByVal Name As String, Optional ByVal Price As Double = 1.5, Optional Qty As Variant) As String
    Add = Name & "/" & Price & "/" & IsMissing(Qty)
    If Not IsMissing(Qty) Then Add = Add & "/" & Qty
End Function
Public Sub Bump(N As Long, V As Variant)
    N = N + 1: V = V & "?"
End Sub
Public Property Get P() As Variant
    P = mP
End Property
Public Property Let P(ByVal x As Variant)
    mP = "let " & x
End Property
Public Property Set P(ByVal x As Variant)
    mP = "set " & TypeName(x)
End Property
Public Property Get Cell(ByVal Row As Long, ByVal Col As Long) As String
    Cell = Row & ":" & Col & ":" & mC
End Property
Public Property Let Cell(ByVal Row As Long, ByVal Col As Long, ByVal x As String)
    mC = Row & "," & Col & "=" & x
End Property
Public Property Get RO() As Long
    RO = 7
End Property
Public Sub Fail()
    If Fld = 0 Then Err.Raise 1000, "Src", "Txt" Else Err.Raise Fld, "Src", "Txt"
End Sub
Public Sub Store(V As Variant, ByVal x As Variant)
    If IsObject(x) Then Set V = x Else V = x
End Sub
Public Sub PutL(N As Long, ByVal x As Variant)
    N = x
End Sub
Public Function Many(ParamArray a() As Variant) As Long
    Many = UBound(a)
End Function
Public Property Let WO(ByVal x As Variant)
    mP = "wo " & x
End Property
Public Property Set SO(ByVal x As Object)
    mP = "so " & TypeName(x)
End Property
Private Sub Hid()
    mP = "hid"
End Sub
Friend Sub Fr()
    mP = "fr"
End Sub
Public Function GetObj() As Object
    Set GetObj = Obj
End Function
Public Function Zero() As Long
    Zero = 3
End Function
Public Property Get RObj() As Object
    Set RObj = Obj
End Property
Public Property Let ByRefP(x As Long)
    mP = "ref " & x
End Property
Public Property Let Text(ByVal x As String)
    mP = "text " & x
End Property
Public Property Set Ob(ByVal x As Object)
    mP = "ob " & TypeName(x)
End Property
Public Sub PutI(N As Integer, ByVal x As Variant)
    N = x
End Sub
Public Sub PutD(N As Double, ByVal x As Variant)
    N = x
End Sub
Public Sub PutS(N As String, ByVal x As Variant)
    N = x
End Sub
Public Sub PutB(N As Boolean, ByVal x As Variant)
    N = x
End Sub
Public Sub PutT(N As Date, ByVal x As Variant)
    N = x
End Sub
Public Sub PutC(N As Currency, ByVal x As Variant)
    N = x
End Sub
Public Sub PutO(N As Object, ByVal x As Variant)
    Set N = x
End Sub
Public Sub PutK(N As C, ByVal x As Variant)
    Set N = x
End Sub
Public Property Get Ref(N As Long) As Long
    Ref = N: N = N + 1
End Property
Public Property Let Ref(N As Long, ByVal x As Long)
    mP = N & "=" & x
End Property
Public Sub Two(V As Variant, ByVal x As Variant)
    V = x
    mP = "after"
End Sub
Public Function Bag() As Collection
    Set Bag = New Collection
    Bag.Add "one"
End Function
Public Sub Fill(ByVal x As Variant, ParamArray a() As Variant)
    If IsObject(x) Then Set a(0) = x Else a(0) = x
End Sub
