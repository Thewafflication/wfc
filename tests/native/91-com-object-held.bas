' A call holds the objects and Strings it uses: an argument evaluated later,
' or the called procedure, can give the variable they came from another value.
Option Explicit
Private g As Object
Private s As String

Sub Churn()
    Dim i As Long, junk(200) As Variant
    For i = 0 To 200
        junk(i) = "junk" & i
    Next i
End Sub

Function Drop() As String
    Set g = Nothing
    Churn
    Drop = "v"
End Function

Function Change() As String
    s = "new" & Len(s)
    Churn
    Change = "c"
End Function

Sub Fresh()
    Set g = CreateObject("Scripting.Dictionary")
    g.Add "id", "old"
End Sub

Sub Take(ByVal o As Object, ByVal text As String)
    Print o("id"); text
End Sub

Sub TakeText(ByVal a As String, ByVal b As String)
    Print a; b
End Sub

Sub PutBefore(ByVal root As Object, ByRef child As Object)
    Dim returned As Object
    Set returned = root.insertBefore(child, child)
    If Not returned Is child Then Print "identity mismatch"
End Sub

Sub TwiceByRef()
    Dim doc As Object, root As Object, child As Object, i As Long
    Set doc = CreateObject("MSXML2.DOMDocument.6.0")
    doc.async = False
    Print doc.loadXML("<root><child/></root>")
    Set root = doc.documentElement
    Set child = root.firstChild
    For i = 1 To 200
        PutBefore root, child
    Next i
    Print child.nodeName
End Sub

Sub Main()
    Dim o As Object, k As Variant, i As Long
    TwiceByRef
    ' The argument of a procedure.
    Fresh
    Take g, Drop()
    ' The argument of a late-bound call.
    Set o = CreateObject("Scripting.Dictionary")
    Fresh
    o.Add g, Drop()
    For Each k In o.Keys
        Print TypeName(k); k.Count
    Next k
    ' The object of the call itself.
    For i = 1 To 20
        Fresh
        g.Add Drop(), "x"
    Next i
    Print g Is Nothing
    ' Operands of an operator.
    Fresh
    Print g Is IIf(Drop() = "v", Nothing, Nothing)
    ' Strings.
    s = "text" & Len("abc")
    TakeText s, Change()
    s = "text" & Len("abc")
    Print s & Change()
    s = "text" & Len("abc")
    Print Replace(s, "x", Change())
    ' A call that fails lets go of what it held.
    On Error Resume Next
    Fresh
    For i = 1 To 20
        g.NoSuchMember Drop(), g
        Err.Clear
        Fresh
    Next i
    Print g.Count
End Sub
