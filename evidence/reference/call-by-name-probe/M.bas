Attribute VB_Name = "M"
Option Explicit
Dim F As Integer
Sub W(ByVal n As String, ByVal r As Variant)
  If IsObject(r) Then r = "obj " & TypeName(r)
  Print #F, n & ": " & TypeName(r) & ":" & r
End Sub
Sub E(ByVal n As String)
  Print #F, n & ": err " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
End Sub
Sub T0()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", Qty:=3)
  W "0", R: Exit Sub
h: E "0"
End Sub
Sub T1()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", Price:=3, Qty:=4)
  W "1", R: Exit Sub
h: E "1"
End Sub
Sub T2()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", Qty:=4, Price:=3)
  W "2", R: Exit Sub
h: E "2"
End Sub
Sub T3()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add(Qty:=4, Name:="z")
  W "3", R: Exit Sub
h: E "3"
End Sub
Sub T4()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", Nope:=4)
  W "4", R: Exit Sub
h: E "4"
End Sub
Sub T5()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", Name:="z")
  W "5", R: Exit Sub
h: E "5"
End Sub
Sub T6()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add(Qty:=4)
  W "6", R: Exit Sub
h: E "6"
End Sub
Sub T7()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Nope(Qty:=4)
  W "7", R: Exit Sub
h: E "7"
End Sub
Sub T8()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Bump V:=v, N:=n: R = n & v
  W "8", R: Exit Sub
h: E "8"
End Sub
Sub T9()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Bump n, V:=v: R = n & v
  W "9", R: Exit Sub
h: E "9"
End Sub
Sub T10()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Cell(Col:=2, Row:=1)
  W "10", R: Exit Sub
h: E "10"
End Sub
Sub T11()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell(1, 2) = "q": R = o.Cell(3, 4)
  W "11", R: Exit Sub
h: E "11"
End Sub
Sub T12()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell(Col:=2, Row:=1) = "q": R = o.Cell(3, 4)
  W "12", R: Exit Sub
h: E "12"
End Sub
Sub T13()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell(1, Col:=2) = "q": R = o.Cell(3, 4)
  W "13", R: Exit Sub
h: E "13"
End Sub
Sub T14()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell(1, Nope:=2) = "q": R = o.Cell(3, 4)
  W "14", R: Exit Sub
h: E "14"
End Sub
Sub T15()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add Item:="it", Key:="k": R = d("k")
  W "15", R: Exit Sub
h: E "15"
End Sub
Sub T16()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", Item:="it": R = d("k")
  W "16", R: Exit Sub
h: E "16"
End Sub
Sub T17()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", Nope:="it": R = d("k")
  W "17", R: Exit Sub
h: E "17"
End Sub
Sub T18()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", Key:="it": R = d("k")
  W "18", R: Exit Sub
h: E "18"
End Sub
Sub T19()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Item(Key:="k") = "q": R = d("k")
  W "19", R: Exit Sub
h: E "19"
End Sub
Sub T20()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Item("k") = "q": R = d.Item(Key:="k")
  W "20", R: Exit Sub
h: E "20"
End Sub
Sub T21()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbMethod, "y")
  W "21", R: Exit Sub
h: E "21"
End Sub
Sub T22()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "add", VbMethod, "y", 2, 3)
  W "22", R: Exit Sub
h: E "22"
End Sub
Sub T23()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbGet, "y")
  W "23", R: Exit Sub
h: E "23"
End Sub
Sub T24()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbLet, "y")
  W "24", R: Exit Sub
h: E "24"
End Sub
Sub T25()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", VbMethod)
  W "25", R: Exit Sub
h: E "25"
End Sub
Sub T26()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.P = 3: R = CallByName(o, "P", VbGet)
  W "26", R: Exit Sub
h: E "26"
End Sub
Sub T27()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.P = 3: R = CallByName(o, "P", VbMethod Or VbGet)
  W "27", R: Exit Sub
h: E "27"
End Sub
Sub T28()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbLet, 5: R = o.P
  W "28", R: Exit Sub
h: E "28"
End Sub
Sub T29()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbSet, o: R = o.P
  W "29", R: Exit Sub
