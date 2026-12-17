Attribute VB_Name = "M"
Option Explicit
Dim F As Integer
Private Type RT
  L As Long
  I As Integer
  V As Variant
  O As Object
  S As String
  A(2) As Integer
End Type
Sub W(ByVal n As String, ByVal r As Variant)
  If IsObject(r) Then r = "obj " & TypeName(r)
  Print #F, n & ": " & TypeName(r) & ":" & r
End Sub
Sub E(ByVal n As String)
  Print #F, n & ": err " & Err.Number & " " & Err.Description & " [" & Err.Source & "]"
End Sub
Sub Two(V As Variant, ByVal x As Variant)
  V = x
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
Sub T354()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL 5, 7: R = "ok"
  W "354", R: Exit Sub
h: E "354"
End Sub
Sub T355()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL "5", 7: R = "ok"
  W "355", R: Exit Sub
h: E "355"
End Sub
Sub T356()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL "z", 7: R = "ok"
  W "356", R: Exit Sub
h: E "356"
End Sub
Sub T357()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL (v), 7: R = "ok"
  W "357", R: Exit Sub
h: E "357"
End Sub
Sub T358()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: i = 5: o.PutL (i), 7: R = "ok"
  W "358", R: Exit Sub
h: E "358"
End Sub
Sub T359()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: i = 5: o.PutL i + 1, 7: R = "ok"
  W "359", R: Exit Sub
h: E "359"
End Sub
Sub T360()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = Empty: o.PutL v, 7: R = v
  W "360", R: Exit Sub
h: E "360"
End Sub
Sub T361()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 5&: o.PutL v, 7: R = v
  W "361", R: Exit Sub
h: E "361"
End Sub
Sub T362()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = Null: o.PutL v, 7: R = v
  W "362", R: Exit Sub
h: E "362"
End Sub
Sub T363()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Integer: o.PutL a(0), 7: R = a(0)
  W "363", R: Exit Sub
h: E "363"
End Sub
Sub T364()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Variant: a(0) = 5: o.PutL a(0), 7: R = a(0)
  W "364", R: Exit Sub
h: E "364"
End Sub
Sub T365()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Variant: a(0) = 5&: o.PutL a(0), 7: R = a(0)
  W "365", R: Exit Sub
h: E "365"
End Sub
Sub T366()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Long: o.PutL a(0), 7: R = a(0)
  W "366", R: Exit Sub
h: E "366"
End Sub
Sub T367()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = 5: o.PutL o.Fld, 7: R = o.Fld
  W "367", R: Exit Sub
h: E "367"
End Sub
Sub T368()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "5": o.PutL s, 7: R = s
  W "368", R: Exit Sub
h: E "368"
End Sub
Sub T369()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim b As Byte: b = 5: o.PutL b, 7: R = b
  W "369", R: Exit Sub
h: E "369"
End Sub
Sub T370()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim b As VbMsgBoxResult: b = 5: o.PutL b, 7: R = b
  W "370", R: Exit Sub
h: E "370"
End Sub
Sub T371()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim b As Boolean: o.PutL b, 7: R = b
  W "371", R: Exit Sub
h: E "371"
End Sub
Sub T372()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim g As Double: o.PutL g, 7: R = g
  W "372", R: Exit Sub
h: E "372"
End Sub
Sub T373()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutI n, 7: R = n
  W "373", R: Exit Sub
h: E "373"
End Sub
Sub T374()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutI 5, 7: R = "ok"
  W "374", R: Exit Sub
h: E "374"
End Sub
Sub T375()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutI 70000, 7: R = "ok"
  W "375", R: Exit Sub
h: E "375"
End Sub
Sub T376()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.PutI i, 7: R = i
  W "376", R: Exit Sub
h: E "376"
End Sub
Sub T377()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutD n, 7: R = n
  W "377", R: Exit Sub
h: E "377"
End Sub
Sub T378()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim g As Single: o.PutD g, 7: R = g
  W "378", R: Exit Sub
h: E "378"
End Sub
Sub T379()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim g As Double: o.PutD g, 7: R = g
  W "379", R: Exit Sub
h: E "379"
End Sub
Sub T380()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutS n, 7: R = n
  W "380", R: Exit Sub
h: E "380"
End Sub
Sub T381()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: o.PutS s, 7: R = s
  W "381", R: Exit Sub
h: E "381"
End Sub
Sub T382()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = "a": o.PutS v, 7: R = v
  W "382", R: Exit Sub
h: E "382"
End Sub
Sub T383()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 5: o.PutS v, 7: R = v
  W "383", R: Exit Sub
h: E "383"
End Sub
Sub T384()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutB n, 7: R = n
  W "384", R: Exit Sub
h: E "384"
End Sub
Sub T385()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim b As Boolean: o.PutB b, 7: R = b
  W "385", R: Exit Sub
h: E "385"
End Sub
Sub T386()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As Date: o.PutT t, 7: R = t
  W "386", R: Exit Sub
h: E "386"
End Sub
Sub T387()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutT n, 7: R = n
  W "387", R: Exit Sub
h: E "387"
End Sub
Sub T388()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim y As Currency: o.PutC y, 7: R = y
  W "388", R: Exit Sub
h: E "388"
End Sub
Sub T389()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutC n, 7: R = n
  W "389", R: Exit Sub
h: E "389"
End Sub
Sub T390()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutO x, d: R = TypeName(x)
  W "390", R: Exit Sub
h: E "390"
End Sub
Sub T391()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutO v, d: R = TypeName(v)
  W "391", R: Exit Sub
h: E "391"
End Sub
Sub T392()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = Empty: o.PutO v, d: R = TypeName(v)
  W "392", R: Exit Sub
h: E "392"
End Sub
Sub T393()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: o.PutO v, d: R = TypeName(v)
  W "393", R: Exit Sub
h: E "393"
End Sub
Sub T394()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: o.PutO k, o: R = TypeName(k)
  W "394", R: Exit Sub
h: E "394"
End Sub
Sub T395()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New C: o.PutO k, o: R = TypeName(k)
  W "395", R: Exit Sub
h: E "395"
End Sub
Sub T396()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: o.PutO k, d: R = TypeName(k)
  W "396", R: Exit Sub
h: E "396"
End Sub
Sub T397()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: o.PutK k, o: R = TypeName(k)
  W "397", R: Exit Sub
h: E "397"
End Sub
Sub T398()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutK x, o: R = TypeName(x)
  W "398", R: Exit Sub
h: E "398"
End Sub
Sub T399()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = d: o.PutK x, o: R = TypeName(x)
  W "399", R: Exit Sub
h: E "399"
End Sub
Sub T400()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = o: o.PutK x, o: R = TypeName(x)
  W "400", R: Exit Sub
h: E "400"
End Sub
Sub T401()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutK n, o: R = TypeName(n)
  W "401", R: Exit Sub
h: E "401"
End Sub
Sub T402()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: R = o.Ref(i)
  W "402", R: Exit Sub
h: E "402"
End Sub
Sub T403()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Ref(n) & n
  W "403", R: Exit Sub
h: E "403"
End Sub
Sub T404()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.Ref(i) = 4: R = o.P
  W "404", R: Exit Sub
h: E "404"
End Sub
Sub T405()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Ref(n) = 4: R = o.P
  W "405", R: Exit Sub
h: E "405"
End Sub
Sub T406()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 5: o.Ref(v) = 4: R = o.P
  W "406", R: Exit Sub
h: E "406"
End Sub
Sub T407()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Ref", VbGet, v)
  W "407", R: Exit Sub
h: E "407"
End Sub
Sub T408()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = 5: CallByName o, "Ref", VbLet, v, 4: R = o.P
  W "408", R: Exit Sub
h: E "408"
End Sub
Sub T409()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.PutL N:=i, x:=5: R = i
  W "409", R: Exit Sub
h: E "409"
End Sub
Sub T410()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.Bump i, v: R = i
  W "410", R: Exit Sub
h: E "410"
End Sub
Sub T411()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.Bump v:=v, N:=i: R = i
  W "411", R: Exit Sub
h: E "411"
End Sub
Sub T412()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": Set x = New D: x.Val = "dv": o.Store s, x: R = s
  W "412", R: Exit Sub
h: E "412"
End Sub
Sub T413()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": o.Store s, o: R = s
  W "413", R: Exit Sub
h: E "413"
End Sub
Sub T414()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": o.Store s, Null: R = s
  W "414", R: Exit Sub
h: E "414"
End Sub
Sub T415()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New D: k.Val = 7: o.Store n, k: R = n
  W "415", R: Exit Sub
h: E "415"
End Sub
Sub T416()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store n, o: R = n
  W "416", R: Exit Sub
h: E "416"
End Sub
Sub T417()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Store n, d: R = n
  W "417", R: Exit Sub
h: E "417"
End Sub
Sub T418()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, s As String: c.Store s, d: R = s
  W "418", R: Exit Sub
h: E "418"
End Sub
Sub T419()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, s As String: c.Store s, o: R = s
  W "419", R: Exit Sub
h: E "419"
End Sub
Sub T420()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Store n, "x": R = n
  W "420", R: Exit Sub
h: E "420"
End Sub
Sub T421()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Store x, 5: R = TypeName(x)
  W "421", R: Exit Sub
h: E "421"
End Sub
Sub T422()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: Set x = New D: c.Store x, 5: R = TypeName(x) & x
  W "422", R: Exit Sub
h: E "422"
End Sub
Sub T423()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: Set x = o: c.Store x, 5: R = TypeName(x)
  W "423", R: Exit Sub
h: E "423"
End Sub
Sub T424()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: Set x = d: c.Store x, 5: R = TypeName(x)
  W "424", R: Exit Sub
