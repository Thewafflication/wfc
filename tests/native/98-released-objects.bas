' An object of the library ends with its last reference, also in compiled code,
' which closes its file; members are looked up only where the code runs
' (measured in evidence/reference/call-by-name-probe, lines 759 to 911).
Private Type Holder
    Stream As Object
End Type

Const FileName = "wfc98.tmp"
Dim Kept As Object

Function Made() As Object
    Set Made = CreateObject("Scripting.FileSystemObject").CreateTextFile(FileName, True)
End Function

Sub Reopen(ByVal Text As String)
    Dim n As Integer
    On Error Resume Next
    n = FreeFile
    Open FileName For Output As #n
    Print Text; Err.Number
    Close #n
End Sub

Sub LocalVariable()
    Dim f As Object
    Set f = Made()
    f.WriteLine "x"
End Sub

Sub FailsWithOne()
    Dim f As Object, n As Long
    Set f = Made()
    n = 1 \ n
End Sub

Sub Main()
    Dim v As Variant, a(1 To 2) As Object, h As Holder, c As New Collection
    Dim x As Object, n As Long
    LocalVariable
    Reopen "local"
    On Error Resume Next
    FailsWithOne
    Print Err.Number
    Err.Clear
    Reopen "error"
    Made
    Reopen "result"
    With Made()
        .WriteLine "x"
    End With
    Reopen "temporary"
    Set v = Made()
    v = 1
    Reopen "variant"
    Set a(2) = Made()
    Erase a
    Reopen "array"
    Set h.Stream = Made()
    Set h.Stream = Nothing
    Reopen "record"
    c.Add Made()
    c.Remove 1
    Reopen "collection"
    Set Kept = Made()
    Set x = Kept
    Set Kept = Nothing
    x.WriteLine "still open"
    Print Err.Number
    n = 1 \ n
    Set x = Nothing
    Print Err.Number
    Err.Clear
    Reopen "second"
    Kill FileName
    On Error GoTo 0

    Set x = CreateObject("ADODB.Recordset")
    x.Fields.Append "a", 3
    x.Fields.Append "b", 202, 10
    Print x.Fields.Count; x.Fields(1).Name

    Set x = CreateObject("Scripting.Dictionary")
    If n = 5 Then
        Print x.ReadLine; x.Nope.More(1)
        x.Nope = 2
        Set x.Nope = x
        x.Nope 1, 2
    Else
        Print "else"; x.Count
    End If

    Set x = CreateObject("VBScript.RegExp")
    x.Global = True
    x.Pattern = "a??"
    Print x.Replace("aa", "-")
    On Error Resume Next
    For Each v In Array("(", ")", "[", "*", "[b-a]", "a{x}")
        x.Pattern = v
        Err.Clear
        n = x.Test("a")
        Print v; Err.Number
    Next
End Sub
