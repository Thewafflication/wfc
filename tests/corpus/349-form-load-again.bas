Attribute VB_Name = "M"
Sub Main()
    Dim i As Long, out As String
    For i = 1 To 2
        Load A
        out = out & A.L.ListCount & " " & A.C.ListCount & " " & A.C.Text & " " & A.V.ListItems.Count & " " & A.V.ColumnHeaders.Count & " " & A.T.Nodes.Count & " " & A.S.Tabs.Count & vbLf
        A.L.AddItem "x": A.C.AddItem "y": A.C.ListIndex = 0
        A.V.ColumnHeaders.Add , "k", "H": A.V.ListItems.Add , "i", "I": A.T.Nodes.Add , , "n", "N": A.S.Tabs.Add , "t", "T"
        Unload A
    Next
    Print out
End Sub
