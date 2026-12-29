Attribute VB_Name = "Main101"
Option Explicit
' A place given ByRef to a routine of a DLL takes what the routine leaves
' there: a record that is an element of an array or a field of a record, and
' the elements of an array of numbers from the one that is given on.
Private Type R
    A As Long
    B As Long
    C As Long
    D As Long
End Type
Private Type Mixed
    I As Integer
    D As Double
    B As Byte
    G As Single
End Type
Private Type Outer
    N As Long
    In1 As R
    Many(1 To 2) As R
    Dyn() As R
    L(0 To 3) As Long
    M As Mixed
End Type
Private Declare Function SetRect Lib "user32" (area As R, ByVal a As Long, ByVal b As Long, ByVal c As Long, ByVal d As Long) As Long
Private Declare Sub SetRectSub Lib "user32" Alias "SetRect" (area As R, ByVal a As Long, ByVal b As Long, ByVal c As Long, ByVal d As Long)
Private Declare Function CopyRect Lib "user32" (target As R, source As R) As Long
Private Declare Sub CopyAny Lib "kernel32" Alias "RtlMoveMemory" (Target As Any, Source As Any, ByVal Size As Long)
Private Declare Sub FillAny Lib "kernel32" Alias "RtlFillMemory" (Target As Any, ByVal Size As Long, ByVal Fill As Byte)
Private Declare Sub CopyLong Lib "kernel32" Alias "RtlMoveMemory" (Target As Long, Source As Long, ByVal Size As Long)
Private many() As R
Private longs() As Long, doubles() As Double
Private fixedOnes(1 To 3) As R
Private one As R
Private whole As Outer
Private outers() As Outer
Private calls As Long

Private Function Show(x As R) As String
    Show = x.A & "," & x.B & "," & x.C & "," & x.D
End Function
Private Function NextIndex() As Long
    calls = calls + 1
    NextIndex = 1
End Function

Private Sub ModuleLevel()
    Dim i As Long, n As Long
    ReDim many(0 To 2)
    i = 1
    Call SetRect(many(i), 1, 2, 3, 4)
    Print "dynamic: "; Show(many(0)); " "; Show(many(1)); " "; Show(many(2))
    n = SetRect(many(i + 1), 5, 6, 7, 8)
    Print "function: "; Show(many(2)); " "; n
    SetRectSub many(NextIndex() - 1), 9, 10, 11, 12
    Print "index once: "; Show(many(0)); " "; calls
    SetRectSub fixedOnes(3), 1, 2, 3, 4
    Print "fixed: "; Show(fixedOnes(3)); " "; Show(fixedOnes(2))
    SetRectSub one, 1, 2, 3, 4
    Print "variable: "; Show(one)
    CopyRect many(1), fixedOnes(3)
    CopyRect many(2), many(0)
    Print "both: "; Show(many(1)); " "; Show(many(2))
End Sub

Private Sub Locals()
    Dim a() As R, f(1 To 2) As R, g(1 To 2, 0 To 1) As R, x As R, s As Outer
    ReDim a(1 To 2)
    SetRectSub a(2), 1, 2, 3, 4
    SetRectSub f(1), 5, 6, 7, 8
    SetRectSub g(2, 1), 9, 10, 11, 12
    SetRectSub x, 13, 14, 15, 16
    
    Print "local: "; Show(a(2)); " "; Show(f(1)); " "; Show(g(2, 1)); " "; Show(x)
    SetRectSub s.In1, 1, 2, 3, 4
    SetRectSub s.Many(2), 5, 6, 7, 8
    ReDim s.Dyn(0 To 1)
    SetRectSub s.Dyn(1), 9, 10, 11, 12
    Print "local fields: "; Show(s.In1); " "; Show(s.Many(2)); " "; Show(s.Dyn(1)); " "; s.N
End Sub

