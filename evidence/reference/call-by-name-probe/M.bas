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
Sub T118()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store n, "5": R = n & TypeName(n)
  W "118", R: Exit Sub
h: E "118"
End Sub
Sub T119()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store n, "x": R = n
  W "119", R: Exit Sub
h: E "119"
End Sub
Sub T120()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store n, 2.5: R = n
  W "120", R: Exit Sub
h: E "120"
End Sub
Sub T121()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": o.Store s, 5: R = s
  W "121", R: Exit Sub
h: E "121"
End Sub
Sub T122()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": o.Store s, d: R = s
  W "122", R: Exit Sub
h: E "122"
End Sub
Sub T123()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store v, d: R = TypeName(v)
  W "123", R: Exit Sub
h: E "123"
End Sub
Sub T124()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store v, Empty: R = TypeName(v)
  W "124", R: Exit Sub
h: E "124"
End Sub
Sub T125()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store v, Null: R = TypeName(v)
  W "125", R: Exit Sub
h: E "125"
End Sub
Sub T126()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store v, Array(1, 2): R = TypeName(v) & v(1)
  W "126", R: Exit Sub
h: E "126"
End Sub
Sub T127()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store x, 5: R = TypeName(x)
  W "127", R: Exit Sub
h: E "127"
End Sub
Sub T128()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = d: o.Store x, o: R = TypeName(x)
  W "128", R: Exit Sub
h: E "128"
End Sub
Sub T129()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.PutL i, 5: R = i & TypeName(i)
  W "129", R: Exit Sub
h: E "129"
End Sub
Sub T130()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.PutL i, 100000: R = i & TypeName(i)
  W "130", R: Exit Sub
h: E "130"
End Sub
Sub T131()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = "7": o.PutL v, 8: R = TypeName(v) & v
  W "131", R: Exit Sub
h: E "131"
End Sub
Sub T132()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 7: o.PutL v, 100000: R = TypeName(v) & v
  W "132", R: Exit Sub
h: E "132"
End Sub
Sub T133()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = "z": o.PutL v, 8: R = TypeName(v) & v
  W "133", R: Exit Sub
h: E "133"
End Sub
Sub T134()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Store", VbMethod, n, "5": R = n & TypeName(n)
  W "134", R: Exit Sub
h: E "134"
End Sub
Sub T135()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Store", VbMethod, n, "x": R = n
  W "135", R: Exit Sub
h: E "135"
End Sub
Sub T136()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Store", VbMethod, v, d: R = TypeName(v)
  W "136", R: Exit Sub
h: E "136"
End Sub
Sub T137()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 7: CallByName o, "PutL", VbMethod, v, 100000: R = TypeName(v) & v
  W "137", R: Exit Sub
h: E "137"
End Sub
Sub T138()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Variant: a(0) = 5: o.Store a(0), "x": R = a(0)
  W "138", R: Exit Sub
h: E "138"
End Sub
Sub T139()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Long: a(0) = 5: o.Store a(0), "6": R = a(0)
  W "139", R: Exit Sub
h: E "139"
End Sub
Sub T140()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.VF = 5: o.Store c.VF, "x": R = c.VF
  W "140", R: Exit Sub
h: E "140"
End Sub
Sub T141()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim b As Boolean: o.Store b, 5: R = b
  W "141", R: Exit Sub
h: E "141"
End Sub
Sub T142()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As Date: o.Store t, 1.5: R = t
  W "142", R: Exit Sub
h: E "142"
End Sub
Sub T143()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim y As Currency: o.Store y, "1.25": R = y
  W "143", R: Exit Sub
h: E "143"
End Sub
Sub T144()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Bump , v: R = n
  W "144", R: Exit Sub
h: E "144"
End Sub
Sub T145()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Bump n: R = n
  W "145", R: Exit Sub
h: E "145"
End Sub
Sub T146()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Bump: R = n
  W "146", R: Exit Sub
h: E "146"
End Sub
Sub T147()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add()
  W "147", R: Exit Sub
h: E "147"
End Sub
Sub T148()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Cell
  W "148", R: Exit Sub
h: E "148"
End Sub
Sub T149()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Cell(1)
  W "149", R: Exit Sub
h: E "149"
End Sub
Sub T150()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Cell(, 2)
  W "150", R: Exit Sub
