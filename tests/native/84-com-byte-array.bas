' A Byte() crosses COM as SAFEARRAY(VT_UI1) and comes back as a Byte().
Option Explicit
Sub Main()
    Dim b(0 To 2) As Byte, doc As Object, el As Object, back As Variant
    b(0) = 72: b(1) = 105: b(2) = 33
    Set doc = CreateObject("MSXML2.DOMDocument")
    Set el = doc.createElement("b")
    el.dataType = "bin.base64"
    el.nodeTypedValue = b
    Print el.Text
    back = el.nodeTypedValue
    Print VarType(back); UBound(back); back(0)
End Sub
