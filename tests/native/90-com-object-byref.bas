Option Explicit
Sub Main()
    Dim d As Object, outer As Object, aliasObject As Object
    Set d = CreateObject("Scripting.Dictionary")
    d.Add "check", "first"
    Set outer = CreateObject("Scripting.Dictionary")
    Set aliasObject = d
    Carry outer, d
    Print d Is aliasObject
    Print d("check")
    Set d = Nothing
    Print aliasObject("check")
End Sub
Sub Carry(ByVal outer As Object, ByRef d As Object)
    outer.Add "item", d
End Sub