h: E "150"
End Sub
Sub T151()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell(1) = "q"
  W "151", R: Exit Sub
h: E "151"
End Sub
Sub T152()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell(, 2) = "q"
  W "152", R: Exit Sub
h: E "152"
End Sub
Sub T153()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Cell = "q"
  W "153", R: Exit Sub
h: E "153"
End Sub
Sub T154()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Add("y", 2, 3, 4)
  W "154", R: Exit Sub
h: E "154"
End Sub
Sub T155()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.P(1)
  W "155", R: Exit Sub
h: E "155"
End Sub
Sub T156()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.P(1) = 2
  W "156", R: Exit Sub
h: E "156"
End Sub
Sub T157()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.RO = 5
  W "157", R: Exit Sub
h: E "157"
End Sub
Sub T158()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.WO
  W "158", R: Exit Sub
h: E "158"
End Sub
Sub T159()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.WO = 3: R = o.P
  W "159", R: Exit Sub
h: E "159"
End Sub
Sub T160()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "WO", VbLet, 3: R = o.P
  W "160", R: Exit Sub
h: E "160"
End Sub
Sub T161()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "WO", VbSet, d: R = o.P
  W "161", R: Exit Sub
h: E "161"
End Sub
Sub T162()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "WO", VbGet)
  W "162", R: Exit Sub
h: E "162"
End Sub
Sub T163()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "WO", VbMethod)
  W "163", R: Exit Sub
h: E "163"
End Sub
Sub T164()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "SO", VbSet, d: R = o.P
  W "164", R: Exit Sub
h: E "164"
End Sub
Sub T165()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "SO", VbLet, d: R = o.P
  W "165", R: Exit Sub
h: E "165"
End Sub
Sub T166()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "SO", VbGet)
  W "166", R: Exit Sub
h: E "166"
End Sub
Sub T167()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Hid", VbMethod)
  W "167", R: Exit Sub
h: E "167"
End Sub
Sub T168()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fr", VbMethod)
  W "168", R: Exit Sub
h: E "168"
End Sub
Sub T169()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Hid
  W "169", R: Exit Sub
h: E "169"
End Sub
Sub T170()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Many", VbMethod, 1, 2)
  W "170", R: Exit Sub
h: E "170"
End Sub
Sub T171()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Many", VbMethod)
  W "171", R: Exit Sub
h: E "171"
End Sub
Sub T172()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Many", VbGet, 1)
  W "172", R: Exit Sub
h: E "172"
End Sub
Sub T173()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add
  W "173", R: Exit Sub
h: E "173"
End Sub
Sub T174()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add 1
  W "174", R: Exit Sub
h: E "174"
End Sub
Sub T175()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add , 1
  W "175", R: Exit Sub
h: E "175"
End Sub
Sub T176()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add 1, 2, 3
  W "176", R: Exit Sub
h: E "176"
End Sub
Sub T177()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d.Exists
  W "177", R: Exit Sub
h: E "177"
End Sub
Sub T178()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d.Item
  W "178", R: Exit Sub
h: E "178"
End Sub
Sub T179()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Remove
  W "179", R: Exit Sub
h: E "179"
End Sub
Sub T180()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d.Count(1)
  W "180", R: Exit Sub
h: E "180"
End Sub
Sub T181()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = d("a", "b")
  W "181", R: Exit Sub
h: E "181"
End Sub
Sub T182()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Item("k", 2) = 3
  W "182", R: Exit Sub
h: E "182"
End Sub
Sub T183()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Item = 3
  W "183", R: Exit Sub
h: E "183"
End Sub
Sub T184()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Count = 3
  W "184", R: Exit Sub
h: E "184"
End Sub
Sub T185()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "a", 1: d.Key("a") = "b": R = d("b")
  W "185", R: Exit Sub
h: E "185"
End Sub
Sub T186()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "a", 1: CallByName d, "Key", VbLet, "a", "b": R = d("b")
  W "186", R: Exit Sub
h: E "186"
End Sub
Sub T187()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Key", VbGet, "a")
  W "187", R: Exit Sub
h: E "187"
End Sub
Sub T188()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "Key", VbMethod, "a")
  W "188", R: Exit Sub
h: E "188"
End Sub
Sub T189()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "VF", VbSet, 5: R = o.VF
  W "189", R: Exit Sub
