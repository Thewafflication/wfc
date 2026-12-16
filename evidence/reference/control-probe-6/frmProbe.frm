VERSION 5.00
Begin VB.Form frmProbe 
   Caption         =   "Control probe 6"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6000
End
Attribute VB_Name = "frmProbe"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' The answers of controls that hold something and are on a visible form. The
' controls are made with Controls.Add, so the project references no OCX. The
' command line may name one group; without one, every group runs.

Private mGroup As String

Private Sub Form_Load()
    Me.Show
    DoEvents
    RunGroup "sortkey"
    RunGroup "combo"
    RunGroup "dialog"
    RunGroup "lists"
    RunGroup "dirs"
    RunGroup "tips"
    RunGroup "toolbar"
    RunGroup "status"
    RunGroup "updown"
    RunGroup "month"
    RunGroup "animation"
    Unload Me
End Sub

Private Sub RunGroup(ByVal Name As String)
    If Len(Command$) > 0 And Command$ <> Name Then Exit Sub
    mGroup = Name
    Select Case Name
        Case "sortkey": SortKeys
        Case "combo": ImageCombos
        Case "dialog": Dialogs
        Case "lists": Lists
        Case "dirs": Dirs
        Case "tips": Tips
        Case "toolbar": Flags "MSComctlLib.Toolbar.2", "ShowTips"
        Case "status": Flags "MSComctlLib.SBarCtrl.2", "ShowTips"
        Case "updown": Numbers "MSComCtl2.UpDown.2", "Orientation"
        Case "month": Months
        Case "animation"
            Flags "MSComCtl2.Animation.2", "Center"
            Numbers "MSComCtl2.Animation.2", "BackStyle"
    End Select
End Sub

Private Function Fmt(ByVal V As Variant) As String
    Fmt = TypeName(V) & ":" & CStr(V)
End Function

Private Sub Rec(ByVal Label As String, ByVal Answer As String)
    Dim F As Integer
    F = FreeFile
    Open App.Path & "\control-probe.txt" For Append As #F
    Print #F, mGroup & " | " & Label & " = " & Answer
    Close #F
End Sub

' A control of an OCX is answered by its own object, not by the extender.
Private Function Make(ByVal ProgId As String, ByVal Name As String) As Object
    Dim C As Object
    On Error Resume Next
    If Left$(ProgId, 3) <> "VB." Then Licenses.Add ProgId
    Err.Clear
    Set C = Me.Controls.Add(ProgId, Name)
    If Err.Number <> 0 Then
        Rec "make " & ProgId, "err" & Err.Number
        Exit Function
    End If
    C.Visible = True
    DoEvents
    If Left$(ProgId, 3) = "VB." Then Set Make = C Else Set Make = C.Object
End Function

' Writes the property and reads it back.
Private Sub PutGet(ByVal Label As String, ByVal C As Object, _
        ByVal Member As String, ByVal V As Variant)
    Dim Answer As String
    On Error Resume Next
    CallByName C, Member, VbLet, V
    If Err.Number <> 0 Then
        Answer = "err" & Err.Number
        Err.Clear
    Else
        Answer = "ok"
    End If
    Answer = Answer & ", " & GetText(C, Member)
    Rec Label & " | " & Member & " set " & CStr(V), Answer
End Sub

Private Function GetText(ByVal C As Object, ByVal Member As String) As String
    On Error Resume Next
    GetText = Fmt(CallByName(C, Member, VbGet))
    If Err.Number <> 0 Then GetText = "err" & Err.Number
End Function

Private Sub Flags(ByVal ProgId As String, ByVal Member As String)
    Dim C As Object
    Set C = Make(ProgId, "ctl" & mGroup & Member)
    If C Is Nothing Then Exit Sub
    Rec Member & " get", GetText(C, Member)
    PutGet "visible", C, Member, False
    PutGet "visible", C, Member, True
End Sub

