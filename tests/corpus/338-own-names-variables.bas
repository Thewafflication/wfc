Attribute VB_Name = "OwnVariablesMain"
Option Explicit

Public Held As Long
Public Total As Long

Sub Main()
    Dim o As OwnVariables
    Dim n As NoOwnVariables
    Held = 100
    Total = 200
    Set o = New OwnVariables
    o.Variables
    Say "globals" & Held & Total
    Set n = New NoOwnVariables
    n.Run
End Sub