h: E "189"
End Sub
Sub T190()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "VF", VbSet, d: R = TypeName(o.VF)
  W "190", R: Exit Sub
h: E "190"
End Sub
Sub T191()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "VF", VbLet, d: R = TypeName(o.VF)
  W "191", R: Exit Sub
h: E "191"
End Sub
Sub T192()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "SF", VbLet, 5: R = o.SF
  W "192", R: Exit Sub
h: E "192"
End Sub
Sub T193()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet, "x": R = o.Fld
  W "193", R: Exit Sub
h: E "193"
End Sub
Sub T194()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet, 1, 2: R = o.Fld
  W "194", R: Exit Sub
h: E "194"
End Sub
Sub T195()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fld", VbGet, 1)
  W "195", R: Exit Sub
h: E "195"
End Sub
Sub T196()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet
  W "196", R: Exit Sub
h: E "196"
End Sub
Sub T197()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fld", VbMethod Or VbGet)
  W "197", R: Exit Sub
h: E "197"
End Sub
Sub T198()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet Or VbSet, 5: R = o.Fld
  W "198", R: Exit Sub
h: E "198"
End Sub
Sub T199()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbLet Or VbSet, d: R = TypeName(o.Obj)
  W "199", R: Exit Sub
h: E "199"
End Sub
Sub T200()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbLet Or VbSet, 5: R = o.P
  W "200", R: Exit Sub
h: E "200"
End Sub
Sub T201()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbLet Or VbSet, d: R = o.P
  W "201", R: Exit Sub
h: E "201"
End Sub
Sub T202()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbGet Or VbLet, 5: R = o.P
  W "202", R: Exit Sub
h: E "202"
End Sub
Sub T203()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", VbGet Or VbLet)
  W "203", R: Exit Sub
h: E "203"
End Sub
Sub T204()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbMethod Or VbLet, "y")
  W "204", R: Exit Sub
h: E "204"
End Sub
Sub T205()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", 7)
  W "205", R: Exit Sub
h: E "205"
End Sub
Sub T206()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", 15, "y")
  W "206", R: Exit Sub
h: E "206"
End Sub
Sub T207()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbSet, 5: R = TypeName(o.Obj)
  W "207", R: Exit Sub
h: E "207"
End Sub
Sub T208()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbSet, Nothing: R = TypeName(o.Obj)
  W "208", R: Exit Sub
h: E "208"
End Sub
Sub T209()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbLet, 5: R = TypeName(o.Obj)
  W "209", R: Exit Sub
h: E "209"
End Sub
Sub T210()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbLet, Nothing: R = TypeName(o.Obj)
  W "210", R: Exit Sub
h: E "210"
End Sub
Sub T211()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: CallByName o, "Obj", VbLet, 5: R = TypeName(o.Obj)
  W "211", R: Exit Sub
h: E "211"
End Sub
Sub T212()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbSet, Nothing: R = o.P
  W "212", R: Exit Sub
h: E "212"
End Sub
Sub T213()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbLet, Nothing: R = o.P
  W "213", R: Exit Sub
h: E "213"
End Sub
Sub T214()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbSet, Nothing: R = o.Fld
  W "214", R: Exit Sub
h: E "214"
End Sub
Sub T215()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "RO", VbSet, 5
  W "215", R: Exit Sub
h: E "215"
End Sub
Sub T216()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "RO", VbLet
  W "216", R: Exit Sub
h: E "216"
End Sub
Sub T217()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Nope", VbLet
  W "217", R: Exit Sub
h: E "217"
End Sub
Sub T218()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Nope", 0)
  W "218", R: Exit Sub
h: E "218"
End Sub
Sub T219()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Add", VbSet, "y"
  W "219", R: Exit Sub
h: E "219"
End Sub
Sub T220()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Add", VbLet
  W "220", R: Exit Sub
h: E "220"
End Sub
Sub T221()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Bump", VbMethod, "x", v
  W "221", R: Exit Sub
h: E "221"
End Sub
Sub T222()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Cell", VbLet, "z"
  W "222", R: Exit Sub
h: E "222"
End Sub
Sub T223()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Cell", VbLet, 1, "z"
  W "223", R: Exit Sub