Private Sub Numbers(ByVal ProgId As String, ByVal Member As String)
    Dim C As Object
    Dim V As Variant
    Set C = Make(ProgId, "ctl" & mGroup & Member)
    If C Is Nothing Then Exit Sub
    Rec Member & " get", GetText(C, Member)
    For Each V In Array(0, 1, 2, 3, -1, 5, 99)
        PutGet "visible", C, Member, V
    Next
End Sub

Private Sub Months()
    Dim C As Object
    Dim V As Variant
    Set C = Make("MSComCtl2.MonthView.2", "mvw")
    If C Is Nothing Then Exit Sub
    Rec "MultiSelect get", GetText(C, "MultiSelect")
    Rec "MaxSelCount get", GetText(C, "MaxSelCount")
    For Each V In Array(0, 1, 2, 99, -1)
        PutGet "single", C, "MaxSelCount", V
    Next
    On Error Resume Next
    C.MaxSelCount = 3
    Rec "MaxSelCount while single", Err.Description
    Err.Clear
    C.MaxSelCount = 0
    Rec "MaxSelCount 0", Err.Description
    On Error GoTo 0
    PutGet "single", C, "MultiSelect", True
    For Each V In Array(0, 1, 2, 3, -1, 5, 99, 400)
        PutGet "multiple", C, "MaxSelCount", V
    Next
    PutGet "multiple", C, "MultiSelect", False
    Rec "MaxSelCount when single again", GetText(C, "MaxSelCount")
End Sub

Private Sub Tips()
    Flags "MSComctlLib.TabStrip.2", "ShowTips"
    Flags "MSComctlLib.TabStrip.2", "HotTracking"
End Sub

Private Sub SortKeys()
    Dim C As Object
    Dim Headers As Integer
    Dim V As Variant
    Set C = Make("MSComctlLib.ListViewCtrl.2", "lvw")
    If C Is Nothing Then Exit Sub
    For Headers = 0 To 3
        If Headers > 0 Then C.ColumnHeaders.Add , , "Column" & Headers
        For Each V In Array(0, 1, 2, 3, 4, -1)
            PutGet Headers & " headers", C, "SortKey", V
        Next
    Next
    ' What removing the column of the key does.
    C.SortKey = 2
    C.ColumnHeaders.Remove 3
    Rec "key 2, third header removed", GetText(C, "SortKey")
    C.ColumnHeaders.Clear
    Rec "headers cleared", GetText(C, "SortKey")
    For Headers = 1 To 4
        C.ColumnHeaders.Add , , "Column" & Headers
    Next
    C.SortKey = 1
    C.ColumnHeaders.Remove 4
    Rec "key 1, fourth header removed", GetText(C, "SortKey")
    C.SortKey = 2
    C.ColumnHeaders.Remove 1
    Rec "key 2 of 3, first header removed", GetText(C, "SortKey")
    C.ColumnHeaders.Clear
    For Each V In Array(0, 1, 2, -1)
        PutGet "SortOrder", C, "SortOrder", V
    Next
End Sub

Private Sub Selection(ByVal Label As String, ByVal C As Object)
    Rec Label, GetText(C, "SelStart") & ", " & GetText(C, "SelLength") & _
        ", " & GetText(C, "SelText") & ", " & GetText(C, "Text")
End Sub