Private Sub Fields()
    ReDim outers(0 To 1)
    SetRectSub whole.In1, 1, 2, 3, 4
    SetRectSub whole.Many(1), 5, 6, 7, 8
    SetRectSub outers(1).In1, 9, 10, 11, 12
    SetRectSub outers(1).Many(2), 13, 14, 15, 16
    Print "fields: "; Show(whole.In1); " "; Show(whole.Many(1)); " "; Show(outers(1).In1); " "; Show(outers(1).Many(2))
    With outers(0)
        SetRectSub .In1, 1, 2, 3, 4
        SetRectSub .Many(1), 5, 6, 7, 8
        With .In1
            CopyLong .D, 44, 4
        End With
        Print "With: "; Show(.In1); " "; Show(.Many(1))
    End With
    CopyAny whole.M, outers(0).M, 4
    outers(1).M.D = 2.5
    outers(1).M.I = 7
    outers(1).M.B = 200
    outers(1).M.G = 1.5
    CopyAny whole.M, outers(1).M, LenB(whole.M)
    Print "mixed: "; whole.M.I; whole.M.D; whole.M.B; whole.M.G
End Sub

Private Sub Through(x() As R, y As R)
    SetRectSub x(1), 21, 22, 23, 24
    SetRectSub y, 31, 32, 33, 34
End Sub

Private Sub Parameters()
    ReDim many(0 To 2)
    Through many, many(2)
    Print "parameters: "; Show(many(1)); " "; Show(many(2))
End Sub

Private Sub Numbers()
    Dim d(1 To 3) As Double, g(1 To 3) As Single, c(1 To 3) As Currency
    Dim l(1 To 3) As Long, n(0 To 3) As Integer, b() As Byte, i As Long
    Dim s(0 To 2) As Single
    ReDim longs(0 To 2)
    ReDim doubles(0 To 2)
    ReDim b(0 To 3)
    For i = 1 To 3
        d(i) = i + 0.5
        g(i) = i + 0.25
        c(i) = i + 0.125
        l(i) = 100 * i
    Next
    CopyAny longs(1), l(2), 4
    Print "Long:"; longs(0); longs(1); longs(2)
    CopyAny longs(1), l(2), 8
    Print "Longs:"; longs(0); longs(1); longs(2)
    CopyAny doubles(2), d(2), 8
    Print "Double:"; doubles(0); doubles(1); doubles(2)
    CopyAny doubles(1), d(2), 16
    Print "Doubles:"; doubles(0); doubles(1); doubles(2)
    CopyAny s(1), g(2), 8
    Print "Singles:"; s(0); s(1); s(2)
    CopyAny c(1), c(2), 16
    Print "Currency:"; c(1); c(2); c(3)
    CopyAny n(1), l(2), 2
    Print "Integer:"; n(0); n(1); n(2)
    CopyAny b(1), l(2), 2
    Print "Byte:"; b(0); b(1); b(2); b(3)
    CopyAny l(2), l(1), 8
    Print "one array twice:"; l(1); l(2); l(3)
    CopyAny d(2), d(1), 16
    Print "one array twice:"; d(1); d(2); d(3)
End Sub

Private Sub RecordsAsAny()
    ReDim many(0 To 1)
    SetRectSub many(0), 1, 2, 3, 4
    CopyAny many(1), many(0), 16
    CopyAny longs(0), many(1), 4
    Print "As Any: "; Show(many(1)); longs(0)
End Sub

Private Sub Unset()
    Dim n() As Long, r() As Double, m() As R
    On Error Resume Next
    CopyAny n(0), 1&, 4
    Print "no elements:"; Err.Number;
    Err.Clear
    CopyAny r(0), 1&, 4
    Print Err.Number;
    Err.Clear
    SetRectSub m(0), 1, 2, 3, 4
    Print Err.Number
    Err.Clear
    ReDim m(0 To 1)
    SetRectSub m(2), 1, 2, 3, 4
    Print "beyond:"; Err.Number
End Sub

Public Sub Main()
    ModuleLevel
    Locals
    Fields
    Parameters
    Numbers
    RecordsAsAny
    Unset
End Sub