h: E "223"
End Sub
Sub T224()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Cell", VbLet, 1, 2, 3, "z"
  W "224", R: Exit Sub
h: E "224"
End Sub
Sub T225()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Cell", VbSet, 1, 2, "z"
  W "225", R: Exit Sub
h: E "225"
End Sub
Sub T226()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Cell", VbGet, 1)
  W "226", R: Exit Sub
h: E "226"
End Sub
Sub T227()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Cell", VbGet, 1, 2, 3)
  W "227", R: Exit Sub
h: E "227"
End Sub
Sub T228()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Cell", VbMethod, 1, 2)
  W "228", R: Exit Sub
h: E "228"
End Sub
Sub T229()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "RO", VbGet, 1)
  W "229", R: Exit Sub
h: E "229"
End Sub
Sub T230()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "P", VbGet, 1)
  W "230", R: Exit Sub
h: E "230"
End Sub
Sub T231()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "P", VbLet, 1, 2
  W "231", R: Exit Sub
h: E "231"
End Sub
Sub T232()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = CallByName(x, "Count", VbGet)
  W "232", R: Exit Sub
h: E "232"
End Sub
Sub T233()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = CallByName(x, "Count", VbMethod)
  W "233", R: Exit Sub
h: E "233"
End Sub
Sub T234()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = CallByName(x, "Item", VbGet, 1)
  W "234", R: Exit Sub
h: E "234"
End Sub
Sub T235()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = CallByName(x, "Item", VbMethod, 1)
  W "235", R: Exit Sub
h: E "235"
End Sub
Sub T236()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: CallByName x, "Add", VbMethod, 5, "k": R = x("k")
  W "236", R: Exit Sub
h: E "236"
End Sub
Sub T237()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: CallByName x, "Add", VbGet, 5
  W "237", R: Exit Sub
h: E "237"
End Sub
Sub T238()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: CallByName x, "Add", VbMethod
  W "238", R: Exit Sub
h: E "238"
End Sub
Sub T239()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: CallByName x, "Add", VbMethod, 1, 2, 3, 4, 5
  W "239", R: Exit Sub
h: E "239"
End Sub
Sub T240()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = CallByName(x, "Item", VbMethod, 9)
  W "240", R: Exit Sub
h: E "240"
End Sub
Sub T241()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = CallByName(x, "Item", VbMethod, "zz")
  W "241", R: Exit Sub
h: E "241"
End Sub
Sub T242()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: CallByName x, "Count", VbLet, 3
  W "242", R: Exit Sub
h: E "242"
End Sub
Sub T243()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: CallByName x, "Count", VbLet
  W "243", R: Exit Sub
h: E "243"
End Sub
Sub T244()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = CallByName(x, "Nope", VbMethod)
  W "244", R: Exit Sub
h: E "244"
End Sub
Sub T245()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = CallByName(x, "Item", VbMethod)
  W "245", R: Exit Sub
h: E "245"
End Sub
Sub T246()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: CallByName x, "Item", VbLet, 1, 2
  W "246", R: Exit Sub
h: E "246"
End Sub
Sub T247()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add
  W "247", R: Exit Sub
h: E "247"
End Sub
Sub T248()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x.Item
  W "248", R: Exit Sub
h: E "248"
End Sub
Sub T249()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add , "k"
  W "249", R: Exit Sub
h: E "249"
End Sub
Sub T250()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Count = 3
  W "250", R: Exit Sub
h: E "250"
End Sub
Sub T251()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Remove
  W "251", R: Exit Sub
h: E "251"
End Sub
Sub T252()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x.Count(1)
  W "252", R: Exit Sub
h: E "252"
End Sub
Sub T253()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = CallByName(x, "FolderExists", VbGet, ".")
  W "253", R: Exit Sub
h: E "253"
End Sub
Sub T254()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = TypeName(CallByName(x, "Drives", VbMethod))
  W "254", R: Exit Sub
h: E "254"
End Sub
Sub T255()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = CallByName(x, "GetFile", VbMethod)
  W "255", R: Exit Sub
h: E "255"
End Sub
Sub T256()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = CallByName(x, "BuildPath", VbMethod, "a")
  W "256", R: Exit Sub
h: E "256"
End Sub
Sub T257()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = x.BuildPath("a")
  W "257", R: Exit Sub
