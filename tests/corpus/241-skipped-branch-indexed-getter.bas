' A branch that does not run is still parsed: `rows.Fields(0).Value`, where
' Fields is a Property Get without parameters whose result takes the index,
' parses through the parentheses instead of failing with unknown member.
Option Explicit

Function First(ByVal cn As Object) As String
    Dim rows As Object
    Set rows = cn.Execute("SELECT v FROM t")
    If Not rows.EOF Then First = rows.Fields(0).Value
End Function

Function FirstBlock(ByVal cn As Object) As String
    Dim rows As Object
    Set rows = cn.Execute("SELECT v FROM t")
    If rows.EOF Then
        FirstBlock = "none"
    Else
        FirstBlock = rows.Fields(0).Value
    End If
End Function

Sub Main()
    Dim cn As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open "Data Source=:memory:"
    cn.Execute "CREATE TABLE t (v TEXT)"
    Print "["; First(cn); "] "; FirstBlock(cn)
    cn.Execute "INSERT INTO t VALUES ('0042')"
    Print "["; First(cn); "] "; FirstBlock(cn)
    cn.Execute "DELETE FROM t"
    Print "["; First(cn); "] "; FirstBlock(cn)
End Sub