h: E "424"
End Sub
Sub T425()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New D: o.Store x, 5: R = TypeName(x) & x
  W "425", R: Exit Sub
h: E "425"
End Sub
Sub T426()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = o: o.Store x, 5: R = TypeName(x)
  W "426", R: Exit Sub
h: E "426"
End Sub
Sub T427()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = d: o.Store x, 5: R = TypeName(x)
  W "427", R: Exit Sub
h: E "427"
End Sub
Sub T428()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: o.Store v, 5: R = TypeName(v)
  W "428", R: Exit Sub
h: E "428"
End Sub
Sub T429()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = New D: o.Store v, 5: R = TypeName(v)
  W "429", R: Exit Sub
h: E "429"
End Sub
Sub T430()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: o.Store v, 5: R = TypeName(v)
  W "430", R: Exit Sub
h: E "430"
End Sub
Sub T431()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: o.Store k, 5: R = TypeName(k)
  W "431", R: Exit Sub
h: E "431"
End Sub
Sub T432()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New D: o.Store k, 5: R = TypeName(k) & k
  W "432", R: Exit Sub
h: E "432"
End Sub
Sub T433()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New C: o.Store k, d: R = TypeName(k)
  W "433", R: Exit Sub
h: E "433"
End Sub
Sub T434()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New C: o.Store k, Nothing: R = TypeName(k)
  W "434", R: Exit Sub
h: E "434"
End Sub
Sub T435()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Two x, 5: R = Err.Number & o.P
  W "435", R: Exit Sub
h: E "435"
End Sub
Sub T436()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As Collection: Set k = New Collection: R = k.Item(9)
  W "436", R: Exit Sub
h: E "436"
End Sub
Sub T437()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As Collection: Set k = New Collection: R = k(1)
  W "437", R: Exit Sub
h: E "437"
End Sub
Sub T438()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As Collection: Set k = New Collection: k.Remove 3
  W "438", R: Exit Sub
h: E "438"
End Sub
Sub T439()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As Collection: Set k = New Collection: R = k("z")
  W "439", R: Exit Sub
h: E "439"
End Sub
Sub T440()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x("z")
  W "440", R: Exit Sub
h: E "440"
End Sub
Sub T441()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Remove "z"
  W "441", R: Exit Sub
h: E "441"
End Sub
Sub T442()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = New Collection: R = v(1)
  W "442", R: Exit Sub
h: E "442"
End Sub
Sub T443()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = New Collection: R = v.Item(0)
  W "443", R: Exit Sub
h: E "443"
End Sub
Sub T444()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1, , 5
  W "444", R: Exit Sub
h: E "444"
End Sub
Sub T445()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1, "a": x.Add 2, "a"
  W "445", R: Exit Sub
h: E "445"
End Sub
Sub T446()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = x(1) & x.Item(1) & x.Count
  W "446", R: Exit Sub
h: E "446"
End Sub
Sub T447()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As Collection: Set k = New Collection: k.Add 1, , 5
  W "447", R: Exit Sub
h: E "447"
End Sub
Sub T448()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Bag(5)
  W "448", R: Exit Sub
h: E "448"
End Sub
Sub T449()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Bag(1)
  W "449", R: Exit Sub
h: E "449"
End Sub
Sub T450()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Bag.Item(5)
  W "450", R: Exit Sub
h: E "450"
End Sub
Sub T451()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: R = c.Bag(5)
  W "451", R: Exit Sub
h: E "451"
End Sub
Sub T452()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: R = c.Bag.Item(5)
  W "452", R: Exit Sub
h: E "452"
End Sub
Sub T453()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: With x: R = .Item(4): End With
  W "453", R: Exit Sub
h: E "453"
End Sub
Sub T454()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise 70000, "S", "T"
  W "454", R: Exit Sub
h: E "454"
End Sub
Sub T455()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise 65536, "S", "T"
  W "455", R: Exit Sub
h: E "455"
End Sub
Sub T456()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise 65535, "S", "T"
  W "456", R: Exit Sub
h: E "456"
End Sub
Sub T457()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise -1, "S", "T"
  W "457", R: Exit Sub
h: E "457"
End Sub
Sub T458()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise &H800A0009, "S", "T"
  W "458", R: Exit Sub
h: E "458"
End Sub
Sub T459()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise &H80070005, "S", "T"
  W "459", R: Exit Sub
h: E "459"
End Sub
Sub T460()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise &H800A0009
  W "460", R: Exit Sub
h: E "460"
End Sub
Sub T461()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise &H80070005
  W "461", R: Exit Sub
h: E "461"
End Sub
Sub T462()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise 0
  W "462", R: Exit Sub
h: E "462"
End Sub
Sub T463()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fld = &H800A0009: c.Fail
  W "463", R: Exit Sub
h: E "463"
End Sub
Sub T464()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fld = &H80070005: c.Fail
  W "464", R: Exit Sub
h: E "464"
End Sub
Sub T465()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fld = 70000: c.Fail
  W "465", R: Exit Sub
h: E "465"
End Sub
Sub T466()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80004005: o.Fail
  W "466", R: Exit Sub
h: E "466"
End Sub
Sub T467()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80040009: o.Fail
  W "467", R: Exit Sub
h: E "467"
End Sub
Sub T468()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H800A0009: o.Fail
  W "468", R: Exit Sub
h: E "468"
End Sub
Sub T469()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H800A0400: o.Fail
  W "469", R: Exit Sub
h: E "469"
End Sub
Sub T470()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80070005: o.Fail
  W "470", R: Exit Sub
h: E "470"
End Sub
Sub T471()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80030002: o.Fail
  W "471", R: Exit Sub
h: E "471"
End Sub
Sub T472()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80020006: o.Fail
  W "472", R: Exit Sub
h: E "472"
End Sub
Sub T473()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H8002000B: o.Fail
  W "473", R: Exit Sub
h: E "473"
End Sub
Sub T474()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fld = &H80040154: o.Fail
  W "474", R: Exit Sub
h: E "474"
End Sub
Sub T475()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: R = "a" & k
  W "475", R: Exit Sub
h: E "475"
End Sub
Sub T476()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New C: R = "a" & k
  W "476", R: Exit Sub
h: E "476"
End Sub
Sub T477()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New C: R = k & "a"
  W "477", R: Exit Sub
h: E "477"
End Sub
Sub T478()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o & "a"
  W "478", R: Exit Sub
h: E "478"
End Sub
Sub T479()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o & o
  W "479", R: Exit Sub
h: E "479"
End Sub
Sub T480()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = "a" + o
  W "480", R: Exit Sub
h: E "480"
End Sub
Sub T481()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = 1 + o
  W "481", R: Exit Sub
h: E "481"
End Sub
Sub T482()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = -o
  W "482", R: Exit Sub
h: E "482"
End Sub
Sub T483()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Not o
  W "483", R: Exit Sub
h: E "483"
End Sub
Sub T484()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = (o = 1)
  W "484", R: Exit Sub
h: E "484"
End Sub
Sub T485()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = (x = 1)
  W "485", R: Exit Sub
h: E "485"
End Sub
Sub T486()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = 1 + x
  W "486", R: Exit Sub
h: E "486"
End Sub
Sub T487()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: R = 1 + k
  W "487", R: Exit Sub
h: E "487"
End Sub
Sub T488()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New C: R = (k = 1)
  W "488", R: Exit Sub
h: E "488"
End Sub
Sub T489()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  If o Then R = 1
  W "489", R: Exit Sub
h: E "489"
End Sub
Sub T490()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  If x Then R = 1
  W "490", R: Exit Sub
h: E "490"
End Sub
Sub T491()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = o
  W "491", R: Exit Sub
h: E "491"
End Sub
Sub T492()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = x
  W "492", R: Exit Sub
h: E "492"
End Sub
Sub T493()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  n = o
  W "493", R: Exit Sub
h: E "493"
End Sub
Sub T494()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  n = x
  W "494", R: Exit Sub
h: E "494"
End Sub
Sub T495()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = o
  W "495", R: Exit Sub
h: E "495"
End Sub
Sub T496()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = x
  W "496", R: Exit Sub
h: E "496"
End Sub
Sub T497()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New C: n = k
  W "497", R: Exit Sub
h: E "497"
End Sub
Sub T498()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: n = k
  W "498", R: Exit Sub
h: E "498"
End Sub
Sub T499()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As C: Dim s As String: s = k
  W "499", R: Exit Sub
h: E "499"
End Sub
Sub T500()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CStr(o)
  W "500", R: Exit Sub
h: E "500"
End Sub
Sub T501()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CStr(x)
  W "501", R: Exit Sub
h: E "501"
End Sub
Sub T502()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CLng(o)
  W "502", R: Exit Sub
h: E "502"
End Sub
Sub T503()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CLng(x)
  W "503", R: Exit Sub
h: E "503"
End Sub
Sub T504()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Len(o)
  W "504", R: Exit Sub
h: E "504"
End Sub
Sub T505()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Len(x)
  W "505", R: Exit Sub
h: E "505"
End Sub
Sub T506()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Left(o, 1)
  W "506", R: Exit Sub
h: E "506"
End Sub
Sub T507()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Left(x, 1)
  W "507", R: Exit Sub
h: E "507"
End Sub
Sub T508()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = UCase(o)
  W "508", R: Exit Sub
h: E "508"
End Sub
Sub T509()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Array(1, 2)(o)
  W "509", R: Exit Sub
h: E "509"
End Sub
Sub T510()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(3) As Long: R = a(o)
  W "510", R: Exit Sub
h: E "510"
End Sub
Sub T511()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(3) As Long: R = a(x)
  W "511", R: Exit Sub