h: E "257"
End Sub
Sub T258()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = x.BuildPath(, "a")
  W "258", R: Exit Sub
h: E "258"
End Sub
Sub T259()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = x.BuildPath
  W "259", R: Exit Sub
h: E "259"
End Sub
Sub T260()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): CallByName x, "Pattern", VbLet, "a": R = CallByName(x, "Pattern", VbGet)
  W "260", R: Exit Sub
h: E "260"
End Sub
Sub T261()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): CallByName x, "Pattern", VbSet, "a": R = x.Pattern
  W "261", R: Exit Sub
h: E "261"
End Sub
Sub T262()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): R = CallByName(x, "Pattern", VbMethod)
  W "262", R: Exit Sub
h: E "262"
End Sub
Sub T263()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): R = CallByName(x, "Test", VbGet, "a")
  W "263", R: Exit Sub
h: E "263"
End Sub
Sub T264()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): R = CallByName(x, "Test", VbMethod)
  W "264", R: Exit Sub
h: E "264"
End Sub
Sub T265()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): R = x.Test
  W "265", R: Exit Sub
h: E "265"
End Sub
Sub T266()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): R = x.Test("a", 2)
  W "266", R: Exit Sub
h: E "266"
End Sub
Sub T267()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 483: R = CallByName(o, "Fail", VbMethod)
  W "267", R: Exit Sub
h: E "267"
End Sub
Sub T268()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 31001: R = CallByName(o, "Fail", VbMethod)
  W "268", R: Exit Sub
h: E "268"
End Sub
Sub T269()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 520: R = CallByName(o, "Fail", VbMethod)
  W "269", R: Exit Sub
h: E "269"
End Sub
Sub T270()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 32811: R = CallByName(o, "Fail", VbMethod)
  W "270", R: Exit Sub
h: E "270"
End Sub
Sub T271()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 65535: R = CallByName(o, "Fail", VbMethod)
  W "271", R: Exit Sub
h: E "271"
End Sub
Sub T272()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 70000: R = CallByName(o, "Fail", VbMethod)
  W "272", R: Exit Sub
h: E "272"
End Sub
Sub T273()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H800A0009: R = CallByName(o, "Fail", VbMethod)
  W "273", R: Exit Sub
h: E "273"
End Sub
Sub T274()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H800A03E8: R = CallByName(o, "Fail", VbMethod)
  W "274", R: Exit Sub
h: E "274"
End Sub
Sub T275()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = -1: R = CallByName(o, "Fail", VbMethod)
  W "275", R: Exit Sub
h: E "275"
End Sub
Sub T276()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 440: R = CallByName(o, "Fail", VbMethod)
  W "276", R: Exit Sub
h: E "276"
End Sub
Sub T277()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80070005: R = CallByName(o, "Fail", VbMethod)
  W "277", R: Exit Sub
h: E "277"
End Sub
Sub T278()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80020005: R = CallByName(o, "Fail", VbMethod)
  W "278", R: Exit Sub
h: E "278"
End Sub
Sub T279()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80020009: R = CallByName(o, "Fail", VbMethod)
  W "279", R: Exit Sub
h: E "279"
End Sub
Sub T280()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 438: R = CallByName(o, "Fail", VbMethod)
  W "280", R: Exit Sub
h: E "280"
End Sub
Sub T281()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 449: R = o.Fail
  W "281", R: Exit Sub
h: E "281"
End Sub
Sub T282()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 5: CallByName d, "Add", VbMethod, "k", o: R = CallByName(d("k"), "Fail", VbMethod)
  W "282", R: Exit Sub
h: E "282"
End Sub
Sub T283()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 7: Set o.Obj = d: R = CallByName(o, "Obj", VbGet, "k")
  W "283", R: Exit Sub
h: E "283"
End Sub
Sub T284()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Obj", VbGet, "k")
  W "284", R: Exit Sub
h: E "284"
End Sub
Sub T285()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 7: Set o.Obj = d: R = o.Obj("k")
  W "285", R: Exit Sub
h: E "285"
End Sub
Sub T286()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: CallByName o, "Obj", VbLet, "k", 5: R = d("k")
  W "286", R: Exit Sub
h: E "286"
End Sub
Sub T287()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: CallByName o, "Obj", VbSet, "k", o: R = TypeName(d("k"))
  W "287", R: Exit Sub
