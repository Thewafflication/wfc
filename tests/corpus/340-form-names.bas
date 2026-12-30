Attribute VB_Name = "FormNamesMain"
Option Explicit

Sub Main()
    Load Shown
    Shown.Names
    Shown.Statements
    Shown.Controls2
    Shown.Qualified
    Shown.One.Names
    Unload Shown
    Say "module " & Tag & " " & Height & " " & Left
    Load Parent
    Parent.Names
    Unload Parent
End Sub

' Out of reach in the form, which has a control of that name.
Private Function List() As String
    List = "private list"
End Function
