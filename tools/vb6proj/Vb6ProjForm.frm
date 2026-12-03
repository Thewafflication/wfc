VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "comdlg32.ocx"
Begin VB.Form frmVb6Proj
   Caption         =   "vb6proj"
   ClientHeight    =   6360
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   9480
   LinkTopic       =   "frmVb6Proj"
   ScaleHeight     =   6360
   ScaleWidth      =   9480
   StartUpPosition =   3  'Windows Default
   Begin MSComDlg.CommonDialog dlgFile
      Left            =   8760
      Top             =   5880
   End
   Begin VB.TextBox txtFile
      Height          =   315
      Left            =   720
      TabIndex        =   1
      Top             =   120
      Width           =   5955
   End
   Begin VB.CommandButton cmdBrowse
      Caption         =   "..."
      Height          =   315
      Left            =   6735
      TabIndex        =   15
      ToolTipText     =   "Choose a file"
      Top             =   120
      Width           =   375
   End
   Begin VB.CommandButton cmdShow
      Caption         =   "&Show"
      Default         =   -1  'True
      Height          =   315
      Left            =   7200
      TabIndex        =   2
      Top             =   120
      Width           =   1035
   End
   Begin VB.CommandButton cmdCheck
      Caption         =   "&Check"
      Height          =   315
      Left            =   8340
      TabIndex        =   3
      Top             =   120
      Width           =   1035
   End
   Begin VB.ListBox lstParts
      Height          =   3180
      Left            =   120
      TabIndex        =   5
      Top             =   840
      Width           =   2775
   End
   Begin VB.TextBox txtReport
      BeginProperty Font
         Name            =   "Courier New"
         Size            =   9
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      Height          =   4575
      Left            =   3000
      Locked          =   -1  'True
      MultiLine       =   -1  'True
      ScrollBars      =   3  'Both
      TabIndex        =   6
      Top             =   840
      Width           =   6375
   End
   Begin VB.TextBox txtWith
      Height          =   315
      Left            =   720
      TabIndex        =   8
      Top             =   5520
      Width           =   3195
   End
   Begin VB.CommandButton cmdBrowseWith
      Caption         =   "..."
      Height          =   315
      Left            =   3975
      TabIndex        =   16
      ToolTipText     =   "Choose the file an edit reads or writes"
      Top             =   5520
      Width           =   375
   End
   Begin VB.CommandButton cmdExtract
      Caption         =   "E&xtract"
      Height          =   315
      Left            =   4440
      TabIndex        =   9
      Top             =   5520
      Width           =   915
   End
   Begin VB.CommandButton cmdReplace
      Caption         =   "&Replace"
      Height          =   315
      Left            =   5400
      TabIndex        =   10
      Top             =   5520
      Width           =   915
   End
   Begin VB.CommandButton cmdClear
      Caption         =   "C&lear"
      Height          =   315
      Left            =   6360
      TabIndex        =   11
      Top             =   5520
      Width           =   915
   End
   Begin VB.CommandButton cmdAdd
      Caption         =   "&Add"
      Height          =   315
      Left            =   7440
      TabIndex        =   12
      Top             =   5520
      Width           =   915
   End
   Begin VB.CommandButton cmdRemove
      Caption         =   "Re&move"
      Height          =   315
      Left            =   8460
      TabIndex        =   13
      Top             =   5520
      Width           =   915
   End
   Begin VB.Image imgPreview
      BorderStyle     =   1  'Fixed Single
      Height          =   1335
      Left            =   120
      Top             =   4080
      Width           =   2775
   End
   Begin VB.Label lblStatus
      Height          =   315
      Left            =   120
      TabIndex        =   14
      Top             =   5940
      Width           =   9255
   End
   Begin VB.Label lblWith
      Caption         =   "&With:"
      Height          =   255
      Left            =   120
      TabIndex        =   7
      Top             =   5550
      Width           =   615
   End
   Begin VB.Label lblParts
      Caption         =   "&Parts"
      Height          =   255
      Left            =   120
      TabIndex        =   4
      Top             =   570
      Width           =   2775
   End
   Begin VB.Label lblFile
      Caption         =   "&File:"
      Height          =   255
      Left            =   120
      TabIndex        =   0
      Top             =   150
      Width           =   615
   End
End
Attribute VB_Name = "frmVb6Proj"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' vb6proj's forms front end: the console program's commands on one window.
' Type or paste a file and Show it; the parts list holds what can be
' edited: a form's binary properties, or a project's members and
' libraries. "With" is the file an edit reads or writes.
Option Explicit

' What the window shows: "form", "project", or "" for anything else.
Private shownKind As String
Private shownPath As String

Private Sub Form_Load()
    Dim path As String
    path = Trim$(Command$)
    If Left$(path, 1) = """" And Right$(path, 1) = """" And Len(path) > 1 Then
        path = Mid$(path, 2, Len(path) - 2)
    End If
    EnableEdits
    If Len(path) > 0 Then
        txtFile.Text = path
        ShowPath path
    End If
End Sub

