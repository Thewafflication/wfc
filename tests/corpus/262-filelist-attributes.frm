VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Attr"
   ClientHeight    =   3000
   ClientWidth     =   4000
   Begin VB.FileListBox File1
      Height          =   2000
      Left            =   100
      Top             =   100
      Width           =   3000
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' FileListBox attribute filters (REQ-0126), measured from VB6: files with
' each attribute combination, listed under all 32 settings of Archive,
' Hidden, Normal, ReadOnly and System. The files live in the temp folder.
Private Sub MakeFile(ByVal folder As String, ByVal name As String, ByVal attr As Integer)
    Dim f As Integer
    On Error Resume Next
    SetAttr folder & "\" & name, vbNormal
    f = FreeFile
    Open folder & "\" & name For Output As #f
    Print #f, "x"
    Close #f
    SetAttr folder & "\" & name, attr
End Sub
Private Sub Form_Load()
    Dim folder As String, i As Integer, j As Integer, row As String
    folder = Environ("TEMP") & "\wfc-corpus-262"
    On Error Resume Next
    MkDir folder
    On Error GoTo 0
    MakeFile folder, "n.txt", vbNormal
    MakeFile folder, "a.txt", vbArchive
    MakeFile folder, "r.txt", vbReadOnly
    MakeFile folder, "h.txt", vbHidden
    MakeFile folder, "s.txt", vbSystem
    MakeFile folder, "ar.txt", vbArchive + vbReadOnly
    MakeFile folder, "ah.txt", vbArchive + vbHidden
    MakeFile folder, "rh.txt", vbReadOnly + vbHidden
    MakeFile folder, "hs.txt", vbHidden + vbSystem
    MakeFile folder, "as.txt", vbArchive + vbSystem
    MakeFile folder, "rs.txt", vbReadOnly + vbSystem
    Debug.Print "defaults A" & File1.Archive & " H" & File1.Hidden & " N" & File1.Normal & " R" & File1.ReadOnly & " S" & File1.System
    File1.Path = folder
    For i = 0 To 31
        File1.Archive = (i And 1) <> 0
        File1.Hidden = (i And 2) <> 0
        File1.Normal = (i And 4) <> 0
        File1.ReadOnly = (i And 8) <> 0
        File1.System = (i And 16) <> 0
        File1.Refresh
        row = "A" & -File1.Archive & " H" & -File1.Hidden & " N" & -File1.Normal & " R" & -File1.ReadOnly & " S" & -File1.System & " |"
        For j = 0 To File1.ListCount - 1
            row = row & " " & File1.List(j)
        Next
        Debug.Print row
    Next
    Dim name As Variant
    For Each name In Array("n", "a", "r", "h", "s", "ar", "ah", "rh", "hs", _
        "as", "rs")
        SetAttr folder & "\" & name & ".txt", vbNormal
        Kill folder & "\" & name & ".txt"
    Next
    RmDir folder
    Unload Me
End Sub
