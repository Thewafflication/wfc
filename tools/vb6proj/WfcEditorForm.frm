VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "comdlg32.ocx"
Begin VB.Form frmEditor
   Caption         =   "WFC Editor"
   ClientHeight    =   8310
   ClientWidth     =   13200
   ScaleHeight     =   8310
   ScaleWidth      =   13200
   StartUpPosition =   2
   Begin MSComDlg.CommonDialog dlgFile
      Left            =   12540
      Top             =   7470
   End
   Begin VB.Label lblWorkspace
      Left            =   120
      Top             =   185
      Width           =   900
      Height          =   255
      TabIndex        =   0
      Caption         =   "File"
   End
   Begin VB.TextBox txtWorkspace
      Left            =   1035
      Top             =   120
      Width           =   6690
      Height          =   330
      TabIndex        =   1
      Locked          =   -1
   End
   Begin VB.CommandButton cmdOpen
      Left            =   7830
      Top             =   120
      Width           =   960
      Height          =   330
      TabIndex        =   2
      Caption         =   "&Open..."
   End
   Begin VB.CommandButton cmdSave
      Left            =   8910
      Top             =   120
      Width           =   960
      Height          =   330
      TabIndex        =   3
      Caption         =   "&Save"
   End
   Begin VB.CommandButton cmdRun
      Left            =   9990
      Top             =   120
      Width           =   840
      Height          =   330
      TabIndex        =   4
      Caption         =   "&Run"
   End
   Begin VB.CommandButton cmdBuild
      Left            =   10950
      Top             =   120
      Width           =   960
      Height          =   330
      TabIndex        =   5
      Caption         =   "&Build..."
   End
   Begin VB.CommandButton cmdDebug
      Left            =   12030
      Top             =   120
      Width           =   1020
      Height          =   330
      TabIndex        =   6
      Caption         =   "De&bug"
   End
   Begin VB.Label lblFiles
      Left            =   120
      Top             =   660
      Width           =   2040
      Height          =   255
      TabIndex        =   7
      Caption         =   "Project files"
   End
   Begin VB.ListBox lstFiles
      Left            =   120
      Top             =   990
      Width           =   2055
      Height          =   5925
      TabIndex        =   8
   End
   Begin VB.CommandButton cmdLink
      Left            =   120
      Top             =   6960
      Width           =   1020
      Height          =   330
      TabIndex        =   9
      Caption         =   "Add file..."
   End
   Begin VB.CommandButton cmdUnlink
      Left            =   1215
      Top             =   6960
      Width           =   960
      Height          =   330
      TabIndex        =   10
      Caption         =   "Remove"
   End
   Begin VB.CommandButton cmdDesign
      Left            =   2310
      Top             =   585
      Width           =   975
      Height          =   330
      TabIndex        =   11
      Caption         =   "&Design"
   End
   Begin VB.CommandButton cmdSource
      Left            =   3390
      Top             =   585
      Width           =   975
      Height          =   330
      TabIndex        =   12
      Caption         =   "S&ource"
   End
   Begin VB.CommandButton cmdUndo
      Left            =   4470
      Top             =   585
      Width           =   1470
      Height          =   330
      TabIndex        =   13
      Caption         =   "&Undo layout"
   End
   Begin VB.Label lblDocument
      Left            =   6090
      Top             =   645
      Width           =   4095
      Height          =   255
      TabIndex        =   14
   End
   Begin VB.TextBox txtSource
      BeginProperty Font
         Name            =   "Consolas"
         Size            =   10
         Weight          =   400
      EndProperty
      Left            =   2310
      Top             =   990
      Width           =   10740
      Height          =   6300
      TabIndex        =   15
      MultiLine       =   -1
      ScrollBars      =   3
   End
   Begin VB.PictureBox picLayout
      Left            =   2310
      Top             =   990
      Width           =   8130
      Height          =   6300
      TabIndex        =   16
      BackColor       =   &H00F3F3F3&
      AutoRedraw      =   -1
   End
   Begin VB.Label lblControls
      Left            =   10560
      Top             =   990
      Width           =   2490
      Height          =   255
      TabIndex        =   17
      Caption         =   "Form and controls"
   End
   Begin VB.ListBox lstObjects
      Left            =   10560
      Top             =   1305
      Width           =   2490
      Height          =   2370
      TabIndex        =   18
   End
   Begin VB.Label lblPosition
      Left            =   10560
      Top             =   3795
      Width           =   2490
      Height          =   255
      TabIndex        =   19
      Caption         =   "Position and size (twips)"
   End
   Begin VB.Label lblX
      Left            =   10560
      Top             =   4180
      Width           =   825
      Height          =   255
      TabIndex        =   20
      Caption         =   "Left"
   End
   Begin VB.TextBox txtX
      Left            =   11460
      Top             =   4125
      Width           =   1485
      Height          =   330
      TabIndex        =   21
   End
   Begin VB.Label lblY
      Left            =   10560
      Top             =   4595
      Width           =   825
      Height          =   255
      TabIndex        =   22
      Caption         =   "Top"
   End
   Begin VB.TextBox txtY
      Left            =   11460
      Top             =   4545
      Width           =   1485
      Height          =   330
      TabIndex        =   23
   End
   Begin VB.Label lblW
      Left            =   10560
      Top             =   5015
      Width           =   825
      Height          =   255
      TabIndex        =   24
      Caption         =   "Width"
   End
   Begin VB.TextBox txtW
      Left            =   11460
      Top             =   4965
      Width           =   1485
      Height          =   330
      TabIndex        =   25
   End
   Begin VB.Label lblH
      Left            =   10560
      Top             =   5435
      Width           =   825
      Height          =   255
      TabIndex        =   26
      Caption         =   "Height"
   End
   Begin VB.TextBox txtH
      Left            =   11460
      Top             =   5385
      Width           =   1485
      Height          =   330
      TabIndex        =   27
   End
   Begin VB.Label lblCaption
      Left            =   10560
      Top             =   5855
      Width           =   825
      Height          =   255
      TabIndex        =   28
      Caption         =   "Caption"
   End
   Begin VB.TextBox txtCaption
      Left            =   11460
      Top             =   5805
      Width           =   1485
      Height          =   330
      TabIndex        =   29
   End
   Begin VB.CommandButton cmdApply
      Left            =   10560
      Top             =   6255
      Width           =   2385
      Height          =   330
      TabIndex        =   30
      Caption         =   "&Apply properties"
   End
   Begin VB.ComboBox cboParts
      Left            =   10560
      Top             =   6840
      Width           =   1530
      Height          =   330
      TabIndex        =   31
      Style           =   2
   End
   Begin VB.CommandButton cmdAdd
      Left            =   12195
      Top             =   6840
      Width           =   750
      Height          =   330
      TabIndex        =   32
      Caption         =   "Add"
   End
   Begin VB.Label lblWfc
      Left            =   120
      Top             =   7505
      Width           =   870
      Height          =   255
      TabIndex        =   33
      Caption         =   "WFC exe"
   End
   Begin VB.TextBox txtWfc
      Left            =   1035
      Top             =   7440
      Width           =   4785
      Height          =   330
      TabIndex        =   34
      Text            =   "wfc.exe"
   End
   Begin VB.CommandButton cmdWfc
      Left            =   5940
      Top             =   7440
      Width           =   915
      Height          =   330
      TabIndex        =   35
      Caption         =   "Browse..."
   End
   Begin VB.Label lblStatus
      Left            =   120
      Top             =   7880
      Width           =   12930
      Height          =   255
      TabIndex        =   36
      Caption         =   "Open a project, form, or module."
   End
