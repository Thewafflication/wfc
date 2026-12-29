Attribute VB_Name = "Probe"
Option Explicit

Private Out As Integer

Public Sub Rec(ByVal label As String, ByVal result As String)
    Dim shown As String
    Dim i As Long
    Dim code As Long
    If Not (result Like "*[! -~]*") Then
        Print #Out, label & " = " & result
        Exit Sub
    End If
    For i = 1 To Len(result)
        code = AscW(Mid$(result, i, 1))
        If code < 0 Then code = code + 65536
        If code < 32 Or code > 126 Then
            shown = shown & "<U+" & Right$("0000" & Hex$(code), 4) & ">"
        Else
            shown = shown & Mid$(result, i, 1)
        End If
    Next i
    Print #Out, label & " = " & shown
End Sub

Public Sub Main()
    Out = FreeFile
    Open App.Path & "\byte-array-probe.txt" For Output As #Out
    Bytes1.Run
    Bytes2.Run
    Bytes3.Run
    Bytes4.Run
    Bytes5.Run
    Bytes6.Run
    Close #Out
End Sub