h: E "511"
End Sub
Sub T512()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: R = "a" & v
  W "512", R: Exit Sub
h: E "512"
End Sub
Sub T513()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = "a" & v
  W "513", R: Exit Sub
h: E "513"
End Sub
Sub T514()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: R = 1 + v
  W "514", R: Exit Sub
h: E "514"
End Sub
Sub T515()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = 1 + v
  W "515", R: Exit Sub
h: E "515"
End Sub
Sub T516()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = "a" & d
  W "516", R: Exit Sub
h: E "516"
End Sub
Sub T517()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = 1 + d
  W "517", R: Exit Sub
h: E "517"
End Sub
Sub T518()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = (d = 1)
  W "518", R: Exit Sub
h: E "518"
End Sub
Sub T519()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  n = d
  W "519", R: Exit Sub
h: E "519"
End Sub
Sub T520()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = "a" & x
  W "520", R: Exit Sub
h: E "520"
End Sub
Sub T521()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: n = x
  W "521", R: Exit Sub
h: E "521"
End Sub
Sub T522()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Select Case o: Case 1: R = 1: End Select
  W "522", R: Exit Sub
h: E "522"
End Sub
Sub T523()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Select Case x: Case 1: R = 1: End Select
  W "523", R: Exit Sub
h: E "523"
End Sub
Sub T524()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Long: For i = o To 3: Next
  W "524", R: Exit Sub
h: E "524"
End Sub
Sub T525()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Print #F, o;
  W "525", R: Exit Sub
h: E "525"
End Sub
Sub T526()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Print #F, x;
  W "526", R: Exit Sub
h: E "526"
End Sub
Sub T527()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Chr(o)
  W "527", R: Exit Sub
h: E "527"
End Sub
Sub T528()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Asc(o)
  W "528", R: Exit Sub
h: E "528"
End Sub
Sub T529()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New D: x.Val = 3: R = "a" & x
  W "529", R: Exit Sub
h: E "529"
End Sub
Sub T530()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New D: x.Val = 3: R = 1 + x
  W "530", R: Exit Sub
h: E "530"
End Sub
Sub T531()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New D: Set v = x: x.Val = 3: R = v * v
  W "531", R: Exit Sub
h: E "531"
End Sub
Sub T532()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New D: R = "a" & x
  W "532", R: Exit Sub
h: E "532"
End Sub
Sub T533()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New D: x.Val = Null: R = "a" & x
  W "533", R: Exit Sub
h: E "533"
End Sub
Sub T534()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: Set x = a(1): R = TypeName(x)
  W "534", R: Exit Sub
h: E "534"
End Sub
Sub T535()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: R = TypeName(a(1))
  W "535", R: Exit Sub
h: E "535"
End Sub
Sub T536()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a() As Object: ReDim a(2): Set v = a(2): R = TypeName(v)
  W "536", R: Exit Sub
h: E "536"
End Sub
Sub T537()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a() As Object: ReDim a(2): Set a(0) = d: ReDim Preserve a(4): Set v = a(4): R = TypeName(v) & TypeName(a(0))
  W "537", R: Exit Sub
h: E "537"
End Sub
Sub T538()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: Set a(0) = d: Erase a: Set v = a(0): R = TypeName(v)
  W "538", R: Exit Sub
h: E "538"
End Sub
Sub T539()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: R = VarType(a(1)) & IsObject(a(1)) & (a(1) Is Nothing) & IsEmpty(a(1))
  W "539", R: Exit Sub
h: E "539"
End Sub
Sub T540()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: a(1).Foo
  W "540", R: Exit Sub
h: E "540"
End Sub
Sub T541()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: R = "a" & a(1)
  W "541", R: Exit Sub
h: E "541"
End Sub
Sub T542()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object, q: For Each q In a: R = R & TypeName(q): Next
  W "542", R: Exit Sub
h: E "542"
End Sub
Sub T543()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: v = a: R = TypeName(v) & TypeName(v(1))
  W "543", R: Exit Sub
h: E "543"
End Sub
Sub T544()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: o.Store v, a(1): R = TypeName(v)
  W "544", R: Exit Sub
h: E "544"
End Sub
Sub T545()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: o.PutO a(1), d: R = TypeName(a(1))
  W "545", R: Exit Sub
h: E "545"
End Sub
Sub T546()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As C: o.Store v, a(1): R = TypeName(v)
  W "546", R: Exit Sub
h: E "546"
End Sub
Sub T547()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Collection: Set x = a(1): R = TypeName(x) & TypeName(a(0))
  W "547", R: Exit Sub
h: E "547"
End Sub
Sub T548()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = x.Item(9)
  W "548", R: Exit Sub
h: E "548"
End Sub
Sub T549()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = x.Item(0)
  W "549", R: Exit Sub
h: E "549"
End Sub
Sub T550()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = x.Item(-1)
  W "550", R: Exit Sub
h: E "550"
End Sub
Sub T551()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: x.Remove 3
  W "551", R: Exit Sub
h: E "551"
End Sub
Sub T552()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: x.Remove 0
  W "552", R: Exit Sub
h: E "552"
End Sub
Sub T553()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: x.Add 1, , 5
  W "553", R: Exit Sub
h: E "553"
End Sub
Sub T554()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: x.Add 1, , , 5
  W "554", R: Exit Sub
h: E "554"
End Sub
Sub T555()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: x.Add 1, , 0
  W "555", R: Exit Sub
h: E "555"
End Sub
Sub T556()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = x("z")
  W "556", R: Exit Sub
h: E "556"
End Sub
Sub T557()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: x.Remove 1: R = x(1)
  W "557", R: Exit Sub
h: E "557"
End Sub
Sub T558()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = CallByName(x, "Item", VbMethod, 9)
  W "558", R: Exit Sub
h: E "558"
End Sub
Sub T559()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = CallByName(x, "Item", VbMethod, 9)
  W "559", R: Exit Sub
h: E "559"
End Sub
Sub T560()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: CallByName x, "Remove", VbMethod, 9
  W "560", R: Exit Sub
h: E "560"
End Sub
Sub T561()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: x.Add 1: R = x(Null)
  W "561", R: Exit Sub
h: E "561"
End Sub
Sub T562()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x(Null)
  W "562", R: Exit Sub
h: E "562"
End Sub
Sub T563()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = New Collection: R = x(o)
  W "563", R: Exit Sub
h: E "563"
End Sub
Sub T564()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": On Error Resume Next: o.Store s, o: R = s & Err.Number
  W "564", R: Exit Sub
h: E "564"
End Sub
Sub T565()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: Err.Number = 70000: R = Err.Number
  W "565", R: Exit Sub
h: E "565"
End Sub
Sub T566()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: Err.Number = &H800A0009: R = Err.Number & Err.Description
  W "566", R: Exit Sub
h: E "566"
End Sub
Sub T567()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Error &H800A0009
  W "567", R: Exit Sub
h: E "567"
End Sub
Sub T568()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Error 70000
  W "568", R: Exit Sub
h: E "568"
End Sub
Sub T569()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: n = o.Many(i, n, v)
  W "569", R: Exit Sub
h: E "569"
End Sub
Sub T570()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.Hid i
  W "570", R: Exit Sub
h: E "570"
End Sub
Sub T571()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.PutL i
  W "571", R: Exit Sub
h: E "571"
End Sub
Sub T572()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Ref(n): R = R & n
  W "572", R: Exit Sub
h: E "572"
End Sub
Sub T573()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: R = c.Ref(n) & n
  W "573", R: Exit Sub
h: E "573"
End Sub
Sub T574()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: R = c.Ref(n): R = R & n
  W "574", R: Exit Sub
h: E "574"
End Sub
Sub T575()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: R = n & c.Ref(n) & n
  W "575", R: Exit Sub
h: E "575"
End Sub
Sub T576()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Two n, 7: R = n & o.P
  W "576", R: Exit Sub
h: E "576"
End Sub
Sub T577()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = (v = 1)
  W "577", R: Exit Sub
h: E "577"
End Sub
Sub T578()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: n = v
  W "578", R: Exit Sub
h: E "578"
End Sub
Sub T579()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: Dim s As String: s = v
  W "579", R: Exit Sub
h: E "579"
End Sub
Sub T580()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = Len(v)
  W "580", R: Exit Sub
h: E "580"
End Sub
Sub T581()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = CStr(v)
  W "581", R: Exit Sub
h: E "581"
End Sub
Sub T582()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = UCase(v)
  W "582", R: Exit Sub
h: E "582"
End Sub
Sub T583()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = v
  W "583", R: Exit Sub
h: E "583"
End Sub
Sub T584()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: If v Then R = 1
  W "584", R: Exit Sub
h: E "584"
End Sub
Sub T585()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = -v
  W "585", R: Exit Sub
h: E "585"
End Sub
Sub T586()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: R = CStr(v)
  W "586", R: Exit Sub
h: E "586"
End Sub
Sub T587()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: n = v
  W "587", R: Exit Sub
h: E "587"
End Sub
Sub T588()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: R = Len(v)
  W "588", R: Exit Sub
h: E "588"
End Sub
Sub T589()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: R = v
  W "589", R: Exit Sub
h: E "589"
End Sub
Sub T590()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = o: R = (v = 1)
  W "590", R: Exit Sub
h: E "590"
End Sub
Sub T591()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = d: R = "a" & v
  W "591", R: Exit Sub
h: E "591"
End Sub
Sub T592()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = d: n = v
  W "592", R: Exit Sub
h: E "592"
End Sub
Sub T593()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = New D: R = Len(v)
  W "593", R: Exit Sub
h: E "593"
End Sub
Sub T594()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o.Bump(n, v) & n
  W "594", R: Exit Sub
