Attribute VB_Name = "DeclareFloats"
Option Explicit
' Singles and Doubles passed to and returned by a DLL routine (REQ-0307).
Private Declare Function WfcMixed Lib "wfc_declare_test.dll" (ByVal a As Long, ByVal b As Double, ByVal c As Single, ByVal d As Long, ByVal e As Double, ByVal f As Single, ByVal g As Long, ByVal h As Double) As Double
Private Declare Function WfcHalf Lib "wfc_declare_test.dll" (ByVal x As Single) As Single
Private Declare Function WfcTwelve Lib "wfc_declare_test.dll" (ByVal a1 As Long, ByVal a2 As Long, ByVal a3 As Long, ByVal a4 As Long, ByVal a5 As Long, ByVal a6 As Long, ByVal a7 As Long, ByVal a8 As Long, ByVal a9 As Long, ByVal a10 As Double, ByVal a11 As Single, ByVal a12 As Double) As Double
Private Declare Function WfcScale Lib "wfc_declare_test.dll" (x As Double, y As Single, ByVal factor As Double) As Long
Private Declare Function WfcAfterDouble Lib "wfc_declare_test.dll" (ByVal x As Double, ByVal n As Long) As Long

Sub Main()
    Dim x As Double, y As Single, n As Long
    Print WfcMixed(1, 2.5, 3.25, 4, 5.5, 6.75, 7, 8.125)
    Print WfcHalf(5)
    Print TypeName(WfcHalf(1)), TypeName(WfcMixed(0, 0, 0, 0, 0, 0, 0, 0))
    Print WfcTwelve(1, 1, 1, 1, 1, 1, 1, 1, 1, 0.5, 2, 3)
    x = 1.5: y = 2.5
    n = WfcScale(x, y, 4)
    Print n, x, y
    Print WfcAfterDouble(12, 34)
End Sub
