Attribute VB_Name = "Module1"
' GetObject with a moniker (REQ-0286, MP-0010 WP-5): WMI through
' "winmgmts:", and the errors VB6 raises when a name cannot be bound
' (measured with a VB6-compiled probe).
Private Const Root As String = "\\.\root\cimv2"

Sub Main()
    Dim wmi As Object, item As Object, n As Long
    Set wmi = GetObject("winmgmts:")
    Print TypeName(wmi)
    Set wmi = GetObject("winmgmts:{impersonationLevel=impersonate}!" & Root)
    For Each item In _
        wmi.ExecQuery("Select Version From Win32_OperatingSystem")
        n = n + 1
        Print Len(item.Version) > 0
    Next
    Print n
    Set item = GetObject("winmgmts:" & Root & _
        ":Win32_Service.Name='Winmgmt'")
    Print TypeName(item), item.Name
    On Error Resume Next
    Shows "badclass", "winmgmts:" & Root & ":Nope"
    Shows "nofile", "C:\wfc-no-such-dir\nope.xls"
    Shows "nomoniker", "nosuchmoniker:abc"
    Err.Clear
    Set item = GetObject(, "Wfc.NoSuchClass")
    Print "noprogid", Err.Number, Err.Description
    Err.Clear
    Set item = GetObject("")
    Print "empty", Err.Number, Err.Description
    Err.Clear
    Set item = GetObject()
    Print "none", Err.Number, Err.Description
End Sub

Private Sub Shows(ByVal label As String, ByVal moniker As String)
    Dim found As Object
    On Error Resume Next
    Err.Clear
    Set found = GetObject(moniker)
    Print label, Err.Number, Replace(Err.Description, vbLf, "|")
End Sub