h: E "287"
End Sub
Sub T288()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 7: Set o.VF = d: R = CallByName(o, "VF", VbGet, "k")
  W "288", R: Exit Sub
h: E "288"
End Sub
Sub T289()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.VF = d: CallByName o, "VF", VbLet, 5: R = o.VF
  W "289", R: Exit Sub
h: E "289"
End Sub
Sub T290()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.VF = d: CallByName o, "VF", VbLet, "k", 5: R = d("k")
  W "290", R: Exit Sub
h: E "290"
End Sub
Sub T291()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "VF", VbLet, 1, 2
  W "291", R: Exit Sub
h: E "291"
End Sub
Sub T292()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x.Item(9)
  W "292", R: Exit Sub
h: E "292"
End Sub
Sub T293()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x("zz")
  W "293", R: Exit Sub
h: E "293"
End Sub
Sub T294()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x(1)
  W "294", R: Exit Sub
h: E "294"
End Sub
Sub T295()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Remove 3
  W "295", R: Exit Sub
h: E "295"
End Sub
Sub T296()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Add", VbMethod, "y", 2, 3, 4)
  W "296", R: Exit Sub
h: E "296"
End Sub
Sub T297()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "", VbGet)
  W "297", R: Exit Sub
h: E "297"
End Sub
Sub T298()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet, 99999999999#: R = o.Fld
  W "298", R: Exit Sub
h: E "298"
End Sub
Sub T299()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet, Null: R = o.Fld
  W "299", R: Exit Sub
h: E "299"
End Sub
Sub T300()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet, d: R = o.Fld
  W "300", R: Exit Sub
h: E "300"
End Sub
Sub T301()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Fld", VbLet, "12": R = o.Fld
  W "301", R: Exit Sub
h: E "301"
End Sub
Sub T302()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "SF", VbSet, "a": R = o.SF
  W "302", R: Exit Sub
h: E "302"
End Sub
Sub T303()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "RO", VbLet, 5, 6
  W "303", R: Exit Sub
h: E "303"
End Sub
Sub T304()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Class_Initialize", VbMethod)
  W "304", R: Exit Sub
h: E "304"
End Sub
Sub T305()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim q, t As String: On Error Resume Next: For Each q In Array(&H80004001, &H80004002, &H80004003, &H80004004, &H80004005, &H8000FFFF, &H80020001, &H80020003, &H80020004, &H80020006, &H80020007, &H80020008, &H8002000A, &H8002000B, &H8002000C, &H8002000D, &H8002000E, &H8002000F, &H80020010, &H80020011): o.Fld = q: Err.Clear: CallByName o, "Fail", VbMethod: t = t & Hex(q) & "=" & Err.Number & " ": Next: R = t
  W "305", R: Exit Sub
h: E "305"
End Sub
Sub T306()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim q, t As String: On Error Resume Next: For Each q In Array(&H80030001, &H80030002, &H80030003, &H80030004, &H80030005, &H80030006, &H80030008, &H80030009, &H80030012, &H80030013, &H80030019, &H8003001D, &H8003001E, &H80030020, &H80030021, &H80030050, &H80030057, &H80030070, &H800300FA, &H800300FB, &H800300FC, &H800300FD, &H80030100, &H80030101, &H80030102, &H80030103): o.Fld = q: Err.Clear: CallByName o, "Fail", VbMethod: t = t & Hex(q) & "=" & Err.Number & " ": Next: R = t
  W "306", R: Exit Sub
h: E "306"
End Sub
Sub T307()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim q, t As String: On Error Resume Next: For Each q In Array(&H80070002, &H80070003, &H80070005, &H8007000E, &H80070020, &H80070057, &H800706BA, &H800706BE, &H80010108, &H80040154, &H80040110, &H80040111, &H800401E3, &H800401EA, &H800401F0, &H800401F3, &H800401E4, &H800401E5, &H800401E6, &H800401EC, &H80080005, &H80028018, &H80028CA0, &H8002802B, &H80029C4A, &H80029C83, &H800AFFFF, &H800B0001): o.Fld = q: Err.Clear: CallByName o, "Fail", VbMethod: t = t & Hex(q) & "=" & Err.Number & " ": Next: R = t
  W "307", R: Exit Sub