End
Attribute VB_Name = "frmEditor"
Attribute VB_PredeclaredId = True
Option Explicit

Private workspacePath As String
Private runTarget As String
Private activePath As String
Private files() As String
Private fileCount As Long
Private savedText As String
Private documentText As String
Private sourceShown As String
Private undoText As String
Private hasUndo As Boolean
Private designing As Boolean
Private settingLists As Boolean
Private scaleFactor As Double
Private picked As Long
Private dragging As Boolean
Private startX As Single
Private startY As Single
Private Const Margin As Long = 210

Private Sub Form_Load()
    Dim path As String
    cboParts.AddItem "CommandButton"
    cboParts.AddItem "Label"
    cboParts.AddItem "TextBox"
    cboParts.AddItem "CheckBox"
    cboParts.AddItem "OptionButton"
    cboParts.AddItem "Frame"
    cboParts.AddItem "PictureBox"
    cboParts.ListIndex = 0
    path = Unquote(Trim$(Command$))
    ShowView False
    If Len(path) > 0 Then OpenWorkspace path
End Sub

Private Sub Form_Resize()
    Dim w As Long, h As Long, sideX As Long
    w = Me.ScaleWidth
    h = Me.ScaleHeight
    If w < 9400 Or h < 8200 Then Exit Sub
    sideX = w - 2640
    txtWorkspace.Width = w - 6510
    cmdOpen.Left = w - 5370
    cmdSave.Left = w - 4290
    cmdRun.Left = w - 3210
    cmdBuild.Left = w - 2250
    cmdDebug.Left = w - 1170
    lstFiles.Height = h - 2385
    cmdLink.Top = h - 1350
    cmdUnlink.Top = cmdLink.Top
    txtSource.Width = w - txtSource.Left - 150
    txtSource.Height = h - 2010
    picLayout.Width = sideX - picLayout.Left - 120
    picLayout.Height = txtSource.Height
    lblControls.Left = sideX
    lstObjects.Left = sideX
    lblPosition.Left = sideX
    lblX.Left = sideX
    lblY.Left = sideX
    lblW.Left = sideX
    lblH.Left = sideX
    lblCaption.Left = sideX
    txtX.Left = sideX + 900
    txtY.Left = txtX.Left
    txtW.Left = txtX.Left
    txtH.Left = txtX.Left
    txtCaption.Left = txtX.Left
    cmdApply.Left = sideX
    cboParts.Left = sideX
    cmdAdd.Left = sideX + 1635
    txtWfc.Top = h - 870
    lblWfc.Top = txtWfc.Top + 60
    cmdWfc.Top = txtWfc.Top
    lblStatus.Top = h - 420
    lblStatus.Width = w - 240
    If designing Then DrawLayout
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    If Not CanSwitch() Then Cancel = 1
End Sub

