Attribute VB_Name = "Two"
Option Explicit
Private Type PointTwo
    Across As Long
    Down As Long
End Type
Private Declare Function OffsetWindowOrgEx Lib "gdi32" (ByVal hdc As Long, ByVal X As Long, ByVal Y As Long, old As Any) As Long
Private Declare Function GetWindowOrgEx Lib "gdi32" (ByVal hdc As Long, at As PointTwo) As Long
Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Public Sub ShowTwo()
    Dim dc As Long, p As PointTwo, q(0 To 1) As PointTwo
    dc = CreateCompatibleDC(0)
    OffsetWindowOrgEx dc, 5, 6, ByVal 0&
    GetWindowOrgEx dc, p
    GetWindowOrgEx dc, q(1)
    Print "Two:"; p.Across; p.Down; q(0).Across; q(1).Across; q(1).Down
    DeleteDC dc
End Sub
