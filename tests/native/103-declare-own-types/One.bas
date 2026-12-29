Attribute VB_Name = "One"
Option Explicit
' Two modules declare one routine, each with a record type of its own.
Private Type PointOne
    X As Long
    Y As Long
End Type
Private Declare Function OffsetWindowOrgEx Lib "gdi32" (ByVal hdc As Long, ByVal X As Long, ByVal Y As Long, old As Any) As Long
Private Declare Function GetWindowOrgEx Lib "gdi32" (ByVal hdc As Long, at As PointOne) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Public Sub ShowOne()
    Dim dc As Long, p As PointOne, q(0 To 1) As PointOne
    dc = CreateCompatibleDC(0)
    OffsetWindowOrgEx dc, 3, 4, ByVal 0&
    GetWindowOrgEx dc, p
    GetWindowOrgEx dc, q(1)
    Print "One:"; p.X; p.Y; q(0).X; q(1).X; q(1).Y
    DeleteDC dc
End Sub
Public Sub Main()
    ShowOne
    ShowTwo
End Sub
