Attribute VB_Name = "ArrayFns"
Option Explicit

Public Pool() As Byte
Public Sizes() As Long
Private mHeld() As Long
Private mCalls As Long

Public Sub AfSet(ByRef v As Variant, ByVal i As Long, ByVal x As Variant)
    v(i) = x
End Sub

Public Sub AfSetVal(ByVal v As Variant, ByVal i As Long, ByVal x As Variant)
    v(i) = x
End Sub

Public Function AfRead(ByRef v As Variant) As String
    AfRead = TypeName(v) & VarType(v) & "," & LBound(v) & ".." & UBound(v) _
        & "=" & v(LBound(v))
End Function

Public Sub AfOn(ByRef v As Variant)
    AfSet v, 0, 41
    AfSetVal v, 1, 42
End Sub

Public Sub AfRedim(ByRef v As Variant)
    ReDim v(4)
    v(4) = 5
End Sub

Public Sub AfRedimLong(ByRef v As Variant)
    ReDim v(2) As Long
    v(2) = 70000
End Sub

Public Sub AfPreserve(ByRef v As Variant)
    ReDim Preserve v(5)
    v(5) = 6
End Sub

Public Sub AfErase(ByRef v As Variant)
    Erase v
End Sub

Public Sub AfAssign(ByRef v As Variant, ByVal x As Variant)
    v = x
End Sub

Public Sub AfFail(ByRef v As Variant)
    v(0) = 9
    Err.Raise 1234, , "stopped"
End Sub

Public Sub AfTwo(ByRef v As Variant, ByRef w As Variant)
    v(0) = 31
    w(1) = 32
    Say v(1) & "," & w(0)
End Sub

Public Sub AfShared(ByRef v As Variant)
    Pool(1) = 51
    v(0) = 52
End Sub

Public Sub AfSharedOnly(ByRef v As Variant)
    Pool(1) = 61
    Say CStr(UBound(v))
End Sub

Public Sub AfCell(ByRef v As Variant)
    v(1, 2) = 12
End Sub

Public Sub AfOptional(Optional ByRef v As Variant)
    If Not IsMissing(v) Then v(0) = 88
End Sub

Public Sub AfRest(ParamArray rest() As Variant)
    AfSet rest(0), 0, 91
End Sub

Public Function AfCount(ByRef v As Variant) As Long
    Dim x As Variant
    For Each x In v
        AfCount = AfCount + x
    Next x
End Function

Public Sub AfObject(ByRef v As Variant)
    Set v(0) = New ByteBox
    v(0).Text = "made"
End Sub

Public Sub AfFixed(ByRef a() As Byte)
    a(0) = 19
End Sub

Public Sub AfBytes(ByRef a() As Byte)
    AfSet a, 0, 23
End Sub

Public Property Get AfHeld() As Long()
    AfHeld = mHeld
End Property

Public Property Let AfHeld(ByRef a() As Long)
    mCalls = mCalls + 1
    mHeld = a
    a(0) = -1
End Property

Public Property Get AfCalls() As Long
    AfCalls = mCalls
End Property

Public Function AfPut(ByRef v As Variant, ByVal x As Long) As Long
    v(0) = x
    AfPut = x + 1
End Function

Public Sub AfResume(ByRef v As Variant)
    On Error Resume Next
    v(0) = 1
    v(5) = 2
    Say CStr(Err.Number)
    v = "text"
    Say CStr(Err.Number)
    Err.Clear
    v(1) = 3
End Sub

Public Sub AfSetObject(ByRef v As Variant)
    v(0) = 4
    Set v = New ByteBox
End Sub
