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
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = d.loadXML(bstrXML:="<a><b/></a>")
  W "0", R: Exit Sub
h: E "0"
End Sub
Sub T1()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = d.loadXML(nope:="<a/>")
  W "1", R: Exit Sub
h: E "1"
End Sub
Sub T2()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  d.loadXML "<a/>": R = d.createNode(namespaceURI:="", Type:=1, Name:="q").nodeName
  W "2", R: Exit Sub
h: E "2"
End Sub
Sub T3()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = d.createNode(1, Name:="q", namespaceURI:="").nodeName
  W "3", R: Exit Sub
h: E "3"
End Sub
Sub T4()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "loadXML", VbMethod, "<a/>")
  W "4", R: Exit Sub
h: E "4"
End Sub
Sub T5()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "loadxml", VbGet, "<a/>")
  W "5", R: Exit Sub
h: E "5"
End Sub
Sub T6()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "async", VbGet)
  W "6", R: Exit Sub
h: E "6"
End Sub
Sub T7()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "async", VbMethod)
  W "7", R: Exit Sub
h: E "7"
End Sub
Sub T8()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "async", VbLet, False: R = d.async
  W "8", R: Exit Sub
h: E "8"
End Sub
Sub T9()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "async", VbSet, False: R = d.async
  W "9", R: Exit Sub
h: E "9"
End Sub
Sub T10()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "readyState", VbLet, 3
  W "10", R: Exit Sub
h: E "10"
End Sub
Sub T11()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "nope", VbGet
  W "11", R: Exit Sub
h: E "11"
End Sub
Sub T12()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "loadXML", VbMethod)
  W "12", R: Exit Sub
h: E "12"
End Sub
Sub T13()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "loadXML", VbMethod, 1, 2)
  W "13", R: Exit Sub
h: E "13"
End Sub
Sub T14()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "async", VbLet)
  W "14", R: Exit Sub
h: E "14"
End Sub
Sub T15()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  CallByName d, "async", VbLet, "zz"
  W "15", R: Exit Sub
h: E "15"
End Sub
Sub T16()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  d.loadXML "<a/>": Set R = CallByName(d, "documentElement", VbGet): R = R.nodeName
  W "16", R: Exit Sub
h: E "16"
End Sub
Sub T17()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "selectSingleNode", VbMethod, "///")
  W "17", R: Exit Sub
h: E "17"
End Sub
Sub T18()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  R = CallByName(d, "createElement", VbMethod, "<")
  W "18", R: Exit Sub
h: E "18"
End Sub
Sub T19()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("MSXML2.DOMDocument.6.0"): x.loadXML "<z/>": CallByName d, "documentElement", VbSet, x.documentElement: R = d.xml
  W "19", R: Exit Sub
h: E "19"
End Sub
Sub T20()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  Set x = CreateObject("MSXML2.DOMDocument.6.0"): x.loadXML "<z/>": CallByName d, "documentElement", VbLet, x.documentElement: R = d.xml
  W "20", R: Exit Sub
h: E "20"
End Sub
Sub T21()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  d.loadXML "<a/>": CallByName d.documentElement, "setAttribute", VbMethod, "n", n: R = d.xml
  W "21", R: Exit Sub
h: E "21"
End Sub
Sub T22()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  Set d = CreateObject("ADODB.Stream"): CallByName d, "Type", VbLet, 2: R = CallByName(d, "Type", VbGet)
  W "22", R: Exit Sub
h: E "22"
End Sub
Sub T23()
  Dim o As Object, d As Object, R As Variant, n As Long, v As Variant, x As Object
  Set o = New C: Set d = CreateObject("MSXML2.DOMDocument.6.0"): n = 1: v = "v"
  On Error GoTo h
  Set d = CreateObject("WScript.Shell"): R = CallByName(d, "ExpandEnvironmentStrings", VbMethod, "%OS%")
  W "23", R: Exit Sub
h: E "23"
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
  Close #F
End Sub