Private Function PickPath(ByVal title As String, ByVal filter As String, _
                          ByVal current As String, ByVal saveAs As Boolean) As String
    On Error GoTo Cancelled
    dlgFile.CancelError = True
    dlgFile.DialogTitle = title
    dlgFile.Filter = filter
    dlgFile.FilterIndex = 1
    dlgFile.FileName = current
    If saveAs Then
        dlgFile.DefaultExt = "exe"
        dlgFile.Flags = 2
        dlgFile.ShowSave
    Else
        dlgFile.Flags = 4096
        dlgFile.ShowOpen
    End If
    PickPath = dlgFile.FileName
Cancelled:
End Function

Private Sub cmdOpen_Click()
    Dim path As String
    path = PickPath("Open Visual Basic file", _
        "Visual Basic files|*.vbp;*.frm;*.bas;*.cls;*.ctl|All files|*.*", _
        workspacePath, False)
    If Len(path) > 0 Then OpenWorkspace path
End Sub

Private Function IsSource(ByVal path As String) As Boolean
    Select Case ExtensionOf(path)
    Case "vbp", "frm", "bas", "cls", "ctl", "pag", "dsr", "dob", "txt"
        IsSource = True
    End Select
End Function

Private Sub OpenWorkspace(ByVal path As String)
    If Not IsSource(path) Or Not FileExists(path) Then
        lblStatus.Caption = "Choose a readable Visual Basic project or source file."
        Exit Sub
    End If
    If Not CanSwitch() Then Exit Sub
    workspacePath = ResolvePath(CurDir$ & "\", path)
    runTarget = ""
    If ExtensionOf(path) = "vbp" Or ExtensionOf(path) = "bas" Then
        runTarget = workspacePath
    End If
    txtWorkspace.Text = workspacePath
    LoadFileList
    LoadDocument workspacePath
End Sub

Private Sub AddFileToList(ByVal path As String, ByVal label As String)
    Dim i As Long
    For i = 0 To fileCount - 1
        If LCase$(files(i)) = LCase$(path) Then Exit Sub
    Next i
    ReDim Preserve files(0 To fileCount)
    files(fileCount) = path
    fileCount = fileCount + 1
    lstFiles.AddItem label
End Sub

Private Sub LoadFileList()
    Dim entries() As KeyEntry, n As Long, i As Long, path As String
    Dim kind As String
    settingLists = True
    lstFiles.Clear
    fileCount = 0
    AddFileToList workspacePath, FileTitle(workspacePath)
    If ExtensionOf(workspacePath) = "vbp" Then
        n = ReadKeyFile(workspacePath, entries)
        For i = 0 To n - 1
            kind = MemberKind(entries(i).Key)
            If Len(kind) > 0 Then
                path = ResolvePath(FolderOf(workspacePath), _
                       Unquote(MemberFile(entries(i).Value)))
                AddFileToList path, FileTitle(path) & "  (" & kind & ")"
            End If
        Next i
    End If
    settingLists = False
End Sub

Private Sub SelectFileInList()
    Dim i As Long
    settingLists = True
    lstFiles.ListIndex = -1
    For i = 0 To fileCount - 1
        If LCase$(files(i)) = LCase$(activePath) Then
            lstFiles.ListIndex = i
            Exit For
        End If
    Next i
    cmdUnlink.Enabled = ExtensionOf(workspacePath) = "vbp" And _
                        lstFiles.ListIndex > 0
    settingLists = False
End Sub

Private Sub lstFiles_Click()
    Dim index As Long
    If settingLists Then Exit Sub
    index = lstFiles.ListIndex
    If index < 0 Then Exit Sub
    If Not IsSource(files(index)) Then
        cmdUnlink.Enabled = index > 0
        lblStatus.Caption = "This project member is a binary resource."
        Exit Sub
    End If
    If files(index) <> activePath Then
        If CanSwitch() Then LoadDocument files(index)
    End If
    SelectFileInList
End Sub

Private Sub LoadDocument(ByVal path As String)
    Dim text As String
    If Not IsSource(path) Then
        lblStatus.Caption = "This project member is a binary resource."
        Exit Sub
    End If
    If Not ReadFileText(path, text) Then
        lblStatus.Caption = "Cannot open " & FileTitle(path)
        Exit Sub
    End If
    If InStr(text, Chr$(0)) > 0 Then
        lblStatus.Caption = "This file is not supported as text."
        Exit Sub
    End If
    activePath = path
    savedText = text
    documentText = text
    hasUndo = False
    picked = 0
    SelectFileInList
    lblStatus.Caption = "Opened " & FileTitle(path)
    ShowView ExtensionOf(path) = "frm"
End Sub

Private Function WindowsLines(ByVal text As String) As String
    WindowsLines = Replace(Replace(text, vbCrLf, vbLf), vbLf, vbCrLf)
End Function

Private Sub SyncSource()
    Dim content As String
    If designing Or Len(activePath) = 0 Then Exit Sub
    content = txtSource.Text
    If content = sourceShown Then Exit Sub
    If LineEnding(savedText) = vbCrLf Then
        documentText = WindowsLines(content)
    Else
        documentText = Replace(content, vbCrLf, vbLf)
    End If
    hasUndo = False
End Sub

Private Sub txtSource_Change()
    If Len(activePath) > 0 And Not designing Then
        lblDocument.Caption = FileTitle(activePath) & " *"
    End If
End Sub

Private Function SaveDocument() As Boolean
    Dim problem As String
    SyncSource
    If documentText <> savedText Then
        problem = SaveEditorFile(activePath, savedText, documentText)
        If Len(problem) > 0 Then
            lblStatus.Caption = problem
            Exit Function
        End If
        savedText = documentText
        If activePath = workspacePath And ExtensionOf(workspacePath) = "vbp" Then
            LoadFileList
            SelectFileInList
        End If
    End If
    lblDocument.Caption = FileTitle(activePath)
    lblStatus.Caption = "Saved " & FileTitle(activePath)
    SaveDocument = True
End Function

Private Function CanSwitch() As Boolean
    Dim choice As Integer
    SyncSource
    CanSwitch = True
    If documentText <> savedText Then
        choice = MsgBox("Save changes to " & FileTitle(activePath) & "?", _
                        vbYesNoCancel Or vbQuestion, "WFC Editor")
        If choice = vbYes Then CanSwitch = SaveDocument()
        If choice = vbCancel Then CanSwitch = False
    End If
End Function

Private Sub cmdSave_Click()
    If Len(activePath) > 0 Then Call SaveDocument
End Sub

Private Sub cmdLink_Click()
    Dim path As String, problem As String, detail As String
    path = PickPath("Add an existing project member", _
        "Project members|*.frm;*.bas;*.cls;*.ctl;*.res|All files|*.*", "", False)
    If Len(path) = 0 Then Exit Sub
    If Not SaveDocument() Then Exit Sub
    problem = AddMember(workspacePath, path, detail)
    AfterProjectEdit problem, detail
End Sub

Private Sub cmdUnlink_Click()
    Dim path As String, problem As String, detail As String
    If lstFiles.ListIndex < 1 Then Exit Sub
    path = files(lstFiles.ListIndex)
    If MsgBox("Remove this entry from the project?", vbYesNo Or vbQuestion, _
              "WFC Editor") <> vbYes Then Exit Sub
    If Not SaveDocument() Then Exit Sub
    problem = RemoveMember(workspacePath, path, detail)
    AfterProjectEdit problem, detail
End Sub

Private Sub AfterProjectEdit(ByVal problem As String, ByVal detail As String)
    If Len(problem) > 0 Then
        lblStatus.Caption = problem
        Exit Sub
    End If
    If activePath = workspacePath Then
        LoadDocument workspacePath
    End If
    LoadFileList
    SelectFileInList
    lblStatus.Caption = detail
End Sub

Private Sub ShowView(ByVal wantDesign As Boolean)
    designing = wantDesign
    txtSource.Visible = Not designing
    picLayout.Visible = designing
    lblControls.Visible = designing
    lstObjects.Visible = designing
    lblPosition.Visible = designing
    lblX.Visible = designing
    lblY.Visible = designing
    lblW.Visible = designing
    lblH.Visible = designing
    lblCaption.Visible = designing
    txtX.Visible = designing
    txtY.Visible = designing
    txtW.Visible = designing
    txtH.Visible = designing
    txtCaption.Visible = designing
    cmdApply.Visible = designing
    cboParts.Visible = designing
    cmdAdd.Visible = designing
    cmdUndo.Enabled = designing And hasUndo
    cmdSource.Enabled = Len(activePath) > 0 And designing
    cmdDesign.Enabled = ExtensionOf(activePath) = "frm" And Not designing
    cmdSave.Enabled = Len(activePath) > 0
    cmdRun.Enabled = Len(runTarget) > 0
    cmdBuild.Enabled = cmdRun.Enabled
    cmdDebug.Enabled = cmdRun.Enabled
    cmdLink.Enabled = ExtensionOf(workspacePath) = "vbp"
    cmdUnlink.Enabled = cmdLink.Enabled And lstFiles.ListIndex > 0
    txtSource.Locked = Len(activePath) = 0
    If designing Then
        RefreshLayouts
    Else
        txtSource.Text = WindowsLines(documentText)
        sourceShown = txtSource.Text
    End If
    lblDocument.Caption = FileTitle(activePath)
    If documentText <> savedText Then lblDocument.Caption = lblDocument.Caption & " *"
End Sub

Private Sub cmdDesign_Click()
    SyncSource
    ShowView True
End Sub

Private Sub cmdSource_Click()
    ShowView False
End Sub

Private Sub RefreshLayouts()
    Dim i As Long, label As String, parent As Long, depth As Long
    settingLists = True
    lstObjects.Clear
    If ReadLayout(documentText) Then
        For i = 0 To ItemCount - 1
            parent = Items(i).Parent
            depth = 0
            Do While parent >= 0
                depth = depth + 1
                parent = Items(parent).Parent
            Loop
            label = Space$(depth * 2) & Items(i).Name
            If Len(Items(i).Index) > 0 Then label = label & "(" & Items(i).Index & ")"
            lstObjects.AddItem label
        Next i
        If picked >= ItemCount Then picked = 0
        lstObjects.ListIndex = picked
    Else
        lblStatus.Caption = "Cannot read this form header. Open Source to edit it."
    End If
    settingLists = False
    ShowProperties
    DrawLayout
End Sub

Private Sub lstObjects_Click()
    If settingLists Or lstObjects.ListIndex < 0 Then Exit Sub
    picked = lstObjects.ListIndex
    ShowProperties
    DrawLayout
End Sub

Private Sub ShowProperties()
    Dim hasBounds As Boolean
    cmdApply.Enabled = ItemCount > 0
    cmdAdd.Enabled = cmdApply.Enabled
    txtCaption.Enabled = False
    txtX.Enabled = False
    txtY.Enabled = False
    txtW.Enabled = False
    txtH.Enabled = False
    txtX.Text = ""
    txtY.Text = ""
    txtW.Text = ""
    txtH.Text = ""
    txtCaption.Text = ""
    If ItemCount = 0 Then Exit Sub
    hasBounds = picked = 0 Or (Items(picked).W > 0 And Items(picked).H > 0)
    If hasBounds Then
        txtX.Enabled = picked > 0
        txtY.Enabled = picked > 0
        txtW.Enabled = True
        txtH.Enabled = True
        If picked > 0 Then
            txtX.Text = CStr(Items(picked).X)
            txtY.Text = CStr(Items(picked).Y)
        End If
        txtW.Text = CStr(Items(picked).W)
        txtH.Text = CStr(Items(picked).H)
    End If
    lblCaption.Caption = Items(picked).LabelKey
    If Items(picked).LabelInResource Then
        txtCaption.Text = "(from .frx)"
    ElseIf Len(Items(picked).LabelKey) > 0 Then
        txtCaption.Enabled = True
        txtCaption.Text = Items(picked).LabelText
    End If
    cmdApply.Enabled = hasBounds Or txtCaption.Enabled
End Sub

Private Sub DrawLayout()
    Dim i As Long, x As Double, y As Double, w As Double, h As Double
    Dim edge As Long, fill As Long, label As String
    picLayout.Cls
    If ItemCount = 0 Then Exit Sub
    w = Items(0).W
    h = Items(0).H
    If w <= 0 Then w = 4800
    If h <= 0 Then h = 3600
    scaleFactor = 1
    If w > picLayout.ScaleWidth - 2 * Margin Then
        scaleFactor = (picLayout.ScaleWidth - 2 * Margin) / w
    End If
    If h * scaleFactor > picLayout.ScaleHeight - 2 * Margin Then
        scaleFactor = (picLayout.ScaleHeight - 2 * Margin) / h
    End If
    If scaleFactor <= 0 Then Exit Sub
    w = w * scaleFactor
    h = h * scaleFactor
    picLayout.Line (Margin, Margin)-(Margin + w, Margin + h), vbWhite, BF
    picLayout.Line (Margin, Margin)-(Margin + w, Margin + h), &H605448, B
    For i = 1 To ItemCount - 1
        If Items(i).W > 0 And Items(i).H > 0 Then
            x = Margin + Items(i).AbsX * scaleFactor
            y = Margin + Items(i).AbsY * scaleFactor
            w = Items(i).W * scaleFactor
            h = Items(i).H * scaleFactor
            edge = &H9C8F81
            fill = &HF9F5F0
            If i = picked Then edge = &HA16A13: fill = &HFFF1D9
            picLayout.Line (x, y)-(x + w, y + h), fill, BF
            picLayout.Line (x, y)-(x + w, y + h), edge, B
            label = Items(i).LabelText
            If Len(label) = 0 Then label = Items(i).Name
            picLayout.CurrentX = x + 45
            picLayout.CurrentY = y + 15
            picLayout.Print Left$(label, CLng(w / 120))
        End If
    Next i
End Sub

Private Sub picLayout_MouseDown(Button As Integer, Shift As Integer, _
                                X As Single, Y As Single)
    Dim i As Long, tx As Double, ty As Double
    If Button <> 1 Or scaleFactor <= 0 Or ItemCount = 0 Then Exit Sub
    tx = (X - Margin) / scaleFactor
    ty = (Y - Margin) / scaleFactor
    picked = 0
    For i = ItemCount - 1 To 1 Step -1
        If tx >= Items(i).AbsX And tx < Items(i).AbsX + Items(i).W And _
           ty >= Items(i).AbsY And ty < Items(i).AbsY + Items(i).H Then
            picked = i
            Exit For
        End If
    Next i
    settingLists = True
    lstObjects.ListIndex = picked
    settingLists = False
    dragging = picked > 0
    startX = X
    startY = Y
    ShowProperties
    DrawLayout
End Sub

Private Sub picLayout_MouseUp(Button As Integer, Shift As Integer, _
                              X As Single, Y As Single)
    Dim changed As String
    If Not dragging Then Exit Sub
    dragging = False
    If picked < 1 Or scaleFactor <= 0 Then Exit Sub
    If Abs(X - startX) + Abs(Y - startY) < 35 Then Exit Sub
    changed = ChangeLayoutValue(documentText, picked, "Left", _
              CStr(Items(picked).X + CLng((X - startX) / scaleFactor)))
    changed = ChangeLayoutValue(changed, picked, "Top", _
              CStr(Items(picked).Y + CLng((Y - startY) / scaleFactor)))
    CommitLayout changed
End Sub

Private Function ValidTwips(ByVal text As String, ByVal minimum As Long) As Boolean
    Dim value As Double
    If Not IsNumeric(text) Then Exit Function
    value = CDbl(text)
    If value < minimum Or value > 32767 Then Exit Function
    ValidTwips = value = Fix(value)
End Function

Private Sub cmdApply_Click()
    Dim changed As String, width As String, height As String
    If ItemCount = 0 Then Exit Sub
    If txtX.Enabled Then
        If Not ValidTwips(txtX.Text, -32768) Or Not ValidTwips(txtY.Text, -32768) Then
            lblStatus.Caption = "Enter whole twips for Left and Top."
            Exit Sub
        End If
    End If
    If txtW.Enabled Then
        width = Trim$(txtW.Text)
        height = Trim$(txtH.Text)
        If width <> CStr(Items(picked).W) And Not ValidTwips(width, 1) Or _
           height <> CStr(Items(picked).H) And Not ValidTwips(height, 1) Then
            lblStatus.Caption = "Width and Height must be positive whole twips."
            Exit Sub
        End If
    End If
    changed = documentText
    If txtX.Enabled Then
        If CLng(txtX.Text) <> Items(picked).X Then
            changed = ChangeLayoutValue(changed, picked, "Left", CStr(CLng(txtX.Text)))
        End If
        If CLng(txtY.Text) <> Items(picked).Y Then
            changed = ChangeLayoutValue(changed, picked, "Top", CStr(CLng(txtY.Text)))
        End If
    End If
    If txtW.Enabled Then
        width = CStr(CLng(width))
        height = CStr(CLng(height))
        If picked = 0 Then
            changed = ResizeForm(changed, width, height)
        Else
            If width <> CStr(Items(picked).W) Then
                changed = ChangeLayoutValue(changed, picked, "Width", width)
            End If
            If height <> CStr(Items(picked).H) Then
                changed = ChangeLayoutValue(changed, picked, "Height", height)
            End If
        End If
    End If
    If txtCaption.Enabled And txtCaption.Text <> Items(picked).LabelText Then
        changed = ChangeLayoutValue(changed, picked, Items(picked).LabelKey, _
                  """" & Replace(txtCaption.Text, """", """""") & """")
    End If
    CommitLayout changed
End Sub

Private Sub cmdAdd_Click()
    Dim changed As String
    If ItemCount = 0 Then Exit Sub
    changed = AddLayoutItem(documentText, picked, cboParts.Text)
    If Len(changed) > 0 Then CommitLayout changed
End Sub

Private Sub CommitLayout(ByVal changed As String)
    If changed = documentText Then Exit Sub
    undoText = documentText
    hasUndo = True
    documentText = changed
    ShowView True
    lblStatus.Caption = "Layout changed. Save to write the form file."
End Sub

Private Sub cmdUndo_Click()
    If Not hasUndo Then Exit Sub
    documentText = undoText
    hasUndo = False
    ShowView True
End Sub

Private Sub cmdWfc_Click()
    Dim path As String
    path = PickPath("Choose WFC", "Programs|*.exe", "", False)
    If Len(path) > 0 Then txtWfc.Text = path
End Sub

Private Function Arg(ByVal value As String) As String
    Arg = """" & value & """"
End Function

Private Sub StartWfc(ByVal arguments As String, ByVal done As String)
    Dim process As Double, tool As String
    On Error GoTo Failed
    If Len(runTarget) = 0 Then Exit Sub
    If Not SaveDocument() Then Exit Sub
    tool = Unquote(Trim$(txtWfc.Text))
    If Len(tool) = 0 Then tool = "wfc.exe"
    process = Shell(Arg(tool) & " " & arguments, vbNormalFocus)
    lblStatus.Caption = done
    Exit Sub
Failed:
    lblStatus.Caption = "Could not start WFC. Select wfc.exe using Browse."
End Sub

Private Sub cmdRun_Click()
    StartWfc Arg(runTarget), "Started the project."
End Sub

Private Sub cmdBuild_Click()
    Dim path As String
    path = Left$(runTarget, Len(runTarget) - 4) & ".exe"
    path = PickPath("Build an executable", "Executables|*.exe", path, True)
    If Len(path) = 0 Then Exit Sub
    StartWfc "build " & Arg(runTarget) & " -o " & Arg(path), "Started the build."
End Sub

Private Sub cmdDebug_Click()
    StartWfc "debug " & Arg(runTarget), _
             "Started the WFC debugger. Use break, run, next, or step in its console."
End Sub