Private Sub ImageCombos()
    Dim C As Object
    Dim V As Variant
    Dim W As Variant
    Set C = Make("MSComctlLib.ImageComboCtl.2", "icb")
    If C Is Nothing Then Exit Sub
    Selection "new", C
    PutGet "empty", C, "SelStart", 2
    PutGet "empty", C, "SelLength", 2
    PutGet "empty", C, "SelText", "abc"
    Selection "SelText into empty", C
    C.Text = "hello"
    Selection "Text = hello", C
    For Each V In Array(0, 2, 5, 9, -1)
        PutGet "hello", C, "SelStart", V
        Selection "SelStart = " & V, C
        For Each W In Array(0, 2, 9, -1)
            PutGet "start " & V, C, "SelLength", W
            Selection "start " & V & ", length " & W, C
        Next
    Next
    C.SelStart = 1
    C.SelLength = 3
    Selection "1 for 3", C
    C.SelText = "XY"
    Selection "SelText = XY", C
    C.SelStart = 0
    C.SelText = "Z"
    Selection "SelText = Z at 0", C
    C.SelStart = 2
    C.SelLength = 2
    C.Text = "hi"
    Selection "Text = hi", C
    ' The usual order, on a fresh text.
    C.Text = "abcdef"
    C.SelStart = 1
    Selection "fresh, SelStart = 1", C
    C.SelLength = 3
    Selection "fresh, SelLength = 3", C
    C.Text = "abcdef"
    C.SelLength = 4
    C.SelStart = 3
    Selection "length 4, then start 3", C
    C.SelStart = 0
    Selection "then start 0", C
    C.Text = "abcdef"
    C.SelStart = 9
    C.SelText = "!"
    Selection "fresh, SelStart = 9, SelText = !", C
    ' The same with the focus in the combo box.
    Me.Controls("icb").SetFocus
    DoEvents
    C.Text = "abcdef"
    Selection "focused, fresh", C
    C.SelStart = 1
    Selection "focused, SelStart = 1", C
    C.SelLength = 3
    Selection "focused, SelLength = 3", C
    C.ComboItems.Add , , "first"
    C.ComboItems.Add , , "second"
    C.ComboItems(2).Selected = True
    Selection "second item selected", C
End Sub

Private Sub Dialogs()
    Dim C As Object
    Dim V As Variant
    Set C = Make("MSComDlg.CommonDialog.1", "dlg")
    If C Is Nothing Then Exit Sub
    Rec "FontName get", GetText(C, "FontName")
    For Each V In Array("abc", "Arial", "abc", "Helv", "MS Shell Dlg", "Tms Rmn", "courier new", "MS Sans Serif", "", "abc", "Arial ", "@MS Gothic", "Arial")
        PutGet "font", C, "FontName", V
    Next
    Rec "FileTitle get", GetText(C, "FileTitle")
    PutGet "title", C, "FileTitle", "abc"
    C.FileName = "C:\folder\name.txt"
    Rec "FileTitle after FileName", GetText(C, "FileTitle")
    ' What hDC holds before ShowPrinter is not a device context (it varies).
    On Error Resume Next
    C.hDC = 0
    Rec "hDC set 0", "err" & Err.Number
End Sub

Private Sub Lists()
    Dim C As Object
    Dim I As Integer
    Dim V As Variant
    Set C = Make("VB.ListBox", "lst")
    For Each V In Array(0, 1, -1)
        PutGet "empty ListBox", C, "TopIndex", V
        PutGet "empty ListBox", C, "ListIndex", V
    Next
    For I = 1 To 40
        C.AddItem "item " & I
    Next
    C.Move 0, 0, 2000, 1500
    DoEvents
    For Each V In Array(0, 1, 10, 25, 39, 40, -1)
        PutGet "ListBox of 40", C, "TopIndex", V
    Next
    C.TopIndex = 0
    C.ListIndex = 30
    Rec "ListIndex 30 scrolls", CStr(C.TopIndex > 0 And C.TopIndex <= 30)
    C.Clear
    Rec "TopIndex after Clear", GetText(C, "TopIndex")
    For I = 1 To 40
        C.AddItem "item " & I
    Next
    C.TopIndex = 10
    C.AddItem "one more"
    Rec "TopIndex 10, then AddItem", GetText(C, "TopIndex")
    C.List(12) = "changed"
    Rec "TopIndex 10, then List(12) =", GetText(C, "TopIndex")
    C.RemoveItem 20
    Rec "TopIndex 10, then RemoveItem 20", GetText(C, "TopIndex")
    C.ListIndex = 12
    Rec "TopIndex 10, then ListIndex = 12", GetText(C, "TopIndex")
    OutOfRange "ListBox", C
    Set C = Make("VB.ComboBox", "cbo")
    PutGet "empty ComboBox", C, "TopIndex", 0
    PutGet "empty ComboBox", C, "TopIndex", 1
    PutGet "empty ComboBox", C, "TopIndex", -1
    For I = 1 To 40
        C.AddItem "item " & I
    Next
    For Each V In Array(0, 1, 10, 25, 39, 40, -1)
        PutGet "ComboBox of 40", C, "TopIndex", V
    Next
    OutOfRange "ComboBox", C
    OutOfRange "FileListBox", Make("VB.FileListBox", "fil")
    OutOfRange "DriveListBox", Make("VB.DriveListBox", "drv")