h: E "594"
End Sub
Sub T595()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Array(o)(0) & "a"
  W "595", R: Exit Sub
h: E "595"
End Sub
Sub T596()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Variant: Set a(0) = o: R = "a" & a(0)
  W "596", R: Exit Sub
h: E "596"
End Sub
Sub T597()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Variant: Set a(0) = Nothing: R = "a" & a(0)
  W "597", R: Exit Sub
h: E "597"
End Sub
Sub T598()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL (n), 7: R = n
  W "598", R: Exit Sub
h: E "598"
End Sub
Sub T599()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL (n) + 1, 7: R = n
  W "599", R: Exit Sub
h: E "599"
End Sub
Sub T600()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL ((n)), 7: R = n
  W "600", R: Exit Sub
h: E "600"
End Sub
Sub T601()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL (n), (7): R = n
  W "601", R: Exit Sub
h: E "601"
End Sub
Sub T602()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Bump (n): R = n
  W "602", R: Exit Sub
h: E "602"
End Sub
Sub T603()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Bump (n), v: R = n & v
  W "603", R: Exit Sub
h: E "603"
End Sub
Sub T604()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.PutL (n), 7: R = n
  W "604", R: Exit Sub
h: E "604"
End Sub
Sub T605()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.PutL (n) + 1, 7: R = n
  W "605", R: Exit Sub
h: E "605"
End Sub
Sub T606()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.PutL (i), 7: R = i
  W "606", R: Exit Sub
h: E "606"
End Sub
Sub T607()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutL n:=(n), x:=7: R = n
  W "607", R: Exit Sub
h: E "607"
End Sub
Sub T608()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = IsNumeric(o)
  W "608", R: Exit Sub
h: E "608"
End Sub
Sub T609()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = IsNumeric(x)
  W "609", R: Exit Sub
h: E "609"
End Sub
Sub T610()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = IsDate(o)
  W "610", R: Exit Sub
h: E "610"
End Sub
Sub T611()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = IsDate(x)
  W "611", R: Exit Sub
h: E "611"
End Sub
Sub T612()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Format(o)
  W "612", R: Exit Sub
h: E "612"
End Sub
Sub T613()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Format(x)
  W "613", R: Exit Sub
h: E "613"
End Sub
Sub T614()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Str(o)
  W "614", R: Exit Sub
h: E "614"
End Sub
Sub T615()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Val(o)
  W "615", R: Exit Sub
h: E "615"
End Sub
Sub T616()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Trim(x)
  W "616", R: Exit Sub
h: E "616"
End Sub
Sub T617()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Hex(o)
  W "617", R: Exit Sub
h: E "617"
End Sub
Sub T618()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Abs(o)
  W "618", R: Exit Sub
h: E "618"
End Sub
Sub T619()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Abs(x)
  W "619", R: Exit Sub
h: E "619"
End Sub
Sub T620()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Int(x)
  W "620", R: Exit Sub
h: E "620"
End Sub
Sub T621()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = InStr(o, "a")
  W "621", R: Exit Sub
h: E "621"
End Sub
Sub T622()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = InStr("a", x)
  W "622", R: Exit Sub
h: E "622"
End Sub
Sub T623()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Replace(o, "a", "b")
  W "623", R: Exit Sub
h: E "623"
End Sub
Sub T624()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Choose(o, 1, 2)
  W "624", R: Exit Sub
h: E "624"
End Sub
Sub T625()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = IIf(x, 1, 2)
  W "625", R: Exit Sub
h: E "625"
End Sub
Sub T626()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CBool(o)
  W "626", R: Exit Sub
h: E "626"
End Sub
Sub T627()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CDate(x)
  W "627", R: Exit Sub
h: E "627"
End Sub
Sub T628()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CVar(o)
  W "628", R: Exit Sub
h: E "628"
End Sub
Sub T629()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CVar(x)
  W "629", R: Exit Sub
h: E "629"
End Sub
Sub T630()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = IsNull(o) & IsEmpty(o) & IsArray(o) & IsError(o) & IsMissing(o)
  W "630", R: Exit Sub
h: E "630"
End Sub
Sub T631()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = IsNull(x) & IsEmpty(x) & IsArray(x) & IsError(x) & IsMissing(x)
  W "631", R: Exit Sub
h: E "631"
End Sub
Sub T632()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = IsNumeric(v)
  W "632", R: Exit Sub
h: E "632"
End Sub
Sub T633()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = Abs(v)
  W "633", R: Exit Sub
h: E "633"
End Sub
Sub T634()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = v And 1
  W "634", R: Exit Sub
h: E "634"
End Sub
Sub T635()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = Not v
  W "635", R: Exit Sub
h: E "635"
End Sub
Sub T636()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = (v > "a")
  W "636", R: Exit Sub
h: E "636"
End Sub
Sub T637()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set v = Nothing: R = v * 2
  W "637", R: Exit Sub
h: E "637"
End Sub
Sub T638()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = x Like "a"
  W "638", R: Exit Sub
h: E "638"
End Sub
Sub T639()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o Like "a"
  W "639", R: Exit Sub
h: E "639"
End Sub
Sub T640()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = x And 1
  W "640", R: Exit Sub
h: E "640"
End Sub
Sub T641()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o And 1
  W "641", R: Exit Sub
h: E "641"
End Sub
Sub T642()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = (x = "a")
  W "642", R: Exit Sub
h: E "642"
End Sub
Sub T643()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = (x = o)
  W "643", R: Exit Sub
h: E "643"
End Sub
Sub T644()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = (x = Null)
  W "644", R: Exit Sub
h: E "644"
End Sub
Sub T645()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = x & Null
  W "645", R: Exit Sub
h: E "645"
End Sub
Sub T646()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Null & o
  W "646", R: Exit Sub
h: E "646"
End Sub
Sub T647()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = o * Null
  W "647", R: Exit Sub
h: E "647"
End Sub
Sub T648()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = Not x
  W "648", R: Exit Sub
h: E "648"
End Sub
Sub T649()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = -x
  W "649", R: Exit Sub
h: E "649"
End Sub
Sub T650()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = x ^ 2
  W "650", R: Exit Sub
h: E "650"
End Sub
Sub T651()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  While x: Wend
  W "651", R: Exit Sub
h: E "651"
End Sub
Sub T652()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Do Until o: Loop
  W "652", R: Exit Sub
h: E "652"
End Sub
Sub T653()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(3) As Variant: R = a(x)
  W "653", R: Exit Sub
h: E "653"
End Sub
Sub T654()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(3) As Long: a(1) = x
  W "654", R: Exit Sub
h: E "654"
End Sub
Sub T655()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(3) As Long: a(1) = o
  W "655", R: Exit Sub
h: E "655"
End Sub
Sub T656()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(3) As Variant: a(1) = x
  W "656", R: Exit Sub
h: E "656"
End Sub
Sub T657()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(3) As Variant: a(1) = o
  W "657", R: Exit Sub
h: E "657"
End Sub
Sub T658()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: Mid(s, 1) = o
  W "658", R: Exit Sub
h: E "658"
End Sub
Sub T659()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  n = n + x
  W "659", R: Exit Sub
h: E "659"
End Sub
Sub T660()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = s & x
  W "660", R: Exit Sub
h: E "660"
End Sub
Sub T661()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = s & o
  W "661", R: Exit Sub
h: E "661"
End Sub
Sub T662()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a" & "b" & o
  W "662", R: Exit Sub
h: E "662"
End Sub
Sub T663()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutO 5, d: R = "ok"
  W "663", R: Exit Sub
h: E "663"
End Sub
Sub T664()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutO (v), d: R = "ok"
  W "664", R: Exit Sub
h: E "664"
End Sub
Sub T665()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.PutO o.Fld, d: R = "ok"
  W "665", R: Exit Sub
h: E "665"
End Sub
Sub T666()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: t.L = 1: o.PutL t.L, 7: R = t.L
  W "666", R: Exit Sub
h: E "666"
End Sub
Sub T667()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: t.I = 1: o.PutL t.I, 7: R = t.I
  W "667", R: Exit Sub
h: E "667"
End Sub
Sub T668()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: t.V = 1: o.PutL t.V, 7: R = t.V
  W "668", R: Exit Sub
h: E "668"
End Sub
Sub T669()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: t.V = 1: o.Two t.V, 7: R = t.V
  W "669", R: Exit Sub
h: E "669"
End Sub
Sub T670()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: o.Two t.I, 7: R = t.I
  W "670", R: Exit Sub
h: E "670"
End Sub
Sub T671()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: o.PutO t.O, d: R = TypeName(t.O)
  W "671", R: Exit Sub
h: E "671"
End Sub
Sub T672()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: o.Two t.S, 7: R = t.S
  W "672", R: Exit Sub
h: E "672"
End Sub
Sub T673()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim t As RT: o.Two t.A(1), 7: R = t.A(1)
  W "673", R: Exit Sub
h: E "673"
End Sub
Sub T674()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Two n, 7: R = n
  W "674", R: Exit Sub
h: E "674"
End Sub
Sub T675()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: v = "x": c.Two v, 7: R = v
  W "675", R: Exit Sub
h: E "675"
End Sub
Sub T676()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.Two i, 70000: R = i
  W "676", R: Exit Sub
h: E "676"
End Sub
Sub T677()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.Two i, 7: R = i
  W "677", R: Exit Sub
h: E "677"
End Sub
Sub T678()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.Two i, "z": R = i
  W "678", R: Exit Sub
h: E "678"
End Sub
Sub T679()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, a(1) As Integer: c.Two a(1), 7: R = a(1)
  W "679", R: Exit Sub