h: E "29"
End Sub
Sub T30()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbLet, o: R = o.P
  W "30", R: Exit Sub
h: E "30"
End Sub
Sub T31()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbLet, d: R = o.P
  W "31", R: Exit Sub
h: E "31"
End Sub
Sub T32()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbSet, 5: R = o.P
  W "32", R: Exit Sub
h: E "32"
End Sub
Sub T33()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "RO", VbLet, 5: R = o.RO
  W "33", R: Exit Sub
h: E "33"
End Sub
Sub T34()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "RO", VbGet)
  W "34", R: Exit Sub
h: E "34"
End Sub
Sub T35()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "RO", VbMethod)
  W "35", R: Exit Sub
h: E "35"
End Sub
Sub T36()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fld", VbGet)
  W "36", R: Exit Sub
h: E "36"
End Sub
Sub T37()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fld", VbMethod)
  W "37", R: Exit Sub
h: E "37"
End Sub
Sub T38()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet, 5: R = o.Fld
  W "38", R: Exit Sub
h: E "38"
End Sub
Sub T39()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbSet, 5: R = o.Fld
  W "39", R: Exit Sub
h: E "39"
End Sub
Sub T40()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbSet, d: Set R = o.Obj
  W "40", R: Exit Sub
h: E "40"
End Sub
Sub T41()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbLet, d: Set R = o.Obj
  W "41", R: Exit Sub
h: E "41"
End Sub
Sub T42()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set R = CallByName(o, "Obj", VbGet)
  W "42", R: Exit Sub
h: E "42"
End Sub
Sub T43()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Cell", VbLet, 1, 2, "z": R = CallByName(o, "Cell", VbGet, 3, 4)
  W "43", R: Exit Sub
h: E "43"
End Sub
Sub T44()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Bump", VbMethod, n, v: R = n & v
  W "44", R: Exit Sub
h: E "44"
End Sub
Sub T45()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Bump", VbMethod, (n), (v): R = n & v
  W "45", R: Exit Sub
h: E "45"
End Sub
Sub T46()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Nope", VbMethod)
  W "46", R: Exit Sub
h: E "46"
End Sub
Sub T47()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Nope", VbGet)
  W "47", R: Exit Sub
h: E "47"
End Sub
Sub T48()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Nope", VbLet, 1
  W "48", R: Exit Sub
h: E "48"
End Sub
Sub T49()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fail", VbMethod)
  W "49", R: Exit Sub
h: E "49"
End Sub
Sub T50()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", VbLet)
  W "50", R: Exit Sub
h: E "50"
End Sub
Sub T51()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", 0)
  W "51", R: Exit Sub
h: E "51"
End Sub
Sub T52()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", 16)
  W "52", R: Exit Sub
h: E "52"
End Sub
Sub T53()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbMethod, "y", , 3)
  W "53", R: Exit Sub
h: E "53"
End Sub
Sub T54()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbMethod)
  W "54", R: Exit Sub
h: E "54"
End Sub
Sub T55()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(Nothing, "Add", VbMethod)
  W "55", R: Exit Sub
h: E "55"
End Sub
Sub T56()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Add", VbMethod, "k", "it": R = d("k")
  W "56", R: Exit Sub
h: E "56"
End Sub
Sub T57()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Item", VbLet, "k", "it": R = CallByName(d, "Item", VbGet, "k")
  W "57", R: Exit Sub
h: E "57"
End Sub
Sub T58()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Item", VbSet, "k", o: Set R = CallByName(d, "Item", VbGet, "k")
  W "58", R: Exit Sub
h: E "58"
End Sub
Sub T59()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Item", VbLet, "k", o: Set R = CallByName(d, "Item", VbGet, "k")
  W "59", R: Exit Sub
h: E "59"
End Sub
Sub T60()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Item", VbSet, "k", "s": R = CallByName(d, "Item", VbGet, "k")
  W "60", R: Exit Sub
h: E "60"
End Sub
Sub T61()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Count", VbGet)
  W "61", R: Exit Sub
h: E "61"
End Sub
Sub T62()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Count", VbMethod)
  W "62", R: Exit Sub