End Sub

' Reading past either end of a list.
Private Sub OutOfRange(ByVal Label As String, ByVal C As Object)
    Dim S As String
    Dim V As Variant
    On Error Resume Next
    For Each V In Array(-1, 99)
        Err.Clear
        S = "<" & C.List(V) & ">"
        If Err.Number <> 0 Then S = "err" & Err.Number
        Rec Label & " | List(" & V & ")", S
        If Label = "ListBox" Or Label = "FileListBox" Then
            Err.Clear
            S = CStr(C.Selected(V))
            If Err.Number <> 0 Then S = "err" & Err.Number
            Rec Label & " | Selected(" & V & ")", S
        End If
        If Label = "ListBox" Or Label = "ComboBox" Then
            Err.Clear
            S = CStr(C.ItemData(V))
            If Err.Number <> 0 Then S = "err" & Err.Number
            Rec Label & " | ItemData(" & V & ")", S
            Err.Clear
            C.List(V) = "x"
            Rec Label & " | List(" & V & ") = x", "err" & Err.Number
        End If
    Next
End Sub

Private Sub MakeDir(ByVal Path As String)
    On Error Resume Next
    MkDir Path
End Sub

Private Sub Dirs()
    Dim C As Object
    Dim V As Variant
    Dim I As Integer
    MakeDir App.Path & "\tree"
    For Each V In Array("a", "b", "c")
        MakeDir App.Path & "\tree\" & V
    Next
    Set C = Make("VB.DirListBox", "dir")
    C.Path = App.Path & "\tree"
    Rec "ListCount", GetText(C, "ListCount")
    Rec "ListIndex", GetText(C, "ListIndex")
    For I = -3 To 4
        DirItem C, I
    Next
    For Each V In Array(0, 2, 3, -1, -2, -50)
        PutGet "tree", C, "ListIndex", V
        Rec "Path after ListIndex " & V, Mid$(C.Path, Len(App.Path) + 1)
    Next
    Rec "List(-99)", ListText(C, -99)
    ' TopIndex counts every line, from the drive's root at 0. ListIndex -50
    ' tells how many folders stand above the current one.
    For I = 0 To 99
        If Len(ListText(C, -1 - I)) = 0 Then Exit For
    Next
    C.Move 0, 0, 3000, 600
    DoEvents
    C.TopIndex = 0
    Rec "TopIndex 0", GetText(C, "TopIndex")
    C.TopIndex = I
    Rec "TopIndex at the first child", CStr(C.TopIndex - I)
    On Error Resume Next
    C.TopIndex = I + 2
    Rec "TopIndex at the last child", CStr(Err.Number) & ", " & _
        CStr(C.TopIndex > I - 2)
    Err.Clear
    C.TopIndex = I + 3
    Rec "TopIndex after the last child", "err" & Err.Number
    Err.Clear
    C.TopIndex = -1
    Rec "TopIndex -1", "err" & Err.Number
End Sub

Private Function ListText(ByVal C As Object, ByVal I As Integer) As String
    On Error Resume Next
    ListText = C.List(I)
    If Err.Number <> 0 Then ListText = "err" & Err.Number
End Function

Private Sub DirItem(ByVal C As Object, ByVal I As Integer)
    Dim S As String
    S = ListText(C, I)
    If S = "" Then
        S = "<none>"
    ElseIf Left$(S, Len(App.Path)) = App.Path Then
        S = "<app>" & Mid$(S, Len(App.Path) + 1)
    ElseIf InStr(App.Path, S) = 1 Then
        S = "<parent>"
    End If
    Rec "List(" & I & ")", S
End Sub