h: E "679"
End Sub
Sub T680()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, t As RT: c.Two t.I, 7: R = t.I
  W "680", R: Exit Sub
h: E "680"
End Sub
Sub T681()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, b As Date: c.Two b, 7: R = b
  W "681", R: Exit Sub
h: E "681"
End Sub
Sub T682()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Two n, 7: R = n
  W "682", R: Exit Sub
h: E "682"
End Sub
Sub T683()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: Two i, 7: R = i
  W "683", R: Exit Sub
h: E "683"
End Sub
Sub T684()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: Two i, 70000: R = i
  W "684", R: Exit Sub
h: E "684"
End Sub
Sub T685()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String * 3: Two s, "abcde": R = s
  W "685", R: Exit Sub
h: E "685"
End Sub
Sub T686()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As String: Two a(1), 7: R = a(1)
  W "686", R: Exit Sub
h: E "686"
End Sub
Sub T687()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Two x, 7: R = TypeName(x)
  W "687", R: Exit Sub
h: E "687"
End Sub
Sub T688()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As C: Two c, 7: R = TypeName(c)
  W "688", R: Exit Sub
h: E "688"
End Sub
Sub T689()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: Two (i), 7: R = i
  W "689", R: Exit Sub
h: E "689"
End Sub
Sub T690()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String * 3: o.PutS s, "wxyz": R = s
  W "690", R: Exit Sub
h: E "690"
End Sub
Sub T691()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, s As String * 3: c.PutS s, "wxyz": R = s
  W "691", R: Exit Sub
h: E "691"
End Sub
Sub T692()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String * 3: o.Two s, 7: R = s & "|"
  W "692", R: Exit Sub
h: E "692"
End Sub
Sub T693()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String * 3: o.Two s, o: R = s & "|"
  W "693", R: Exit Sub
h: E "693"
End Sub
Sub T694()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, t As RT: c.PutS t.S, "wxyz": R = t.S
  W "694", R: Exit Sub
h: E "694"
End Sub
Sub T695()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(2) As String * 3: Two a(1), "wxyz": R = a(1)
  W "695", R: Exit Sub
h: E "695"
End Sub
Sub T696()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(2) As String * 3: o.PutS a(1), "wxyz": R = a(1)
  W "696", R: Exit Sub
h: E "696"
End Sub
Sub T697()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object, q As Variant: q = a: Set q(1) = o: R = TypeName(q(1)) & TypeName(q(0)) & TypeName(a(1))
  W "697", R: Exit Sub
h: E "697"
End Sub
Sub T698()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: Two a(1), o: R = TypeName(a(1))
  W "698", R: Exit Sub
h: E "698"
End Sub
Sub T699()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: Set a(1) = d: Two a(1), 7: R = d.Val
  W "699", R: Exit Sub
h: E "699"
End Sub
Sub T700()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: Two a(1), 7: R = TypeName(a(1))
  W "700", R: Exit Sub
h: E "700"
End Sub
Sub T701()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.Fill 7.6, i: R = i
  W "701", R: Exit Sub
h: E "701"
End Sub
Sub T702()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.Fill 7.6, i: R = i
  W "702", R: Exit Sub
h: E "702"
End Sub
Sub T703()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.Fill 70000, i: R = i
  W "703", R: Exit Sub
h: E "703"
End Sub
Sub T704()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.Fill 70000, i: R = i
  W "704", R: Exit Sub
h: E "704"
End Sub
Sub T705()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.Fill "x", i: R = i
  W "705", R: Exit Sub
h: E "705"
End Sub
Sub T706()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim i As Integer: o.Fill o, i: R = i
  W "706", R: Exit Sub
h: E "706"
End Sub
Sub T707()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, i As Integer: c.Fill o, i: R = i
  W "707", R: Exit Sub
h: E "707"
End Sub
Sub T708()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fill 7, x: R = TypeName(x)
  W "708", R: Exit Sub
h: E "708"
End Sub
Sub T709()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fill 7, x: R = TypeName(x)
  W "709", R: Exit Sub
h: E "709"
End Sub
Sub T710()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fill 7, d: R = TypeName(d)
  W "710", R: Exit Sub
h: E "710"
End Sub
Sub T711()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fill o, d: R = TypeName(d)
  W "711", R: Exit Sub
h: E "711"
End Sub
Sub T712()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  o.Fill o, d: R = TypeName(d)
  W "712", R: Exit Sub
h: E "712"
End Sub
Sub T713()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, s As String * 3: c.Fill "wxyz", s: R = s
  W "713", R: Exit Sub
h: E "713"
End Sub
Sub T714()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String * 3: o.Fill "wxyz", s: R = s
  W "714", R: Exit Sub
h: E "714"
End Sub
Sub T715()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, b As Date: c.Fill 7, b: R = b
  W "715", R: Exit Sub
h: E "715"
End Sub
Sub T716()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, a(2) As Integer: c.Fill 7, a(1): R = a(1)
  W "716", R: Exit Sub
h: E "716"
End Sub
Sub T717()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, t As RT: c.Fill 7, t.I: R = t.I
  W "717", R: Exit Sub
h: E "717"
End Sub
Sub T718()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fill 7, (n): R = n
  W "718", R: Exit Sub
h: E "718"
End Sub
Sub T719()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fill o, v: R = TypeName(v)
  W "719", R: Exit Sub
h: E "719"
End Sub
Sub T720()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, e As C: c.Fill o, e: R = TypeName(e)
  W "720", R: Exit Sub
h: E "720"
End Sub
Sub T721()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": s = s & x: R = s
  W "721", R: Exit Sub
h: E "721"
End Sub
Sub T722()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String: s = "a": s = s & o: R = s
  W "722", R: Exit Sub
h: E "722"
End Sub
Sub T723()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim s As String, q As Variant: s = "a": Set q = Nothing: s = s & q: R = s
  W "723", R: Exit Sub
h: E "723"
End Sub
Sub T724()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  v = v & x: R = v
  W "724", R: Exit Sub
h: E "724"
End Sub
Sub T725()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Description = "D": Err.Source = "Z": Err.Raise 70000, "S", "T", "h.hlp", 77
  W "725", R: Exit Sub
h: E "725"
End Sub
Sub T726()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: Err.Raise 5, "S", "T", "h.hlp", 77: Err.Raise 70000: R = Err.Number & Err.Description & Err.Source & Err.HelpFile & Err.HelpContext
  W "726", R: Exit Sub
h: E "726"
End Sub
Sub T727()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: Err.Raise 70000, "S", "T", "h.hlp", 77: R = Err.Number & Err.Description
  W "727", R: Exit Sub
h: E "727"
End Sub
Sub T728()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Description = "D": Err.Source = "Z": Err.Raise 0, "S", "T", "h.hlp", 77
  W "728", R: Exit Sub
h: E "728"
End Sub
Sub T729()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: a(1) = 5: R = "ok"
  W "729", R: Exit Sub
h: E "729"
End Sub
Sub T730()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Object: Set a(1) = New D: a(1) = 5: R = a(1).Val
  W "730", R: Exit Sub
h: E "730"
End Sub
Sub T731()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim a(1) As Date: a(1) = 5: R = a(1)
  W "731", R: Exit Sub
h: E "731"
End Sub
Sub T732()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C, b As Object: On Error Resume Next: c.PutI (n), "x": c.PutK c, o: R = Err.Number
  W "732", R: Exit Sub
h: E "732"
End Sub
Sub T733()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = 1 / (n - n)
  W "733", R: Exit Sub
h: E "733"
End Sub
Sub T734()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Error 11
  W "734", R: Exit Sub
h: E "734"
End Sub
Sub T735()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Err.Raise 1000
  W "735", R: Exit Sub
h: E "735"
End Sub
Sub T736()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.Fail
  W "736", R: Exit Sub
h: E "736"
End Sub
Sub T737()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim c As New C: c.PutI (n), "x"
  W "737", R: Exit Sub
h: E "737"
End Sub
Sub T738()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Err.Raise 1001: R = Err.Source
  W "738", R: Exit Sub
h: E "738"
End Sub
Sub T739()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: n = 1 / (n - n): R = Err.Source
  W "739", R: Exit Sub
h: E "739"
End Sub
Sub T740()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Err.Clear: Err.Raise 1001: R = Err.Source
  W "740", R: Exit Sub
h: E "740"
End Sub
Sub T741()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Err.Number = 5: R = Err.Source
  W "741", R: Exit Sub
h: E "741"
End Sub
Sub T742()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: Err.Number = 5: R = "<" & Err.Source & ">"
  W "742", R: Exit Sub
h: E "742"
End Sub
Sub T743()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Add "dup", 1: d.Add "dup", 2
  W "743", R: Exit Sub
h: E "743"
End Sub
Sub T744()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d.Key("nokey") = "q"
  W "744", R: Exit Sub
h: E "744"
End Sub
Sub T745()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  d("k1") = 1: d("k2") = 1: d.Key("k1") = "k2"
  W "745", R: Exit Sub
h: E "745"
End Sub
Sub T746()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New Collection: k.Add 1, "a": k.Add 2, "a"
  W "746", R: Exit Sub
h: E "746"
End Sub
Sub T747()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New Collection: R = k("none")
  W "747", R: Exit Sub
h: E "747"
End Sub
Sub T748()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New Collection: R = k(7)
  W "748", R: Exit Sub
h: E "748"
End Sub
Sub T749()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("No.Such"): R = "ok"
  W "749", R: Exit Sub
h: E "749"
End Sub
Sub T750()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = x.OpenTextFile("nofile.txt").ReadAll
  W "750", R: Exit Sub
h: E "750"
End Sub
Sub T751()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): R = x.GetFolder("C:\nofolder1").Path
  W "751", R: Exit Sub