h: E "62"
End Sub
Sub T63()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Exists", VbMethod, "k")
  W "63", R: Exit Sub
h: E "63"
End Sub
Sub T64()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Exists", VbGet, "k")
  W "64", R: Exit Sub
h: E "64"
End Sub
Sub T65()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Nope", VbMethod)
  W "65", R: Exit Sub
h: E "65"
End Sub
Sub T66()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Count", VbLet, 3
  W "66", R: Exit Sub
h: E "66"
End Sub
Sub T67()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "CompareMode", VbLet, 1: R = d.CompareMode
  W "67", R: Exit Sub
h: E "67"
End Sub
Sub T68()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 1: CallByName d, "Add", VbMethod, "k", 2
  W "68", R: Exit Sub
h: E "68"
End Sub
Sub T69()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Keys", VbMethod)(0)
  W "69", R: Exit Sub
h: E "69"
End Sub
Sub T70()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 1: v = CallByName(d, "Keys", VbMethod): R = v(0)
  W "70", R: Exit Sub
h: E "70"
End Sub
Sub T71()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "", VbGet, "k")
  W "71", R: Exit Sub
h: E "71"
End Sub
Sub T72()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Fail
  W "72", R: Exit Sub
h: E "72"
End Sub
Sub T73()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fail
  W "73", R: Exit Sub
h: E "73"
End Sub
Sub T74()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fail", VbMethod): R = 1
  W "74", R: Exit Sub
h: E "74"
End Sub
Sub T75()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Add", VbMethod, "y": R = "stmt"
  W "75", R: Exit Sub
h: E "75"
End Sub
Sub T76()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = d: CallByName x, "Add", VbMethod, "k", n: R = d("k")
  W "76", R: Exit Sub
h: E "76"
End Sub
Sub T77()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", , Qty:=3)
  W "77", R: Exit Sub
h: E "77"
End Sub
Sub T78()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", , 3)
  W "78", R: Exit Sub
h: E "78"
End Sub
Sub T79()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d.Exists(Key:="q")
  W "79", R: Exit Sub
h: E "79"
End Sub
Sub T80()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d.Remove("zz")
  W "80", R: Exit Sub
h: E "80"
End Sub
Sub T81()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Remove", VbMethod, "zz")
  W "81", R: Exit Sub
h: E "81"
End Sub
Sub T82()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Item", VbMethod Or VbGet, "zz")
  W "82", R: Exit Sub
h: E "82"
End Sub
Sub T83()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Exists", VbMethod Or VbGet, "zz")
  W "83", R: Exit Sub
h: E "83"
End Sub
Sub T84()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Item", VbLet Or VbSet, "k", "s": R = d("k")
  W "84", R: Exit Sub
h: E "84"
End Sub
Sub T85()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "Item", VbLet Or VbSet, "k", o: Set R = d("k")
  W "85", R: Exit Sub
h: E "85"
End Sub
Sub T86()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Item", VbGet)
  W "86", R: Exit Sub
h: E "86"
End Sub
Sub T87()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, 5, VbGet)
  W "87", R: Exit Sub
h: E "87"
End Sub
Sub T88()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "CompareMode", VbLet, "x"
  W "88", R: Exit Sub
h: E "88"
End Sub
Sub T89()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Count", "2")
  W "89", R: Exit Sub
h: E "89"
End Sub
Sub T90()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Count", VbGet, 1)
  W "90", R: Exit Sub
h: E "90"
End Sub
Sub T91()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "CompareMode", VbSet, 1)
  W "91", R: Exit Sub
h: E "91"
End Sub
Sub T92()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Count", VbLet)
  W "92", R: Exit Sub
h: E "92"
End Sub
Sub T93()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Add", VbLet, 1)
  W "93", R: Exit Sub
h: E "93"
End Sub
Sub T94()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Add", VbMethod, 1)
  W "94", R: Exit Sub
h: E "94"
End Sub
Sub T95()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 1: CallByName d, "Add", VbMethod, v, n: n = 9: R = d(1)
  W "95", R: Exit Sub
h: E "95"
End Sub
Sub T96()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = CallByName(x, "GetExtensionName", VbMethod, "a.txt")
  W "96", R: Exit Sub