h: E "307"
End Sub
Sub T308()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim q, t As String: On Error Resume Next: For Each q In Array(&H80004001, &H80070005, &H80020005, &H80004005, &H800A0009, 70000, -1, 65535): o.Fld = q: Err.Clear: o.Fail: t = t & Hex(q) & "=" & Err.Number & "/" & Err.Description & " ": Next: R = t
  W "308", R: Exit Sub
h: E "308"
End Sub
Sub T309()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 7: Set o.Obj = d: R = o.GetObj("k")
  W "309", R: Exit Sub
h: E "309"
End Sub
Sub T310()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 7: Set o.Obj = d: R = CallByName(o, "GetObj", VbMethod, "k")
  W "310", R: Exit Sub
h: E "310"
End Sub
Sub T311()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.GetObj("k")
  W "311", R: Exit Sub
h: E "311"
End Sub
Sub T312()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Zero(1)
  W "312", R: Exit Sub
h: E "312"
End Sub
Sub T313()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Zero", VbMethod, 1)
  W "313", R: Exit Sub
h: E "313"
End Sub
Sub T314()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbLet, "k", 5
  W "314", R: Exit Sub
h: E "314"
End Sub
Sub T315()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Obj", VbSet, "k", o
  W "315", R: Exit Sub
h: E "315"
End Sub
Sub T316()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: CallByName o, "RObj", VbLet, "k", 5: R = d("k")
  W "316", R: Exit Sub
h: E "316"
End Sub
Sub T317()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: o.RObj("k") = 5: R = d("k")
  W "317", R: Exit Sub
h: E "317"
End Sub
Sub T318()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: CallByName o, "RObj", VbLet, 5
  W "318", R: Exit Sub
h: E "318"
End Sub
Sub T319()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "RObj", VbLet, 5
  W "319", R: Exit Sub
h: E "319"
End Sub
Sub T320()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: Set o.RObj = o
  W "320", R: Exit Sub
h: E "320"
End Sub
Sub T321()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: Set o.RObj("k") = o: R = TypeName(d("k"))
  W "321", R: Exit Sub
h: E "321"
End Sub
Sub T322()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 7: Set o.Obj = d: R = o.RObj("k")
  W "322", R: Exit Sub
h: E "322"
End Sub
Sub T323()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "k", 7: Set o.Obj = d: R = CallByName(o, "RObj", VbGet, "k")
  W "323", R: Exit Sub
h: E "323"
End Sub
Sub T324()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.RObj("k")
  W "324", R: Exit Sub
h: E "324"
End Sub
Sub T325()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Bump(n, v)
  W "325", R: Exit Sub
h: E "325"
End Sub
Sub T326()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Bump", VbMethod, n, v)
  W "326", R: Exit Sub
h: E "326"
End Sub
Sub T327()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Obj = 5
  W "327", R: Exit Sub
h: E "327"
End Sub
Sub T328()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Obj = d: o.Obj = 5
  W "328", R: Exit Sub
h: E "328"
End Sub
Sub T329()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.VF = Array(4, 5): R = o.VF(1)
  W "329", R: Exit Sub
h: E "329"
End Sub
Sub T330()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.VF = Array(4, 5): R = CallByName(o, "VF", VbGet, 1)
  W "330", R: Exit Sub
h: E "330"
End Sub
Sub T331()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.VF = Array(4, 5): CallByName o, "VF", VbLet, 1, 6: R = o.VF(1)
  W "331", R: Exit Sub
h: E "331"
End Sub
Sub T332()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.P = 3: R = o.P(1, 2)
  W "332", R: Exit Sub
h: E "332"
End Sub
Sub T333()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Add = 5
  W "333", R: Exit Sub
h: E "333"
End Sub
Sub T334()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Add = d
  W "334", R: Exit Sub
h: E "334"
End Sub
Sub T335()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.RO = d
  W "335", R: Exit Sub
h: E "335"
End Sub
Sub T336()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Fld = d
  W "336", R: Exit Sub
h: E "336"
End Sub
Sub T337()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Nope = 5
  W "337", R: Exit Sub
h: E "337"
End Sub
Sub T338()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.Nope = d
  W "338", R: Exit Sub
h: E "338"
End Sub
Sub T339()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.VF = New C: CallByName o, "VF", VbLet, "k", 5
  W "339", R: Exit Sub