h: E "751"
End Sub
Sub T752()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.DeleteFile "nofile.txt"
  W "752", R: Exit Sub
h: E "752"
End Sub
Sub T753()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.CopyFile "nofile.txt", "nofile2.txt"
  W "753", R: Exit Sub
h: E "753"
End Sub
Sub T754()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.MoveFile "nofile.txt", "nofile2.txt"
  W "754", R: Exit Sub
h: E "754"
End Sub
Sub T755()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.DeleteFolder "C:\nofolder1"
  W "755", R: Exit Sub
h: E "755"
End Sub
Sub T756()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.CreateTextFile("dup.txt", True).Close: x.CreateTextFile "dup.txt", False
  W "756", R: Exit Sub
h: E "756"
End Sub
Sub T757()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.CreateTextFile("dup.txt", True).Close: x.CopyFile "dup.txt", "dup2.txt", True: x.CopyFile "dup.txt", "dup2.txt", False
  W "757", R: Exit Sub
h: E "757"
End Sub
Sub T758()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): Set x = x.CreateTextFile("dup.txt", True): R = x.ReadLine
  W "758", R: Exit Sub
h: E "758"
End Sub
Sub T759()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.CreateTextFile("dup.txt", True).Close: Set x = x.OpenTextFile("dup.txt"): R = x.ReadLine
  W "759", R: Exit Sub
h: E "759"
End Sub
Sub T760()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(": R = x.Test("a")
  W "760", R: Exit Sub
h: E "760"
End Sub
Sub T761()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Connection"): x.Execute "select 1"
  W "761", R: Exit Sub
h: E "761"
End Sub
Sub T762()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): x.MoveNext
  W "762", R: Exit Sub
h: E "762"
End Sub
Sub T763()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): R = x.Fields("none").Value
  W "763", R: Exit Sub
h: E "763"
End Sub
Sub T764()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): x.Fields.Append "a", 3: x.Open: R = x.Fields("a").Value
  W "764", R: Exit Sub
h: E "764"
End Sub
Sub T765()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): x.Fields.Append "a", 3: x.Open: x.Open
  W "765", R: Exit Sub
h: E "765"
End Sub
Sub T766()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Open "nofile.txt" For Input As #9
  W "766", R: Exit Sub
h: E "766"
End Sub
Sub T767()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CInt("abc")
  W "767", R: Exit Sub
h: E "767"
End Sub
Sub T768()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(o, "Fail", VbMethod)
  W "768", R: Exit Sub
h: E "768"
End Sub
Sub T769()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: CallByName o, "Fail", VbMethod: R = Err.Source
  W "769", R: Exit Sub
h: E "769"
End Sub
Sub T770()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Command"): x.CommandText = "select 1": x.Execute
  W "770", R: Exit Sub
h: E "770"
End Sub
Sub T771()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Command"): R = x.Parameters("none").Value
  W "771", R: Exit Sub
h: E "771"
End Sub
Sub T772()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Command"): R = x.Parameters(7).Value
  W "772", R: Exit Sub
h: E "772"
End Sub
Sub T773()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): x.Open "select 1"
  W "773", R: Exit Sub
h: E "773"
End Sub
Sub T774()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): x.Fields.Append "a", 3: x.Open: R = x.Fields(5).Value
  W "774", R: Exit Sub
h: E "774"
End Sub
Sub T775()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): x.Fields.Append "a", 3: x.Open: x.MoveNext
  W "775", R: Exit Sub
h: E "775"
End Sub
Sub T776()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): x.Fields.Append "a", 3: x.Open: x.Fields("a").Value = 1
  W "776", R: Exit Sub
h: E "776"
End Sub
Sub T777()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Connection"): x.Close
  W "777", R: Exit Sub
h: E "777"
End Sub
Sub T778()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Connection"): x.BeginTrans
  W "778", R: Exit Sub
h: E "778"
End Sub
Sub T779()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: d.Add "q", 1: d.Add "q", 2: R = Err.Number & Err.Source
  W "779", R: Exit Sub
h: E "779"
End Sub
Sub T780()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: R = CallByName(d, "Nope", VbMethod): R = Err.Number & Err.Source
  W "780", R: Exit Sub
h: E "780"
End Sub
Sub T781()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Set x = CreateObject("Scripting.FileSystemObject"): x.GetFile "nofile.txt": R = Err.Number & Err.Source
  W "781", R: Exit Sub
h: E "781"
End Sub
Sub T782()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Err.Raise 1001: R = Err.Description & "/" & Err.Number
  W "782", R: Exit Sub
h: E "782"
End Sub
Sub T783()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Err.Raise 1001, "Z": R = Err.Description & Err.Source
  W "783", R: Exit Sub
h: E "783"
End Sub
Sub T784()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Err.Raise 1001, , "Y": R = Err.Description & Err.Source
  W "784", R: Exit Sub
h: E "784"
End Sub
Sub T785()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Err.Raise vbObjectError + 5: R = Err.Description & Err.Source
  W "785", R: Exit Sub
h: E "785"
End Sub
Sub T786()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  On Error Resume Next: o.Fail: Error 13: R = Err.Description & Err.Source
  W "786", R: Exit Sub
h: E "786"
End Sub
Sub T787()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Dim k As New Collection: On Error Resume Next: o.Fail: k.Add 1, "q": k.Add 2, "q": R = Err.Number & Err.Source
  W "787", R: Exit Sub
