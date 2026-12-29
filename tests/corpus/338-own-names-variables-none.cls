VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "NoOwnVariables"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Sub Run()
    Total = Total + 1
    Shown 1
    Call Shown(Word)
    Mixed = Mixed + 1
    Say "none" & Word(2) & Word & Mixed & Total
End Sub
