VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "ArrayBox"
Option Explicit

Private mBytes() As Byte
Private mNames() As String
Private mIndex As Long
Private mAny As Variant

Public Property Get Data() As Byte()
    Data = mBytes
End Property

Public Property Let Data(ByRef a() As Byte)
    mBytes = a
End Property

Public Property Get Changed() As Byte()
    Changed = mBytes
End Property

Public Property Let Changed(ByRef a() As Byte)
    mBytes = a
    a(0) = 66
End Property

Public Property Get Grown() As Byte()
    Grown = mBytes
End Property

Public Property Let Grown(ByRef a() As Byte)
    ReDim Preserve a(6)
    a(6) = 67
    mBytes = a
End Property

Public Property Get Failing() As Byte()
    Failing = mBytes
End Property

Public Property Let Failing(ByRef a() As Byte)
    a(0) = 68
    Err.Raise 1235, , "refused"
End Property

Public Property Get Names(ByVal i As Long) As String()
    Names = mNames
End Property

Public Property Let Names(ByVal i As Long, ByRef a() As String)
    mIndex = i
    mNames = a
    a(0) = a(0) & "!"
End Property

Public Property Get Index() As Long
    Index = mIndex
End Property

Public Property Get Anything() As Variant
    Anything = mAny
End Property

Public Property Let Anything(ByRef v As Variant)
    mAny = v
    v(0) = 69
End Property

Public Sub Fill(ByRef a() As Byte)
    Data = a
    Me.Changed = a
End Sub

Public Sub Own()
    ReDim mBytes(2)
    AfSet mBytes, 1, 27
    Change mBytes
End Sub

Public Sub Change(ByRef v As Variant)
    v(0) = 77
End Sub

Public Function Swap(ByRef v As Variant) As Long
    v(0) = 78
    Swap = v(0) + 1
End Function

Public Property Get Empties() As String()
    Empties = mNames
End Property

Public Property Let Empties(ByRef a() As String)
    mNames = a
End Property
