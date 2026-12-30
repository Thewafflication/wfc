Attribute VB_Name = "EMain"
Option Explicit
Sub Main()
    Dim c As ECls
    Load EForm
    EForm.Go
    Unload EForm
    Set c = New ECls
    c.Go
    Say "main " & Two & " " & Mm.Two & " " & Ee.Two & " " & Mm.Ee.Two & " " & Three & " " & Mm.Three
    Say "main2 " & Own.Nine & " " & Mm.Own.Nine & " " & Four & " " & Kc
    Say "main3 " & Eo.Six & " " & Seven
    Mm.Go
    Local1
End Sub
Private Sub Local1()
    Const Two As Long = 60
    Dim Three As Long
    Three = 61
    Say "local " & Two & " " & Mm.Two & " " & Ee.Two & " " & Mm.Ee.Two & " " & Three & " " & Mm.Three & " " & Ee.Three
End Sub