h: E "787"
End Sub
Sub T788()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(": R = x.Test("a") & x.Replace("ab", "-")
  W "788", R: Exit Sub
h: E "788"
End Sub
Sub T789()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a(b": R = x.Test("a") & x.Replace("ab", "-")
  W "789", R: Exit Sub
h: E "789"
End Sub
Sub T790()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = ")": R = x.Test("a") & x.Replace("ab", "-")
  W "790", R: Exit Sub
h: E "790"
End Sub
Sub T791()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a)b": R = x.Test("a") & x.Replace("ab", "-")
  W "791", R: Exit Sub
h: E "791"
End Sub
Sub T792()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[": R = x.Test("a") & x.Replace("ab", "-")
  W "792", R: Exit Sub
h: E "792"
End Sub
Sub T793()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[a": R = x.Test("a") & x.Replace("ab", "-")
  W "793", R: Exit Sub
h: E "793"
End Sub
Sub T794()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[]": R = x.Test("a") & x.Replace("ab", "-")
  W "794", R: Exit Sub
h: E "794"
End Sub
Sub T795()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[^]": R = x.Test("a") & x.Replace("ab", "-")
  W "795", R: Exit Sub
h: E "795"
End Sub
Sub T796()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[]a]": R = x.Test("a") & x.Replace("ab", "-")
  W "796", R: Exit Sub
h: E "796"
End Sub
Sub T797()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "*": R = x.Test("a") & x.Replace("ab", "-")
  W "797", R: Exit Sub
h: E "797"
End Sub
Sub T798()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "+a": R = x.Test("a") & x.Replace("ab", "-")
  W "798", R: Exit Sub
h: E "798"
End Sub
Sub T799()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "?": R = x.Test("a") & x.Replace("ab", "-")
  W "799", R: Exit Sub
h: E "799"
End Sub
Sub T800()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a**": R = x.Test("a") & x.Replace("ab", "-")
  W "800", R: Exit Sub
h: E "800"
End Sub
Sub T801()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a+*": R = x.Test("a") & x.Replace("ab", "-")
  W "801", R: Exit Sub
h: E "801"
End Sub
Sub T802()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{2}{3}": R = x.Test("a") & x.Replace("ab", "-")
  W "802", R: Exit Sub
h: E "802"
End Sub
Sub T803()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{2,1}": R = x.Test("a") & x.Replace("ab", "-")
  W "803", R: Exit Sub
h: E "803"
End Sub
Sub T804()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "{2}": R = x.Test("a") & x.Replace("ab", "-")
  W "804", R: Exit Sub
h: E "804"
End Sub
Sub T805()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{": R = x.Test("a") & x.Replace("ab", "-")
  W "805", R: Exit Sub
h: E "805"
End Sub
Sub T806()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{x}": R = x.Test("a") & x.Replace("ab", "-")
  W "806", R: Exit Sub
h: E "806"
End Sub
Sub T807()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a}": R = x.Test("a") & x.Replace("ab", "-")
  W "807", R: Exit Sub
h: E "807"
End Sub
Sub T808()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[b-a]": R = x.Test("a") & x.Replace("ab", "-")
  W "808", R: Exit Sub
h: E "808"
End Sub
Sub T809()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[a-": R = x.Test("a") & x.Replace("ab", "-")
  W "809", R: Exit Sub
h: E "809"
End Sub
Sub T810()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[a-\d]": R = x.Test("a") & x.Replace("ab", "-")
  W "810", R: Exit Sub
h: E "810"
End Sub
Sub T811()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "\": R = x.Test("a") & x.Replace("ab", "-")
  W "811", R: Exit Sub
h: E "811"
End Sub
Sub T812()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a\": R = x.Test("a") & x.Replace("ab", "-")
  W "812", R: Exit Sub
h: E "812"
End Sub
Sub T813()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(?": R = x.Test("a") & x.Replace("ab", "-")
  W "813", R: Exit Sub
h: E "813"
End Sub
Sub T814()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(?a)": R = x.Test("a") & x.Replace("ab", "-")
  W "814", R: Exit Sub
h: E "814"
End Sub
Sub T815()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(?=a": R = x.Test("a") & x.Replace("ab", "-")
  W "815", R: Exit Sub
h: E "815"
End Sub
Sub T816()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(*a)": R = x.Test("a") & x.Replace("ab", "-")
  W "816", R: Exit Sub
h: E "816"
End Sub
Sub T817()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a|*": R = x.Test("a") & x.Replace("ab", "-")
  W "817", R: Exit Sub
h: E "817"
End Sub
Sub T818()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "^*": R = x.Test("a") & x.Replace("ab", "-")
  W "818", R: Exit Sub
h: E "818"
End Sub
Sub T819()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "$*": R = x.Test("a") & x.Replace("ab", "-")
  W "819", R: Exit Sub
h: E "819"
End Sub
Sub T820()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "\b+": R = x.Test("a") & x.Replace("ab", "-")
  W "820", R: Exit Sub
h: E "820"
End Sub
Sub T821()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(?:a": R = x.Test("a") & x.Replace("ab", "-")
  W "821", R: Exit Sub
h: E "821"
End Sub
Sub T822()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(a))": R = x.Test("a") & x.Replace("ab", "-")
  W "822", R: Exit Sub
h: E "822"
End Sub
Sub T823()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[z-a": R = x.Test("a") & x.Replace("ab", "-")
  W "823", R: Exit Sub
h: E "823"
End Sub
Sub T824()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "\1": R = x.Test("a") & x.Replace("ab", "-")
  W "824", R: Exit Sub
h: E "824"
End Sub
Sub T825()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(a)\2": R = x.Test("a") & x.Replace("ab", "-")
  W "825", R: Exit Sub
h: E "825"
End Sub
Sub T826()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{1": R = x.Test("a") & x.Replace("ab", "-")
  W "826", R: Exit Sub
h: E "826"
End Sub
Sub T827()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{1,": R = x.Test("a") & x.Replace("ab", "-")
  W "827", R: Exit Sub
h: E "827"
End Sub
Sub T828()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{,2}": R = x.Test("a") & x.Replace("ab", "-")
  W "828", R: Exit Sub
h: E "828"
End Sub
Sub T829()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(?<=a)b": R = x.Test("a") & x.Replace("ab", "-")
  W "829", R: Exit Sub
h: E "829"
End Sub
Sub T830()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(?<n>a)": R = x.Test("a") & x.Replace("ab", "-")
  W "830", R: Exit Sub
h: E "830"
End Sub
Sub T831()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "\x4": R = x.Test("a") & x.Replace("ab", "-")
  W "831", R: Exit Sub
h: E "831"
End Sub
Sub T832()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "\u12": R = x.Test("a") & x.Replace("ab", "-")
  W "832", R: Exit Sub
h: E "832"
End Sub
Sub T833()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "\c": R = x.Test("a") & x.Replace("ab", "-")
  W "833", R: Exit Sub
h: E "833"
End Sub
Sub T834()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[[:alpha:]]": R = x.Test("a") & x.Replace("ab", "-")
  W "834", R: Exit Sub
h: E "834"
End Sub
Sub T835()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "()": R = x.Test("a") & x.Replace("ab", "-")
  W "835", R: Exit Sub
h: E "835"
End Sub
Sub T836()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a||b": R = x.Test("a") & x.Replace("ab", "-")
  W "836", R: Exit Sub
h: E "836"
End Sub
Sub T837()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(|a)": R = x.Test("a") & x.Replace("ab", "-")
  W "837", R: Exit Sub
h: E "837"
End Sub
Sub T838()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "[\b]": R = x.Test("a") & x.Replace("ab", "-")
  W "838", R: Exit Sub
h: E "838"
End Sub
Sub T839()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "a{99999}": R = x.Test("a") & x.Replace("ab", "-")
  W "839", R: Exit Sub
h: E "839"
End Sub
Sub T840()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(": R = x.Replace("a", "b")
  W "840", R: Exit Sub
h: E "840"
End Sub
Sub T841()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Pattern = "(": R = x.Execute("a").Count
  W "841", R: Exit Sub
h: E "841"
End Sub
Sub T842()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): Set x = x.CreateTextFile("d5.txt", True): Set x = Nothing: Open "d5.txt" For Output As #21: Close #21: R = "ok"
  W "842", R: Exit Sub
h: E "842"
End Sub
Sub T843()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("Scripting.FileSystemObject"): x.CreateTextFile("d6.txt", True).WriteLine "q": Open "d6.txt" For Input As #21: Line Input #21, R: Close #21
  W "843", R: Exit Sub
h: E "843"
End Sub
Sub T844()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  If n = 2 Then R = o.Nope.More(1) & o.Nope: o.Nope = 2: Set o.Nope = o: o.Nope 1, 2 Else R = "else"
  W "844", R: Exit Sub
h: E "844"
End Sub
Sub T845()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[\d-a]": R = x.Replace("a-5", "-")
  W "845", R: Exit Sub
h: E "845"
End Sub
Sub T846()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[\d-z]": R = x.Replace("y-5", "-")
  W "846", R: Exit Sub
h: E "846"
End Sub
Sub T847()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[\": R = x.Replace("a", "-")
  W "847", R: Exit Sub
h: E "847"
End Sub
Sub T848()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[a\": R = x.Replace("a", "-")
  W "848", R: Exit Sub
h: E "848"
End Sub
Sub T849()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(?=a)*b": R = x.Replace("ab", "-")
  W "849", R: Exit Sub
h: E "849"
End Sub
Sub T850()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(?:)*b": R = x.Replace("ab", "-")
  W "850", R: Exit Sub
h: E "850"
End Sub
Sub T851()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{0}b": R = x.Replace("ab", "-")
  W "851", R: Exit Sub
h: E "851"
End Sub
Sub T852()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{2}?": R = x.Replace("aaa", "-")
  W "852", R: Exit Sub
h: E "852"
End Sub
Sub T853()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{2}??": R = x.Replace("aaa", "-")
  W "853", R: Exit Sub
h: E "853"
End Sub
Sub T854()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a???": R = x.Replace("a", "-")
  W "854", R: Exit Sub
h: E "854"
End Sub
Sub T855()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a+?+": R = x.Replace("aa", "-")
  W "855", R: Exit Sub
h: E "855"
End Sub
Sub T856()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{2}+": R = x.Replace("aaa", "-")
  W "856", R: Exit Sub
h: E "856"
End Sub
Sub T857()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a??": R = x.Replace("aa", "-")
  W "857", R: Exit Sub
h: E "857"
End Sub
Sub T858()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\1": R = x.Replace("a" & Chr(1) & "b", "-")
  W "858", R: Exit Sub
h: E "858"
End Sub
Sub T859()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\8": R = x.Replace("a8b", "-")
  W "859", R: Exit Sub
h: E "859"
End Sub
Sub T860()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(a)\2": R = x.Replace("aba" & Chr(2) & "c", "-")
  W "860", R: Exit Sub
h: E "860"
End Sub
Sub T861()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\x4": R = x.Replace("ax4b", "-")
  W "861", R: Exit Sub
h: E "861"
End Sub
Sub T862()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\u12": R = x.Replace("au12b", "-")
  W "862", R: Exit Sub
h: E "862"
End Sub
Sub T863()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\c": R = x.Replace("a\cb", "-")
  W "863", R: Exit Sub
h: E "863"
End Sub
Sub T864()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\c": R = x.Replace("acb", "-")
  W "864", R: Exit Sub
h: E "864"
End Sub
Sub T865()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\c1": R = x.Replace("a\c1b", "-")
  W "865", R: Exit Sub
h: E "865"
End Sub
Sub T866()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\cA": R = x.Replace("a" & Chr(1) & "b", "-")
  W "866", R: Exit Sub
h: E "866"
End Sub
Sub T867()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{x}": R = x.Replace("1a{x}2", "-")
  W "867", R: Exit Sub
h: E "867"
End Sub
Sub T868()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{": R = x.Replace("1a{2", "-")
  W "868", R: Exit Sub
h: E "868"
End Sub
Sub T869()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{1": R = x.Replace("1a{12", "-")
  W "869", R: Exit Sub
h: E "869"
End Sub
Sub T870()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{,2}": R = x.Replace("1a{,2}2", "-")
  W "870", R: Exit Sub
h: E "870"
End Sub
Sub T871()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a}": R = x.Replace("1a}2", "-")
  W "871", R: Exit Sub
h: E "871"
End Sub
Sub T872()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "]": R = x.Replace("1]2", "-")
  W "872", R: Exit Sub
h: E "872"
End Sub
Sub T873()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[[:alpha:]]": R = x.Replace("1:]2", "-")
  W "873", R: Exit Sub
h: E "873"
End Sub
Sub T874()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[]a]": R = x.Replace("1]2", "-")
  W "874", R: Exit Sub
h: E "874"
End Sub
Sub T875()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[]]": R = x.Replace("1]2", "-")
  W "875", R: Exit Sub
h: E "875"
End Sub
Sub T876()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[^]]": R = x.Replace("1]2", "-")
  W "876", R: Exit Sub
h: E "876"
End Sub
Sub T877()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[\b]": R = x.Replace("1" & Chr(8) & "2", "-")
  W "877", R: Exit Sub
h: E "877"
End Sub
Sub T878()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\e": R = x.Replace("1e2", "-")
  W "878", R: Exit Sub
h: E "878"
End Sub
Sub T879()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\_": R = x.Replace("1_2", "-")
  W "879", R: Exit Sub
h: E "879"
End Sub
Sub T880()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\0": R = x.Replace("1" & Chr(0) & "2", "-")
  W "880", R: Exit Sub
h: E "880"
End Sub
Sub T881()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\012": R = x.Replace("1" & Chr(10) & "2", "-")
  W "881", R: Exit Sub
h: E "881"
End Sub
Sub T882()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(\1a)": R = x.Replace("1aa2", "-")
  W "882", R: Exit Sub
h: E "882"
End Sub
Sub T883()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\1(a)": R = x.Replace("1aa2", "-")
  W "883", R: Exit Sub
h: E "883"
End Sub
Sub T884()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{2,1}b{": R = x.Replace("a", "-")
  W "884", R: Exit Sub
h: E "884"
End Sub
Sub T885()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[b-a](": R = x.Replace("a", "-")
  W "885", R: Exit Sub
h: E "885"
End Sub
Sub T886()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "((a)": R = x.Replace("a", "-")
  W "886", R: Exit Sub
h: E "886"
End Sub
Sub T887()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(a": R = x.Replace("a", "-")
  W "887", R: Exit Sub
h: E "887"
End Sub
Sub T888()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a)(": R = x.Replace("a", "-")
  W "888", R: Exit Sub
h: E "888"
End Sub
Sub T889()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[+--]": R = x.Replace("1,2", "-")
  W "889", R: Exit Sub
h: E "889"
End Sub
Sub T890()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[a-c-e]": R = x.Replace("1-2", "-")
  W "890", R: Exit Sub
h: E "890"
End Sub
Sub T891()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[-a]": R = x.Replace("1-2", "-")
  W "891", R: Exit Sub
h: E "891"
End Sub
Sub T892()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[\w-]": R = x.Replace("_-!", "-")
  W "892", R: Exit Sub
h: E "892"
End Sub
Sub T893()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(?!a)b": R = x.Replace("cb", "-")
  W "893", R: Exit Sub
h: E "893"
End Sub
Sub T894()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a|": R = x.Replace("ba", "-")
  W "894", R: Exit Sub
h: E "894"
End Sub
Sub T895()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "|": R = x.Replace("ba", "-")
  W "895", R: Exit Sub
h: E "895"
End Sub
Sub T896()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "": R = x.Replace("ba", "-")
  W "896", R: Exit Sub
h: E "896"
End Sub
Sub T897()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\B*": R = x.Replace("a", "-")
  W "897", R: Exit Sub
h: E "897"
End Sub
Sub T898()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(^)*": R = x.Replace("a", "-")
  W "898", R: Exit Sub
h: E "898"
End Sub
Sub T899()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(*)": R = x.Replace("a", "-")
  W "899", R: Exit Sub
h: E "899"
End Sub
Sub T900()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a|?": R = x.Replace("a", "-")
  W "900", R: Exit Sub
h: E "900"
End Sub
Sub T901()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "(?:*)": R = x.Replace("a", "-")
  W "901", R: Exit Sub
h: E "901"
End Sub
Sub T902()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[\x41-\x43]": R = x.Replace("1B2", "-")
  W "902", R: Exit Sub
h: E "902"
End Sub
Sub T903()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "[\n-a]": R = x.Replace("1 2", "-")
  W "903", R: Exit Sub
h: E "903"
End Sub
Sub T904()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\xZZ": R = x.Replace("1xZZ2", "-")
  W "904", R: Exit Sub
h: E "904"
End Sub
Sub T905()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{2": R = x.Replace("1a{22", "-")
  W "905", R: Exit Sub
h: E "905"
End Sub
Sub T906()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "x{0,0}": R = x.Replace("ba", "-")
  W "906", R: Exit Sub
h: E "906"
End Sub
Sub T907()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "a{1,99999}": R = x.Replace("aab", "-")
  W "907", R: Exit Sub
h: E "907"
End Sub
Sub T908()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\u0041": R = x.Replace("1A2", "-")
  W "908", R: Exit Sub
h: E "908"
End Sub
Sub T909()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = ".": R = x.Replace("a" & Chr(13) & "b", "-")
  W "909", R: Exit Sub
h: E "909"
End Sub
Sub T910()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("VBScript.RegExp"): x.Global = True: x.Pattern = "\d{": R = x.Replace("15{2", "-")
  W "910", R: Exit Sub
h: E "910"
End Sub
Sub T911()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("Scripting.Dictionary"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("ADODB.Recordset"): Set x = x.Fields: x.Append "a", 3: x.Append "b", 202, 10: R = x.Count & x(1).Name
  W "911", R: Exit Sub
h: E "911"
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
  T354
  T355
  T356
  T357
  T358
  T359
  T360
  T361
  T362
  T363
  T364
  T365
  T366
  T367
  T368
  T369
  T370
  T371
  T372
  T373
  T374
  T375
  T376
  T377
  T378
  T379
  T380
  T381
  T382
  T383
  T384
  T385
  T386
  T387
  T388
  T389
  T390
  T391
  T392
  T393
  T394
  T395
  T396
  T397
  T398
  T399
  T400
  T401
  T402
  T403
  T404
  T405
  T406
  T407
  T408
  T409
  T410
  T411
  T412
  T413
  T414
  T415
  T416
  T417
  T418
  T419
  T420
  T421
  T422
  T423
  T424
  T425
  T426
  T427
  T428
  T429
  T430
  T431
  T432
  T433
  T434
  T435
  T436
  T437
  T438
  T439
  T440
  T441
  T442
  T443
  T444
  T445
  T446
  T447
  T448
  T449
  T450
  T451
  T452
  T453
  T454
  T455
  T456
  T457
  T458
  T459
  T460
  T461
  T462
  T463
  T464
  T465
  T466
  T467
  T468
  T469
  T470
  T471
  T472
  T473
  T474
  T475
  T476
  T477
  T478
  T479
  T480
  T481
  T482
  T483
  T484
  T485
  T486
  T487
  T488
  T489
  T490
  T491
  T492
  T493
  T494
  T495
  T496
  T497
  T498
  T499
  T500
  T501
  T502
  T503
  T504
  T505
  T506
  T507
  T508
  T509
  T510
  T511
  T512
  T513
  T514
  T515
  T516
  T517
  T518
  T519
  T520
  T521
  T522
  T523
  T524
  T525
  T526
  T527
  T528
  T529
  T530
  T531
  T532
  T533
  T534
  T535
  T536
  T537
  T538
  T539
  T540
  T541
  T542
  T543
  T544
  T545
  T546
  T547
  T548
  T549
  T550
  T551
  T552
  T553
  T554
  T555
  T556
  T557
  T558
  T559
  T560
  T561
  T562
  T563
  T564
  T565
  T566
  T567
  T568
  T569
  T570
  T571
  T572
  T573
  T574
  T575
  T576
  T577
  T578
  T579
  T580
  T581
  T582
  T583
  T584
  T585
  T586
  T587
  T588
  T589
  T590
  T591
  T592
  T593
  T594
  T595
  T596
  T597
  T598
  T599
  T600
  T601
  T602
  T603
  T604
  T605
  T606
  T607
  T608
  T609
  T610
  T611
  T612
  T613
  T614
  T615
  T616
  T617
  T618
  T619
  T620
  T621
  T622
  T623
  T624
  T625
  T626
  T627
  T628
  T629
  T630
  T631
  T632
  T633
  T634
  T635
  T636
  T637
  T638
  T639
  T640
  T641
  T642
  T643
  T644
  T645
  T646
  T647
  T648
  T649
  T650
  T651
  T652
  T653
  T654
  T655
  T656
  T657
  T658
  T659
  T660
  T661
  T662
  T663
  T664
  T665
  T666
  T667
  T668
  T669
  T670
  T671
  T672
  T673
  T674
  T675
  T676
  T677
  T678
  T679
  T680
  T681
  T682
  T683
  T684
  T685
  T686
  T687
  T688
  T689
  T690
  T691
  T692
  T693
  T694
  T695
  T696
  T697
  T698
  T699
  T700
  T701
  T702
  T703
  T704
  T705
  T706
  T707
  T708
  T709
  T710
  T711
  T712
  T713
  T714
  T715
  T716
  T717
  T718
  T719
  T720
  T721
  T722
  T723
  T724
  T725
  T726
  T727
  T728
  T729
  T730
  T731
  T732
  T733
  T734
  T735
  T736
  T737
  T738
  T739
  T740
  T741
  T742
  T743
  T744
  T745
  T746
  T747
  T748
  T749
  T750
  T751
  T752
  T753
  T754
  T755
  T756
  T757
  T758
  T759
  T760
  T761
  T762
  T763
  T764
  T765
  T766
  T767
  T768
  T769
  T770
  T771
  T772
  T773
  T774
  T775
  T776
  T777
  T778
  T779
  T780
  T781
  T782
  T783
  T784
  T785
  T786
  T787
  T788
  T789
  T790
  T791
  T792
  T793
  T794
  T795
  T796
  T797
  T798
  T799
  T800
  T801
  T802
  T803
  T804
  T805
  T806
  T807
  T808
  T809
  T810
  T811
  T812
  T813
  T814
  T815
  T816
  T817
  T818
  T819
  T820
  T821
  T822
  T823
  T824
  T825
  T826
  T827
  T828
  T829
  T830
  T831
  T832
  T833
  T834
  T835
  T836
  T837
  T838
  T839
  T840
  T841
  T842
  T843
  T844
  T845
  T846
  T847
  T848
  T849
  T850
  T851
  T852
  T853
  T854
  T855
  T856
  T857
  T858
  T859
  T860
  T861
  T862
  T863
  T864
  T865
  T866
  T867
  T868
  T869
  T870
  T871
  T872
  T873
  T874
  T875
  T876
  T877
  T878
  T879
  T880
  T881
  T882
  T883
  T884
  T885
  T886
  T887
  T888
  T889
  T890
  T891
  T892
  T893
  T894
  T895
  T896
  T897
  T898
  T899
  T900
  T901
  T902
  T903
  T904
  T905
  T906
  T907
  T908
  T909
  T910
  T911
  Close #F
End Sub