h: E "96"
End Sub
Sub T97()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = x.BuildPath(Name:="b", Path:="a")
  W "97", R: Exit Sub
h: E "97"
End Sub
Sub T98()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = CallByName(x, "GetFile", VbMethod, "nofile.txt")
  W "98", R: Exit Sub
h: E "98"
End Sub
Sub T99()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = x.GetFile(FilePath:="nofile.txt")
  W "99", R: Exit Sub
h: E "99"
End Sub
Sub T100()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 5: R = CallByName(o, "Fail", VbMethod)
  W "100", R: Exit Sub
h: E "100"
End Sub
Sub T101()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = vbObjectError + 5: R = CallByName(o, "Fail", VbMethod)
  W "101", R: Exit Sub
h: E "101"
End Sub
Sub T102()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80004005: R = CallByName(o, "Fail", VbMethod)
  W "102", R: Exit Sub
h: E "102"
End Sub
Sub T103()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 429: R = CallByName(o, "Fail", VbMethod)
  W "103", R: Exit Sub
h: E "103"
End Sub
Sub T104()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o = Nothing: R = CallByName(o, "Fail", VbMethod)
  W "104", R: Exit Sub
h: E "104"
End Sub
Sub T105()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = CallByName(v, "Fail", VbMethod)
  W "105", R: Exit Sub
h: E "105"
End Sub
Sub T106()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbMethod, "y", 2, n)
  W "106", R: Exit Sub
h: E "106"
End Sub
Sub T107()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 5: CallByName o, "Bump", VbMethod, n, v: R = n & v
  W "107", R: Exit Sub
h: E "107"
End Sub
Sub T108()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 5: o.Bump n, v: R = n & v
  W "108", R: Exit Sub
h: E "108"
End Sub
Sub T109()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add(, 3)
  W "109", R: Exit Sub
h: E "109"
End Sub
Sub T110()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add(, Qty:=3)
  W "110", R: Exit Sub
h: E "110"
End Sub
Sub T111()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell(1, 2, 3) = "q": R = o.Cell(3, 4)
  W "111", R: Exit Sub
h: E "111"
End Sub
Sub T112()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.P(Nope:=1)
  W "112", R: Exit Sub
h: E "112"
End Sub
Sub T113()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d.Count(Nope:=1)
  W "113", R: Exit Sub
h: E "113"
End Sub
Sub T114()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d.Exists(Nope:=1)
  W "114", R: Exit Sub
h: E "114"
End Sub
Sub T115()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Nope(Key:=1) = 3
  W "115", R: Exit Sub
h: E "115"
End Sub
Sub T116()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set d("k") = o: Set d.Item(Key:="k") = d: Set R = d("k")
  W "116", R: Exit Sub
h: E "116"
End Sub
Sub T117()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", "x")
  W "117", R: Exit Sub
h: E "117"
End Sub
Sub Main()
  F = FreeFile
  Open App.Path & "\probe.txt" For Output As #F
  T0
  T1
  T2
  T3
  T4
  T5
  T6
  T7
  T8
  T9
  T10
  T11
  T12
  T13
  T14
  T15
  T16
  T17
  T18
  T19
  T20
  T21
  T22
  T23
  T24
  T25
  T26
  T27
  T28
  T29
  T30
  T31
  T32
  T33
  T34
  T35
  T36
  T37
  T38
  T39
  T40
  T41
  T42
  T43
  T44
  T45
  T46
  T47
  T48
  T49
  T50
  T51
  T52
  T53
  T54
  T55
  T56
  T57
  T58
  T59
  T60
  T61
  T62
  T63
  T64
  T65
  T66
  T67
  T68
  T69
  T70
  T71
  T72
  T73
  T74
  T75
  T76
  T77
  T78
  T79
  T80
  T81
  T82
  T83
  T84
  T85
  T86
  T87
  T88
  T89
  T90
  T91
  T92
  T93
  T94
  T95
  T96
  T97
  T98
  T99
  T100
  T101
  T102
  T103
  T104
  T105
  T106
  T107
  T108
  T109
  T110
  T111
  T112
  T113
  T114
  T115
  T116
  T117
  Close #F
End Sub