h: E "339"
End Sub
Sub T340()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.VF = New Collection: o.VF.Add 8: R = CallByName(o, "VF", VbGet, 1)
  W "340", R: Exit Sub
h: E "340"
End Sub
Sub T341()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set o.VF = New Collection: CallByName o, "VF", VbLet, 1, 5
  W "341", R: Exit Sub
h: E "341"
End Sub
Sub T342()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "ByRefP", VbLet, 3: R = o.P
  W "342", R: Exit Sub
h: E "342"
End Sub
Sub T343()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "ByRefP", VbLet, "x": R = o.P
  W "343", R: Exit Sub
h: E "343"
End Sub
Sub T344()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Text", VbLet, d: R = o.P
  W "344", R: Exit Sub
h: E "344"
End Sub
Sub T345()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Text", VbLet, Null: R = o.P
  W "345", R: Exit Sub
h: E "345"
End Sub
Sub T346()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Ob", VbSet, 5: R = o.P
  W "346", R: Exit Sub
h: E "346"
End Sub
Sub T347()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  CallByName o, "Ob", VbSet, Nothing: R = o.P
  W "347", R: Exit Sub
h: E "347"
End Sub
Sub T348()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = "a" & o
  W "348", R: Exit Sub
h: E "348"
End Sub
Sub T349()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = "a" & d
  W "349", R: Exit Sub
h: E "349"
End Sub
Sub T350()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = "a" & x
  W "350", R: Exit Sub
h: E "350"
End Sub
Sub T351()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.P = o: R = o.P
  W "351", R: Exit Sub
h: E "351"
End Sub
Sub T352()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.P = d: R = o.P
  W "352", R: Exit Sub
h: E "352"
End Sub
Sub T353()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.P = x: R = o.P
  W "353", R: Exit Sub
h: E "353"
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
  T118
  T119
  T120
  T121
  T122
  T123
  T124
  T125
  T126
  T127
  T128
  T129
  T130
  T131
  T132
  T133
  T134
  T135
  T136
  T137
  T138
  T139
  T140
  T141
  T142
  T143
  T144
  T145
  T146
  T147
  T148
  T149
  T150
  T151
  T152
  T153
  T154
  T155
  T156
  T157
  T158
  T159
  T160
  T161
  T162
  T163
  T164
  T165
  T166
  T167
  T168
  T169
  T170
  T171
  T172
  T173
  T174
  T175
  T176
  T177
  T178
  T179
  T180
  T181
  T182
  T183
  T184
  T185
  T186
  T187
  T188
  T189
  T190
  T191
  T192
  T193
  T194
  T195
  T196
  T197
  T198
  T199
  T200
  T201
  T202
  T203
  T204
  T205
  T206
  T207
  T208
  T209
  T210
  T211
  T212
  T213
  T214
  T215
  T216
  T217
  T218
  T219
  T220
  T221
  T222
  T223
  T224
  T225
  T226
  T227
  T228
  T229
  T230
  T231
  T232
  T233
  T234
  T235
  T236
  T237
  T238
  T239
  T240
  T241
  T242
  T243
  T244
  T245
  T246
  T247
  T248
  T249
  T250
  T251
  T252
  T253
  T254
  T255
  T256
  T257
  T258
  T259
  T260
  T261
  T262
  T263
  T264
  T265
  T266
  T267
  T268
  T269
  T270
  T271
  T272
  T273
  T274
  T275
  T276
  T277
  T278
  T279
  T280
  T281
  T282
  T283
  T284
  T285
  T286
  T287
  T288
  T289
  T290
  T291
  T292
  T293
  T294
  T295
  T296
  T297
  T298
  T299
  T300
  T301
  T302
  T303
  T304
  T305
  T306
  T307
  T308
  T309
  T310
  T311
  T312
  T313
  T314
  T315
  T316
  T317
  T318
  T319
  T320
  T321
  T322
  T323
  T324
  T325
  T326
  T327
  T328
  T329
  T330
  T331
  T332
  T333
  T334
  T335
  T336
  T337
  T338
  T339
  T340
  T341
  T342
  T343
  T344
  T345
  T346
  T347
  T348
  T349
  T350
  T351
  T352
  T353
  Close #F
End Sub