Private Sub Form_Resize()
    Dim w As Long, h As Long
    w = Me.ScaleWidth
    h = Me.ScaleHeight
    If w < 6000 Or h < 3000 Then Exit Sub
    txtFile.Width = w - txtFile.Left - 2760
    cmdBrowse.Left = w - 2700
    cmdShow.Left = w - 2280
    cmdCheck.Left = w - 1140
    lstParts.Height = h - 3180
    imgPreview.Top = h - 2280
    txtReport.Width = w - txtReport.Left - 105
    txtReport.Height = h - 1785
    lblWith.Top = h - 810
    txtWith.Top = h - 840
    txtWith.Width = w - txtWith.Left - 5565
    cmdBrowseWith.Left = w - 5505
    cmdBrowseWith.Top = h - 840
    cmdExtract.Left = w - 5040
    cmdReplace.Left = w - 4080
    cmdClear.Left = w - 3120
    cmdAdd.Left = w - 2040
    cmdRemove.Left = w - 1020
    cmdExtract.Top = h - 840
    cmdReplace.Top = h - 840
    cmdClear.Top = h - 840
    cmdAdd.Top = h - 840
    cmdRemove.Top = h - 840
    lblStatus.Top = h - 420
    lblStatus.Width = w - 225
End Sub

Private Sub cmdBrowse_Click()
    Dim path As String
    path = ChooseFile("Open a project file", _
        "Project files|*.vbp;*.vbg;*.vbw;*.frm;*.ctl;*.pag;*.dob;*.dsr;" & _
        "*.frx;*.ctx;*.pgx;*.dox;*.dsx;*.res|" & _
        "Type libraries|*.tlb;*.olb;*.dll;*.ocx|All files|*.*", txtFile.Text)
    If Len(path) = 0 Then Exit Sub
    txtFile.Text = path
    ShowPath path
End Sub

Private Sub cmdBrowseWith_Click()
    Dim path As String
    path = ChooseFile("The file an edit reads or writes", _
        "All files|*.*|Pictures|*.bmp;*.ico;*.cur;*.gif;*.jpg;*.wmf;*.emf|" & _
        "Text|*.txt|Members|*.frm;*.bas;*.cls;*.ctl;*.pag;*.dob;*.dsr;*.res|" & _
        "Type libraries|*.tlb;*.olb;*.dll;*.ocx", txtWith.Text)
    If Len(path) > 0 Then txtWith.Text = path
End Sub

' The Open dialog; "" when it is cancelled.
Private Function ChooseFile(ByVal title As String, ByVal filter As String, _
                            ByVal current As String) As String
    On Error GoTo Cancelled
    dlgFile.CancelError = True
    dlgFile.DialogTitle = title
    dlgFile.Filter = filter
    dlgFile.FilterIndex = 1
    dlgFile.FileName = current
    dlgFile.ShowOpen
    ChooseFile = dlgFile.FileName
    Exit Function
Cancelled:
    ChooseFile = ""
End Function

Private Sub cmdShow_Click()
    ShowPath Trim$(txtFile.Text)
End Sub

Private Sub cmdCheck_Click()
    Dim path As String
    path = Trim$(txtFile.Text)
    If ExtensionOf(path) <> "vbp" Then
        lblStatus.Caption = "Check takes a project (.vbp)"
        Exit Sub
    End If
    txtReport.Text = ReportCheck(path)
    lblStatus.Caption = "checked " & FileTitle(path)
End Sub

Private Sub cmdExtract_Click()
    Dim problem As String, what As String
    If Not PartChosen() Then Exit Sub
    problem = ExtractRecord(shownPath, lstParts.Text, WithPath(), what)
    If Len(problem) > 0 Then
        lblStatus.Caption = "error: " & problem
    Else
        lblStatus.Caption = lstParts.Text & " -> " & FileTitle(WithPath()) & _
            " (" & what & ")"
    End If
End Sub

Private Sub cmdReplace_Click()
    Dim problem As String, what As String, target As String
    target = lstParts.Text
    If Len(target) = 0 Then target = Trim$(InputBox( _
        "The property to set (Object.Property):", "Replace"))
    If Len(target) = 0 Or Len(WithPath()) = 0 Then
        lblStatus.Caption = "choose a property and a file to set it from"
        Exit Sub
    End If
    problem = ReplaceRecord(shownPath, target, WithPath(), what)
    Edited problem, what
End Sub

Private Sub cmdClear_Click()
    Dim problem As String, what As String
    If lstParts.ListIndex < 0 Then
        lblStatus.Caption = "choose a property"
        Exit Sub
    End If
    problem = ClearRecord(shownPath, lstParts.Text, what)
    Edited problem, what
End Sub

Private Sub cmdAdd_Click()
    Dim problem As String, what As String
    If Len(WithPath()) = 0 Then
        lblStatus.Caption = "type the member or library to add in ""With"""
        Exit Sub
    End If
    If IsReferenceFile(WithPath()) Then
        problem = AddLibrary(shownPath, WithPath(), what)
    Else
        problem = AddMember(shownPath, WithPath(), what)
    End If
    Edited problem, what
End Sub

