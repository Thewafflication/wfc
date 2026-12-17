Attribute VB_Name = "M"
Option Explicit
Sub Sweep(ByVal a As Long, ByVal b As Long)
  Dim n As Long, k As Long
  On Error Resume Next
  For n = a To b
    Err.Clear
    Err.Raise n, "S", "T"
    k = Err.Number
    If k <> n Then Print #1, Hex$(n) & "=" & k & " " & Err.Description & "/" & Err.Source
  Next
End Sub
Sub Main()
  Open App.Path & "\probe.txt" For Output As #1
  Sweep &H80000000, &H80000040
  Sweep &H80004000, &H80004100
  Sweep &H8000FFF0, &H8000FFFF
  Sweep &H80010000, &H80010200
  Sweep &H80020000, &H80020100
  Sweep &H80028000, &H8002A000
  Sweep &H80030000, &H80030300
  Sweep &H80040000, &H80040FFF
  Sweep &H80050000, &H80050010
  Sweep &H80070000, &H80072000
  Sweep &H80080000, &H80080100
  Sweep &H800A0000, &H800A0020
  Sweep &H800AFFF0, &H800B0010
  Sweep &H80090000, &H80090100
  Sweep &HFFFFFF00, -1
  Sweep 65530, 65540
  Close #1
End Sub
