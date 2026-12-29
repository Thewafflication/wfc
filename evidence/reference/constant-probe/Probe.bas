Attribute VB_Name = "Probe"
Option Explicit

Public Const KBo = True
Public Const KBy As Byte = 9
Public Const KIn = 7
Public Const KLo = 100000
Public Const KSi = 2.5!
Public Const KDo = 3.25
Public Const KCu As Currency = 12.3456
Public Const KDa As Date = #1/2/2000 6:00:00 AM#

Private Out As Integer

Public Sub Rec(ByVal label As String, ByVal value As Variant)
    Print #Out, label & " => " & TypeName(value) & ":" & CStr(value)
End Sub

Public Sub Main()
    Dim v As Variant
    Out = FreeFile
    Open App.Path & "\constant-probe.txt" For Output As #Out
    WithBo.Run
    WithBy.Run
    WithIn.Run
    WithLo.Run
    WithSi.Run
    WithDo.Run
    WithCu.Run
    WithDa.Run
    Declared.Run
    ' Selected, not only shown.
    v = KCu
    Select Case v
        Case KCu: Rec "Case Currency", "found"
        Case Else: Rec "Case Currency", "missed"
    End Select
    Select Case KDa
        Case #1/2/2000 6:00:00 AM#: Rec "Case Date", "found"
        Case Else: Rec "Case Date", "missed"
    End Select
    Close #Out
End Sub