Private Sub cmdRemove_Click()
    Dim problem As String, what As String, target As String
    target = WithPath()
    If lstParts.ListIndex >= 0 Then target = lstParts.Text
    If Len(target) = 0 Then
        lblStatus.Caption = "choose a member or library"
        Exit Sub
    End If
    If IsReferenceFile(target) Or Left$(target, 1) = "{" Then
        problem = RemoveLibrary(shownPath, target, what)
    Else
        problem = RemoveMember(shownPath, target, what)
    End If
    Edited problem, what
End Sub

Private Sub lstParts_Click()
    EnableEdits
    ShowPreview
End Sub

' A picture property's image under the list; nothing for anything else.
Private Sub ShowPreview()
    Dim temporary As String, what As String
    Set imgPreview.Picture = LoadPicture()
    If shownKind <> "form" Or lstParts.ListIndex < 0 Then Exit Sub
    temporary = Environ$("TEMP") & "\vb6proj-preview.img"
    If Len(ExtractRecord(shownPath, lstParts.Text, temporary, what)) > 0 Then
        Exit Sub
    End If
    On Error Resume Next
    If Left$(what, 6) = "image," Then
        Set imgPreview.Picture = LoadPicture(temporary)
    End If
    Kill temporary
End Sub

' After an edit: the report again, and what changed.
Private Sub Edited(ByVal problem As String, ByVal what As String)
    Dim status As String
    If Len(problem) > 0 Then
        lblStatus.Caption = "error: " & problem
        Exit Sub
    End If
    status = what
    ShowPath shownPath
    lblStatus.Caption = status
End Sub

Private Function WithPath() As String
    WithPath = Trim$(txtWith.Text)
End Function

Private Function PartChosen() As Boolean
    If lstParts.ListIndex < 0 Or Len(WithPath()) = 0 Then
        lblStatus.Caption = "choose a property and a file to write"
        Exit Function
    End If
    PartChosen = True
End Function

' Shows a file: the report, and its parts in the list.
Private Sub ShowPath(ByVal path As String)
    Dim objects() As FormObject, objectCount As Long
    Dim refs() As BinaryReference, refCount As Long
    Dim entries() As KeyEntry, count As Long, i As Long, name As String
    lstParts.Clear
    Set imgPreview.Picture = LoadPicture()
    shownKind = ""
    If Len(path) = 0 Then Exit Sub
    If Not FileExists(path) Then
        txtReport.Text = ""
        lblStatus.Caption = FileTitle(path) & ": no such file"
        Exit Sub
    End If
    Select Case ExtensionOf(path)
    Case "frx", "ctx", "pgx", "dox", "dsx"
        If Len(TextFileFor(path)) > 0 Then path = TextFileFor(path)
    End Select
    shownPath = path
    txtReport.Text = ReportShow(path)
    lblStatus.Caption = FileTitle(path)
    Select Case ExtensionOf(path)
    Case "frm", "ctl", "pag", "dob", "dsr"
        shownKind = "form"
        lblParts.Caption = "&Binary properties"
        If ReadFormFile(path, objects, objectCount, refs, refCount) Then
            For i = 0 To refCount - 1
                name = refs(i).ObjectName
                If Len(refs(i).ObjectIndex) > 0 Then
                    name = name & "(" & refs(i).ObjectIndex & ")"
                End If
                lstParts.AddItem name & "." & refs(i).PropertyName
            Next
        End If
    Case "vbp"
        shownKind = "project"
        lblParts.Caption = "&Members and libraries"
        count = ReadKeyFile(path, entries)
        For i = 0 To count - 1
            If Len(entries(i).Section) = 0 Then
                Select Case LCase$(entries(i).Key)
                Case "form", "module", "class", "usercontrol", _
                     "propertypage", "userdocument", "designer", "resfile32"
                    lstParts.AddItem Unquote(MemberFile(entries(i).Value))
                Case "reference", "object"
                    If Left$(entries(i).Value, 3) = "*\A" Then
                        ' Another project, by its path.
                        lstParts.AddItem Mid$(entries(i).Value, 4)
                    Else
                        lstParts.AddItem LibraryGuid(entries(i).Value)
                    End If
                End Select
            End If
        Next
    Case Else
        lblParts.Caption = "&Parts"
    End Select
    EnableEdits
End Sub

' The {GUID} of a Reference= or Object= value.
Private Function LibraryGuid(ByVal value As String) As String
    Dim at As Long, closing As Long
    at = InStr(value, "{")
    closing = InStr(value, "}")
    If at > 0 And closing > at Then
        LibraryGuid = Mid$(value, at, closing - at + 1)
    Else
        LibraryGuid = value
    End If
End Function

Private Sub EnableEdits()
    cmdExtract.Enabled = shownKind = "form"
    cmdReplace.Enabled = shownKind = "form"
    cmdClear.Enabled = shownKind = "form"
    cmdAdd.Enabled = shownKind = "project"
    cmdRemove.Enabled = shownKind = "project"
    cmdCheck.Enabled = ExtensionOf(Trim$(txtFile.Text)) = "vbp" Or _
        shownKind = "project"
End Sub
