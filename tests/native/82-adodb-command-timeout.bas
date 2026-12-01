' ADODB.Command.CommandTimeout: 30 seconds until set, as ADO.
Option Explicit
Sub Main()
    Dim cn As Object, cmd As Object
    Set cn = CreateObject("ADODB.Connection")
    cn.Open "Data Source=:memory:"
    Set cmd = CreateObject("ADODB.Command")
    Set cmd.ActiveConnection = cn
    Print cmd.CommandTimeout
    cmd.CommandTimeout = 120
    cmd.CommandText = "SELECT 1"
    Print cmd.CommandTimeout; cmd.Execute()(0)
End Sub
