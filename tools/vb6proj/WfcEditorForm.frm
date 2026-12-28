VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "comdlg32.ocx"
Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0"; "MSCOMCTL.OCX"
Begin VB.Form frmEditor
   Caption         =   "WFC Editor"
   Icon            =   "WfcEditorForm.frx":0000
   ClientHeight    =   10350
   ClientWidth     =   13200
   ScaleHeight     =   10350
   ScaleWidth      =   13200
   StartUpPosition =   2
   Begin VB.Timer tmrDockDrag
      Interval        =   30
      Enabled         =   0
   End
   Begin VB.Timer tmrTools
      Interval        =   30
      Enabled         =   0
   End
   Begin VB.Timer tmrShells
      Interval        =   30
      Enabled         =   0
   End
   Begin VB.Timer tmrMenu
      Enabled         =   0
      Interval        =   10
      Left            =   120
      Top             =   120
   End
   Begin VB.Timer tmrMargin
      Interval        =   30
      Enabled         =   0
   End
   Begin VB.Timer tmrBuild
      Interval        =   75
      Enabled         =   0
   End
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
   Begin VB.PictureBox picTools
      Left            =   0
      Top             =   0
      Width           =   4650
      Height          =   390
      BorderStyle     =   0
      ScaleMode       =   3
      AutoRedraw      =   -1
      TabStop         =   0
   End
   Begin VB.PictureBox paneFiles
      Left            =   120
      Top             =   1785
      Width           =   2115
      Height          =   5940
      BorderStyle     =   0
      TabStop         =   0
      Begin VB.PictureBox gripFiles
         Left            =   0
         Top             =   0
         Width           =   2115
         Height          =   300
         BorderStyle     =   0
         BackColor       =   &H00E4DDD1&
         AutoRedraw      =   -1
         TabStop         =   0
      End
      Begin VB.ListBox lstFiles
         Left            =   0
         Top             =   360
         Width           =   2115
         Height          =   5190
         TabIndex        =   8
      End
      Begin VB.CommandButton closeFiles
         Caption         =   "x"
         Left            =   1800
         Top             =   30
         Width           =   270
         Height          =   255
         TabStop         =   0
         ToolTipText     =   "Hide Project Files"
      End
      Begin VB.CommandButton cmdLink
         Left            =   0
         Top             =   5580
         Width           =   1020
         Height          =   330
         TabIndex        =   9
         Caption         =   "Add file..."
      End
      Begin VB.CommandButton cmdUnlink
         Left            =   1095
         Top             =   5580
         Width           =   960
         Height          =   330
         TabIndex        =   10
         Caption         =   "Remove"
      End
   End
   Begin VB.PictureBox paneInspector
      Left            =   10560
      Top             =   1785
      Width           =   2520
      Height          =   5940
      BorderStyle     =   0
      TabStop         =   0
      Begin VB.PictureBox gripInspector
         Left            =   0
         Top             =   0
         Width           =   2520
         Height          =   300
         BorderStyle     =   0
         BackColor       =   &H00E4DDD1&
         AutoRedraw      =   -1
         TabStop         =   0
      End
      Begin VB.Label lblControls
         Left            =   0
         Top             =   360
         Width           =   2490
         Height          =   255
         TabIndex        =   17
         Caption         =   "Form and controls"
      End
      Begin VB.CommandButton closeProperties
         Caption         =   "x"
         Left            =   2205
         Top             =   30
         Width           =   270
         Height          =   255
         TabStop         =   0
         ToolTipText     =   "Hide Properties"
      End
      Begin VB.ListBox lstObjects
         Left            =   0
         Top             =   645
         Width           =   2490
         Height          =   1620
         TabIndex        =   18
      End
      Begin VB.Label lblPosition
         Left            =   0
         Top             =   2340
         Width           =   2490
         Height          =   255
         TabIndex        =   19
         Caption         =   "Position and size (twips)"
      End
      Begin VB.Label lblX
         Left            =   0
         Top             =   2700
         Width           =   825
         Height          =   255
         TabIndex        =   20
         Caption         =   "Left"
      End
      Begin VB.TextBox txtX
         Left            =   900
         Top             =   2640
         Width           =   1485
         Height          =   330
         TabIndex        =   21
      End
      Begin VB.Label lblY
         Left            =   0
         Top             =   3105
         Width           =   825
         Height          =   255
         TabIndex        =   22
         Caption         =   "Top"
      End
      Begin VB.TextBox txtY
         Left            =   900
         Top             =   3045
         Width           =   1485
         Height          =   330
         TabIndex        =   23
      End
      Begin VB.Label lblW
         Left            =   0
         Top             =   3510
         Width           =   825
         Height          =   255
         TabIndex        =   24
         Caption         =   "Width"
      End
      Begin VB.TextBox txtW
         Left            =   900
         Top             =   3450
         Width           =   1485
         Height          =   330
         TabIndex        =   25
      End
      Begin VB.Label lblH
         Left            =   0
         Top             =   3915
         Width           =   825
         Height          =   255
         TabIndex        =   26
         Caption         =   "Height"
      End
      Begin VB.TextBox txtH
         Left            =   900
         Top             =   3855
         Width           =   1485
         Height          =   330
         TabIndex        =   27
      End
      Begin VB.Label lblCaption
         Left            =   0
         Top             =   4320
         Width           =   825
         Height          =   255
         TabIndex        =   28
         Caption         =   "Caption"
      End
      Begin VB.TextBox txtCaption
         Left            =   900
         Top             =   4260
         Width           =   1485
         Height          =   330
         TabIndex        =   29
      End
      Begin VB.ComboBox cboProperty
         Left            =   0
         Top             =   4665
         Width           =   1140
         Height          =   315
         TabIndex        =   62
         Style           =   2
      End
      Begin VB.ComboBox cboValue
         Left            =   1200
         Top             =   4665
         Width           =   1185
         Height          =   315
         TabIndex        =   63
         Style           =   2
      End
      Begin VB.CommandButton cmdApply
         Left            =   0
         Top             =   4695
         Width           =   2385
         Height          =   330
         TabIndex        =   30
         Caption         =   "&Apply properties"
      End
      Begin VB.ComboBox cboParts
         Left            =   0
         Top             =   5160
         Width           =   1530
         Height          =   330
         TabIndex        =   31
         Style           =   2
      End
      Begin VB.CommandButton cmdAdd
         Left            =   1635
         Top             =   5160
         Width           =   750
         Height          =   330
         TabIndex        =   32
         Caption         =   "Add"
      End
   End
   Begin VB.PictureBox paneWatch
      Left            =   10560
      Top             =   1785
      Width           =   3000
      Height          =   5940
      BorderStyle     =   0
      TabStop         =   0
      Visible         =   0
      Begin VB.PictureBox gripWatch
         Left            =   0
         Top             =   0
         Width           =   3000
         Height          =   300
         BorderStyle     =   0
         BackColor       =   &H00E4DDD1&
         AutoRedraw      =   -1
         TabStop         =   0
      End
      Begin VB.CommandButton closeWatch
         Caption         =   "x"
         Left            =   2700
         Top             =   30
         Width           =   270
         Height          =   255
         TabStop         =   0
         ToolTipText     =   "Hide Watches"
      End
      Begin MSComctlLib.ListView lvwWatch
         Left            =   0
         Top             =   360
         Width           =   3000
         Height          =   4700
         TabIndex        =   41
         View            =   3
         LabelEdit       =   1
         HideSelection   =   0
         FullRowSelect   =   -1
         GridLines       =   -1
      End
      Begin VB.TextBox txtWatch
         Left            =   0
         Top             =   5160
         Width           =   3000
         Height          =   330
         TabIndex        =   42
         ToolTipText     =   "Expression to watch: type one and press Enter"
      End
      Begin VB.CommandButton cmdWatchAdd
         Left            =   0
         Top             =   5580
         Width           =   900
         Height          =   330
         TabIndex        =   43
         Caption         =   "Add"
      End
      Begin VB.CommandButton cmdWatchEdit
         Left            =   960
         Top             =   5580
         Width           =   900
         Height          =   330
         TabIndex        =   44
         Caption         =   "Edit"
      End
      Begin VB.CommandButton cmdWatchRemove
         Left            =   1920
         Top             =   5580
         Width           =   900
         Height          =   330
         TabIndex        =   45
         Caption         =   "Remove"
      End
   End
   Begin VB.PictureBox paneConsole
      Left            =   120
      Top             =   7875
      Width           =   12930
      Height          =   1470
      BorderStyle     =   0
      TabStop         =   0
      Begin VB.PictureBox gripConsole
         Left            =   0
         Top             =   0
         Width           =   12930
         Height          =   300
         BorderStyle     =   0
         BackColor       =   &H00E4DDD1&
         AutoRedraw      =   -1
         TabStop         =   0
      End
      Begin MSComctlLib.TabStrip tabConsole
         Left            =   0
         Top             =   330
         Width           =   12000
         Height          =   360
         TabIndex        =   46
         _Version        =   393216
      End
      Begin VB.CommandButton cmdShellNew
         Caption         =   "+"
         Left            =   12060
         Top             =   345
         Width           =   360
         Height          =   300
         TabIndex        =   47
         ToolTipText     =   "New shell tab"
      End
      Begin VB.CommandButton cmdShellClose
         Caption         =   "x"
         Left            =   12450
         Top             =   345
         Width           =   360
         Height          =   300
         TabIndex        =   48
         ToolTipText     =   "Close this shell tab"
      End
      Begin VB.PictureBox picShell
         Left            =   0
         Top             =   720
         Width           =   12600
         Height          =   700
         BorderStyle     =   0
         BackColor       =   &H003F3328&
         ScaleMode       =   3
         AutoRedraw      =   -1
         TabIndex        =   49
         Visible         =   0
      End
      Begin VB.VScrollBar vsbShell
         Left            =   12600
         Top             =   720
         Width           =   255
         Height          =   700
         TabStop         =   0
         Visible         =   0
      End
      Begin VB.TextBox txtConsole
         Left            =   0
         Top             =   360
         Width           =   12930
         Height          =   1100
         Locked          =   -1
         MultiLine       =   -1
         ScrollBars      =   2
         BackColor       =   &H003F3328&
         ForeColor       =   &H00F7F5F1&
         BeginProperty Font
            Name            =   "Consolas"
            Size            =   9
         EndProperty
      End
      Begin VB.TextBox txtCommand
         Left            =   0
         Top             =   1140
         Width           =   12930
         Height          =   315
         TabIndex        =   40
         ToolTipText     =   "Debugger command (print, info locals, backtrace...)"
         BeginProperty Font
            Name            =   "Consolas"
            Size            =   9
         EndProperty
      End
      Begin VB.CommandButton closeConsole
         Caption         =   "x"
         Left            =   12600
         Top             =   30
         Width           =   270
         Height          =   255
         TabStop         =   0
         ToolTipText     =   "Hide Console"
      End
   End
   Begin VB.TextBox txtWorkspace
      Left            =   1035
      Top             =   120
      Width           =   12015
      Height          =   330
      TabIndex        =   1
      Locked          =   -1
   End
   Begin VB.CommandButton cmdDesign
      Left            =   2310
      Top             =   1335
      Width           =   975
      Height          =   330
      TabIndex        =   11
      Caption         =   "&Design"
   End
   Begin VB.CommandButton cmdSource
      Left            =   3390
      Top             =   1335
      Width           =   975
      Height          =   330
      TabIndex        =   12
      Caption         =   "S&ource"
   End
   Begin VB.CommandButton cmdUndo
      Left            =   4470
      Top             =   1335
      Width           =   1470
      Height          =   330
      TabIndex        =   13
      Caption         =   "&Undo layout"
   End
   Begin VB.Label lblDocument
      Left            =   6090
      Top             =   1395
      Width           =   4095
      Height          =   255
      TabIndex        =   14
   End
   Begin VB.PictureBox picMargin
      BeginProperty Font
         Name            =   "Consolas"
         Size            =   10
         Weight          =   400
      EndProperty
      Left            =   2310
      Top             =   1785
      Width           =   600
      Height          =   5940
      BorderStyle     =   0
      BackColor       =   &H00F3F3F3&
      ForeColor       =   &H00807365&
      ScaleMode       =   3
      AutoRedraw      =   -1
      TabStop         =   0
      Visible         =   0
      ToolTipText     =   "Double-click a line number to set or clear a breakpoint"
   End
   Begin VB.TextBox txtSource
      BeginProperty Font
         Name            =   "Consolas"
         Size            =   10
         Weight          =   400
      EndProperty
      Left            =   2310
      Top             =   1785
      Width           =   10740
      Height          =   5940
      TabIndex        =   15
      BackColor       =   &H80000005&
      MultiLine       =   -1
      ScrollBars      =   3
   End
   Begin VB.PictureBox picLayout
      Left            =   2310
      Top             =   1785
      Width           =   8130
      Height          =   5940
      TabIndex        =   16
      BackColor       =   &H00F3F3F3&
      AutoRedraw      =   -1
   End
   Begin VB.Label lblWfc
      Left            =   120
      Top             =   9540
      Width           =   870
      Height          =   255
      TabIndex        =   33
      Caption         =   "WFC exe"
   End
   Begin VB.TextBox txtWfc
      Left            =   1035
      Top             =   9480
      Width           =   4785
      Height          =   330
      TabIndex        =   34
      Text            =   "wfc.exe"
   End
   Begin VB.CommandButton cmdWfc
      Left            =   5940
      Top             =   9480
      Width           =   915
      Height          =   330
      TabIndex        =   35
      Caption         =   "Browse..."
   End
   Begin MSComctlLib.StatusBar stsEditor
      Left            =   0
      Top             =   10020
      Width           =   13200
      Height          =   330
      _Version        =   393216
      BeginProperty Panels {8E3867A5-8586-11D1-B16A-00C0F0283628}
         NumPanels       =   2
         BeginProperty Panel1 {8E3867AB-8586-11D1-B16A-00C0F0283628}
            Object.Width    =   11850
            Key             =   "message"
            Text            =   "Open a project, form, or module."
         EndProperty
         BeginProperty Panel2 {8E3867AB-8586-11D1-B16A-00C0F0283628}
            Object.Width    =   1350
            Key             =   "mode"
         EndProperty
      EndProperty
   End
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuNewProject
         Caption         =   "New &Project..."
      End
      Begin VB.Menu mnuNewForm
         Caption         =   "&New Form..."
      End
      Begin VB.Menu mnuOpen
         Caption         =   "&Open...	Ctrl+O"
         Shortcut        =   ^O
      End
      Begin VB.Menu mnuSave
         Caption         =   "&Save	Ctrl+S"
         Shortcut        =   ^S
      End
      Begin VB.Menu mnuFileSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuExit
         Caption         =   "E&xit"
      End
   End
   Begin VB.Menu mnuEdit
      Caption         =   "&Edit"
      Begin VB.Menu mnuUndo
         Caption         =   "&Undo Layout"
      End
   End
   Begin VB.Menu mnuView
      Caption         =   "&View"
      Begin VB.Menu mnuDesign
         Caption         =   "&Design"
      End
      Begin VB.Menu mnuSource
         Caption         =   "&Source"
      End
      Begin VB.Menu mnuViewSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuLineNumbers
         Caption         =   "&Line Numbers"
      End
      Begin VB.Menu mnuShellSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuShells
         Caption         =   "New S&hell Tab"
         Begin VB.Menu mnuShell
            Caption         =   "Command Prompt"
            Index           =   0
         End
      End
      Begin VB.Menu mnuShellClose
         Caption         =   "&Close Shell Tab"
      End
   End
   Begin VB.Menu mnuProject
      Caption         =   "&Project"
      Begin VB.Menu mnuAddFile
         Caption         =   "&Add File..."
      End
      Begin VB.Menu mnuRemoveFile
         Caption         =   "&Remove File..."
      End
   End
   Begin VB.Menu mnuRunMenu
      Caption         =   "Ru&n"
      Begin VB.Menu mnuRun
         Caption         =   "&Run	Ctrl+F5"
         Shortcut        =   ^{F5}
      End
      Begin VB.Menu mnuBuild
         Caption         =   "&Build..."
      End
      Begin VB.Menu mnuEnd
         Caption         =   "&End"
      End
   End
   Begin VB.Menu mnuDebugMenu
      Caption         =   "&Debug"
      Begin VB.Menu mnuDebug
         Caption         =   "&Start	F5"
         Shortcut        =   {F5}
      End
      Begin VB.Menu mnuDebugEnd
         Caption         =   "&End"
      End
      Begin VB.Menu mnuDebugSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuStepInto
         Caption         =   "Step &Into	F8"
         Shortcut        =   {F8}
      End
      Begin VB.Menu mnuStepOver
         Caption         =   "Step &Over	Shift+F8"
         Shortcut        =   +{F8}
      End
      Begin VB.Menu mnuStepOut
         Caption         =   "Step O&ut	Ctrl+Shift+F8"
         Shortcut        =   ^+{F8}
      End
      Begin VB.Menu mnuRunToCursor
         Caption         =   "&Run To Cursor	Ctrl+F8"
         Shortcut        =   ^{F8}
      End
      Begin VB.Menu mnuWatchSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuAddWatch
         Caption         =   "&Add Watch..."
      End
      Begin VB.Menu mnuEditWatch
         Caption         =   "Ed&it Watch...	Ctrl+W"
         Shortcut        =   ^W
      End
      Begin VB.Menu mnuQuickWatch
         Caption         =   "&Quick Watch	Shift+F9"
         Shortcut        =   +{F9}
      End
      Begin VB.Menu mnuBreakSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuBreakpoint
         Caption         =   "&Toggle Breakpoint	F9"
         Shortcut        =   {F9}
      End
      Begin VB.Menu mnuClearBreakpoints
         Caption         =   "&Clear All Breakpoints	Ctrl+Shift+F9"
         Shortcut        =   ^+{F9}
      End
      Begin VB.Menu mnuNextSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuShowNext
         Caption         =   "Show Ne&xt Statement"
      End
   End
   Begin VB.Menu mnuWindow
      Caption         =   "&Window"
      Begin VB.Menu mnuNewWindow
         Caption         =   "&New Window"
      End
      Begin VB.Menu mnuWindowSeparator
         Caption         =   "-"
      End
      Begin VB.Menu mnuToolsPane
         Caption         =   "&Toolbar"
      End
      Begin VB.Menu mnuFilesPane
         Caption         =   "&Project Files"
      End
      Begin VB.Menu mnuPropertiesPane
         Caption         =   "P&roperties"
      End
      Begin VB.Menu mnuConsolePane
         Caption         =   "&Console"
      End
      Begin VB.Menu mnuWatchPane
         Caption         =   "&Watches"
      End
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
' Where the form's client area is in the design view, and how the pointer
' resizes the form: 1 its right edge, 2 its bottom edge, 3 both.
Private clientX As Double
Private clientY As Double
Private frameEndX As Double
Private frameEndY As Double
Private resizing As Long
Private outlineX As Single
Private outlineY As Single
Private settingFrame As Boolean
Private menuToOpen As Long
Private Const Margin As Long = 210
Private WithEvents toolBar As WfcCommandBar
Private filesDock As WfcDockPane
Private inspectorDock As WfcDockPane
Private consoleDock As WfcDockPane
Private watchDock As WfcDockPane
Private editorConsole As WfcConsole
Private shells() As WfcTerminal
Private openShells As Long
Private frontShell As Long          ' in `shells`; -1 for the Output tab
Private settingShells As Boolean
Private panesReady As Boolean
Private baseCaption As String
Private toolMode As String
Private toolLog As String
Private toolOffset As Long
Private toolProcess As Long
Private toolId As Long
Private toolPipe As Long
Private toolStopping As Boolean
Private buildOutput As String
Private buildWarned As Boolean
Private debugPaused As Boolean
Private debugTail As String
Private debugQueue As String
Private debugFile As String
Private debugLine As Long
Private runToLine As String
Private watchSerial As Long
Private watchEditing As String
Private heldReply As String
Private quickWatch As String
Private lineNumbers As Boolean
Private marginShown As String
Private marginLine As Long
Private sourceKnown As String
Private showingSource As Boolean

Private Sub Form_Load()
    Dim path As String
    Set toolBar = New WfcCommandBar
    Set filesDock = New WfcDockPane
    Set inspectorDock = New WfcDockPane
    Set consoleDock = New WfcDockPane
    Set watchDock = New WfcDockPane
    Set editorConsole = New WfcConsole
    filesDock.Attach Me, paneFiles, gripFiles, "Project files", "left", 2700, 5400
    inspectorDock.Attach Me, paneInspector, gripInspector, "Properties", "right", 2800, 6180
    consoleDock.Attach Me, paneConsole, gripConsole, "Console", "bottom", 7200, 3120
    filesDock.SetChrome closeFiles, False
    inspectorDock.SetChrome closeProperties, False
    consoleDock.SetChrome closeConsole, False
    watchDock.Attach Me, paneWatch, gripWatch, "Watches", "right", 4500, 5400
    watchDock.SetChrome closeWatch, False
    watchDock.SetOpen EditorNumber("View", "Watches", 0) <> 0
    lvwWatch.ColumnHeaders.Add , "expression", "Expression", 1000
    lvwWatch.ColumnHeaders.Add , "value", "Value", 1150
    lvwWatch.ColumnHeaders.Add , "type", "Type", 800
    editorConsole.Attach txtConsole
    frontShell = -1
    PrepareShells
    editorConsole.WriteLine "WFC Editor"
    toolBar.Attach Me, picTools, "Standard"
    toolBar.AddButton "open", "Open (Ctrl+O)", "open"
    toolBar.AddButton "save", "Save (Ctrl+S)", "save"
    toolBar.AddSeparator
    toolBar.AddButton "run", "Run (Ctrl+F5)", "run"
    toolBar.AddButton "build", "Build", "build"
    toolBar.AddButton "debug", "Start (F5)", "debug"
    toolBar.AddButton "end", "End", "end"
    toolBar.AddSeparator
    toolBar.AddButton "into", "Step Into (F8)", "into"
    toolBar.AddButton "over", "Step Over (Shift+F8)", "over"
    toolBar.AddButton "out", "Step Out (Ctrl+Shift+F8)", "out"
    toolBar.AddSeparator
    toolBar.AddButton "breakpoint", "Toggle Breakpoint (F9)", "breakpoint"
    toolBar.AddButton "watch", "Watches", "watch"
    toolBar.Restore EditorSetting("Toolbar", "Standard", "")
    lineNumbers = EditorNumber("View", "LineNumbers", 1) <> 0
    panesReady = True
    SetEditorIcon Me.hwnd
    path = ResolveCompiler("")
    If Len(path) > 0 Then txtWfc.Text = path
    cboParts.AddItem "CommandButton"
    cboParts.AddItem "Label"
    cboParts.AddItem "TextBox"
    cboParts.AddItem "CheckBox"
    cboParts.AddItem "OptionButton"
    cboParts.AddItem "Frame"
    cboParts.AddItem "PictureBox"
    cboParts.AddItem "ListBox"
    cboParts.AddItem "ComboBox"
    cboParts.AddItem "HScrollBar"
    cboParts.AddItem "VScrollBar"
    cboParts.AddItem "DriveListBox"
    cboParts.AddItem "DirListBox"
    cboParts.AddItem "FileListBox"
    cboParts.AddItem "Image"
    cboParts.AddItem "Shape"
    cboParts.AddItem "Line"
    cboParts.AddItem "Timer"
    cboParts.ListIndex = 0
    WidenList cboValue.hwnd, 140
    path = Unquote(Trim$(Command$))
    ShowView False
    If Len(path) > 0 Then OpenWorkspace path
End Sub

Private Sub Form_Resize()
    ArrangeEditor
End Sub

Public Sub ArrangeEditor()
    Dim w As Long, h As Long, sideX As Long, workX As Long, workTop As Long
    Dim workBottom As Long, contentWidth As Long, consoleHeight As Long
    Dim x As Long, y As Long
    If Not panesReady Then Exit Sub
    w = Me.ScaleWidth
    h = Me.ScaleHeight
    EditorClient Me.hwnd, w, h
    If w < 4200 Or h < 3000 Then Exit Sub
    stsEditor.Move 0, h - stsEditor.Height, w
    If w > stsEditor.Panels("mode").Width Then
        stsEditor.Panels("message").Width = w - stsEditor.Panels("mode").Width
    End If
    ' The toolbar takes a strip of its edge; the rest lies in x to w, y to h.
    h = h - stsEditor.Height
    Select Case toolBar.DockEdge
    Case "top"
        toolBar.Place 0, 0, w
        y = toolBar.Thickness
    Case "bottom"
        h = h - toolBar.Thickness
        toolBar.Place 0, h, w
    Case "left"
        toolBar.Place 0, 0, h
        x = toolBar.Thickness
    Case "right"
        w = w - toolBar.Thickness
        toolBar.Place w, 0, h
    End Select
    lblWorkspace.Move x + 120, y + 185
    txtWorkspace.Move x + 1035, y + 120, w - x - 1185
    workTop = y + 1050
    lblWfc.Move x + 120, h - 480
    txtWfc.Move x + 1035, h - 540
    cmdWfc.Move x + 5940, h - 540
    workBottom = h - 675
    If consoleDock.Docked And consoleDock.Visible Then
        consoleHeight = h \ 6
        If consoleHeight > 1470 Then consoleHeight = 1470
        If tabConsole.Visible Then consoleHeight = consoleHeight + 360
        If frontShell >= 0 Then consoleHeight = h \ 3
        consoleDock.DockBounds x + 120, workBottom - consoleHeight, w - x - 240, consoleHeight
        workBottom = workBottom - consoleHeight - 120
    End If
    If workBottom < workTop + 240 Then workBottom = workTop + 240
    workX = x + 120
    If filesDock.Docked And filesDock.Visible Then
        filesDock.DockBounds workX, workTop, 2115, workBottom - workTop
        workX = workX + 2235
    End If
    sideX = w - 120
    If watchDock.Docked And watchDock.Visible Then
        sideX = w - 3120
        watchDock.DockBounds sideX, workTop, 3000, workBottom - workTop
        sideX = sideX - 120
    End If
    If inspectorDock.Docked And inspectorDock.Visible Then
        sideX = sideX - 2520
        inspectorDock.DockBounds sideX, workTop, 2520, workBottom - workTop
        sideX = sideX - 120
    End If
    contentWidth = sideX - workX
    If contentWidth < 240 Then contentWidth = 240
    cmdDesign.Move workX, workTop - 435
    cmdSource.Move workX + 1080, cmdDesign.Top
    cmdUndo.Move workX + 2160, cmdDesign.Top
    lblDocument.Move workX + 3780, cmdDesign.Top + 60
    PlaceSource workX, workTop, contentWidth, workBottom - workTop
    picLayout.Move workX, workTop, contentWidth, workBottom - workTop
    SizeDockContents
    SyncWindowMenus
    If designing Then DrawLayout
End Sub

Public Sub SizeDockContents()
    Dim room As Long, width As Long, y As Long, listHeight As Long
    If Not panesReady Then Exit Sub
    width = paneFiles.ScaleWidth
    room = paneFiles.ScaleHeight
    If room > 1000 And width > 600 Then
        lstFiles.Width = width
        lstFiles.Height = room - 760
        cmdLink.Top = room - 360
        cmdUnlink.Top = cmdLink.Top
    End If
    width = paneInspector.ScaleWidth
    room = paneInspector.ScaleHeight
    If width > 2100 Then
        listHeight = room - 4185
        If listHeight < 600 Then listHeight = 600
        lstObjects.Height = listHeight
        y = lstObjects.Top + lstObjects.Height + 105
        lblPosition.Top = y
        txtX.Top = y + 315
        txtY.Top = txtX.Top + 375
        txtW.Top = txtY.Top + 375
        txtH.Top = txtW.Top + 375
        txtCaption.Top = txtH.Top + 375
        lblX.Top = txtX.Top + 45
        lblY.Top = txtY.Top + 45
        lblW.Top = txtW.Top + 45
        lblH.Top = txtH.Top + 45
        lblCaption.Top = txtCaption.Top + 45
        cmdApply.Top = txtCaption.Top + 405
        cboProperty.Top = cmdApply.Top + 435
        cboValue.Top = cboProperty.Top
        cboParts.Top = cboProperty.Top + 420
        cmdAdd.Top = cboParts.Top
        lstObjects.Width = width
        txtX.Width = width - 975
        txtY.Width = txtX.Width
        txtW.Width = txtX.Width
        txtH.Width = txtX.Width
        txtCaption.Width = txtX.Width
        cmdApply.Width = width - 90
        cboProperty.Width = 1215
        cboValue.Left = 1275
        cboValue.Width = width - 1365
    End If
    width = paneWatch.ScaleWidth
    room = paneWatch.ScaleHeight
    If room > 1800 And width > 900 Then
        lvwWatch.Width = width
        lvwWatch.Height = room - 1230
        txtWatch.Width = width
        txtWatch.Top = room - 780
        cmdWatchAdd.Top = room - 360
        cmdWatchEdit.Top = cmdWatchAdd.Top
        cmdWatchRemove.Top = cmdWatchAdd.Top
    End If
    width = paneConsole.ScaleWidth
    room = paneConsole.ScaleHeight
    If room > 720 And width > 1200 Then
        y = 360
        If tabConsole.Visible Then
            y = 720
            tabConsole.Width = width - 840
            cmdShellNew.Left = width - 780
            cmdShellClose.Left = width - 390
        End If
        txtConsole.Move 0, y, width, room - y - txtCommand.Height - 30
        txtCommand.Width = width
        txtCommand.Top = room - txtCommand.Height
        picShell.Move 0, y, width - vsbShell.Width, room - y
        vsbShell.Move width - vsbShell.Width, y, vsbShell.Width, room - y
        If frontShell >= 0 Then
            shells(frontShell).FitTo
            shells(frontShell).Repaint
            SyncShellScroll
        End If
    End If
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    If toolMode = "build" Then
        EditorStatus "A build is running. Wait for it to finish before closing."
        Cancel = 1
        Exit Sub
    End If
    If Len(toolMode) > 0 Then EndProgram
    If Not CanSwitch() Then
        Cancel = 1
        Exit Sub
    End If
    CloseAllShells
    If panesReady Then
        panesReady = False
        toolBar.Shutdown
        filesDock.Shutdown
        inspectorDock.Shutdown
        consoleDock.Shutdown
        watchDock.Shutdown
    End If
End Sub

Private Sub SyncWindowMenus()
    mnuToolsPane.Checked = toolBar.Visible
    mnuFilesPane.Checked = filesDock.Visible
    mnuPropertiesPane.Checked = inspectorDock.Visible
    mnuPropertiesPane.Enabled = ExtensionOf(activePath) = "frm"
    mnuConsolePane.Checked = consoleDock.Visible
    mnuWatchPane.Checked = watchDock.Visible
End Sub

Private Sub TogglePane(ByVal id As Long)
    Select Case id
    Case 1: toolBar.SetOpen Not toolBar.Visible
    Case 2: filesDock.SetOpen Not filesDock.Visible
    Case 3
        If ExtensionOf(activePath) <> "frm" Then Exit Sub
        If Not designing Then
            SyncSource
            inspectorDock.SetOpen True
            ShowView True
        Else
            inspectorDock.SetOpen Not inspectorDock.IsOpen
        End If
    Case 4: consoleDock.SetOpen Not consoleDock.Visible
    Case 5: OpenWatches Not watchDock.Visible
    End Select
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button <> 2 Or Y >= 0 Or Not panesReady Then Exit Sub
    ChoosePanes
End Sub

Private Sub ChoosePanes()
    TogglePane PaneContextMenu(Me.hwnd, toolBar.Visible, filesDock.Visible, _
                              inspectorDock.Visible, consoleDock.Visible, _
                              watchDock.Visible)
End Sub

Private Sub mnuToolsPane_Click()
    TogglePane 1
End Sub

Private Sub mnuFilesPane_Click()
    TogglePane 2
End Sub

Private Sub mnuPropertiesPane_Click()
    TogglePane 3
End Sub

Private Sub mnuConsolePane_Click()
    TogglePane 4
End Sub

Private Sub mnuWatchPane_Click()
    TogglePane 5
End Sub

Private Sub closeWatch_Click()
    OpenWatches False
End Sub

Private Sub closeFiles_Click()
    filesDock.SetOpen False
End Sub

Private Sub closeProperties_Click()
    inspectorDock.SetOpen False
End Sub

Private Sub closeConsole_Click()
    consoleDock.SetOpen False
End Sub

' ---- The toolbar draws itself and says what the mouse did.

Private Sub picTools_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    toolBar.MouseDown Button, CLng(X), CLng(Y)
    tmrTools.Enabled = toolBar.NeedsPoll
End Sub

Private Sub picTools_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    toolBar.MouseMove CLng(X), CLng(Y)
    tmrTools.Enabled = toolBar.NeedsPoll
End Sub

Private Sub picTools_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    toolBar.MouseUp Button, CLng(X), CLng(Y)
End Sub

Private Sub picTools_DblClick()
    toolBar.DoubleClick
    tmrTools.Enabled = toolBar.NeedsPoll
End Sub

Private Sub tmrTools_Timer()
    If Not panesReady Then Exit Sub
    toolBar.Poll
    tmrTools.Enabled = toolBar.NeedsPoll
End Sub

Private Sub toolBar_Moved()
    ArrangeEditor
    tmrTools.Enabled = toolBar.NeedsPoll
End Sub

Private Sub toolBar_Placed()
    KeepEditorSetting "Toolbar", "Standard", toolBar.State
End Sub

Private Sub toolBar_ContextMenu()
    ChoosePanes
End Sub

Private Sub gripFiles_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If filesDock.BeginDrag(Button, X, Y) Then tmrDockDrag.Enabled = True
End Sub

Private Sub gripFiles_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    filesDock.EndDrag
End Sub

Private Sub gripFiles_DblClick()
    filesDock.Toggle
End Sub

Private Sub gripInspector_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If inspectorDock.BeginDrag(Button, X, Y) Then tmrDockDrag.Enabled = True
End Sub

Private Sub gripInspector_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    inspectorDock.EndDrag
End Sub

Private Sub gripInspector_DblClick()
    inspectorDock.Toggle
End Sub

Private Sub gripConsole_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If consoleDock.BeginDrag(Button, X, Y) Then tmrDockDrag.Enabled = True
End Sub

Private Sub gripConsole_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    consoleDock.EndDrag
End Sub

Private Sub gripConsole_DblClick()
    consoleDock.Toggle
End Sub

Private Sub gripWatch_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If watchDock.BeginDrag(Button, X, Y) Then tmrDockDrag.Enabled = True
End Sub

Private Sub gripWatch_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    watchDock.EndDrag
End Sub

Private Sub gripWatch_DblClick()
    watchDock.Toggle
End Sub

Private Sub tmrDockDrag_Timer()
    If Not panesReady Then Exit Sub
    tmrDockDrag.Enabled = filesDock.PollDrag() Or _
                          inspectorDock.PollDrag() Or consoleDock.PollDrag() Or _
                          watchDock.PollDrag()
End Sub

Private Sub EditorStatus(ByVal text As String)
    stsEditor.Panels("message").Text = text
    If Not editorConsole Is Nothing Then editorConsole.WriteLine text
End Sub

Private Sub SyncCommands()
    mnuSave.Enabled = Len(activePath) > 0
    mnuUndo.Enabled = cmdUndo.Enabled
    mnuDesign.Enabled = cmdDesign.Enabled
    mnuSource.Enabled = cmdSource.Enabled
    mnuDesign.Checked = designing
    mnuSource.Checked = Not designing And Len(activePath) > 0
    mnuAddFile.Enabled = cmdLink.Enabled
    mnuRemoveFile.Enabled = cmdUnlink.Enabled
    mnuRun.Enabled = Len(runTarget) > 0 And Len(toolMode) = 0
    mnuBuild.Enabled = mnuRun.Enabled
    mnuDebug.Enabled = mnuRun.Enabled Or debugPaused
    If debugPaused Then
        mnuDebug.Caption = "&Continue" & vbTab & "F5"
    Else
        mnuDebug.Caption = "&Start" & vbTab & "F5"
    End If
    mnuStepInto.Enabled = debugPaused
    mnuStepOver.Enabled = debugPaused
    mnuStepOut.Enabled = debugPaused
    mnuEnd.Enabled = toolMode = "run" Or toolMode = "debug"
    mnuDebugEnd.Enabled = toolMode = "debug"
    mnuBreakpoint.Enabled = Len(activePath) > 0 And Not designing
    mnuClearBreakpoints.Enabled = BreakpointCount() > 0
    mnuRunToCursor.Enabled = mnuBreakpoint.Enabled And mnuDebug.Enabled
    mnuShowNext.Enabled = debugPaused
    mnuQuickWatch.Enabled = debugPaused
    SyncWatchCommands
    mnuLineNumbers.Checked = lineNumbers
    ' The debugger names lines of the source it started with.
    txtSource.Locked = Len(activePath) = 0 Or toolMode = "debug"
    toolBar.SetEnabled "save", mnuSave.Enabled
    toolBar.SetEnabled "run", mnuRun.Enabled
    toolBar.SetEnabled "build", mnuBuild.Enabled
    toolBar.SetEnabled "debug", mnuDebug.Enabled
    toolBar.SetTip "debug", IIf(debugPaused, "Continue (F5)", "Start (F5)")
    toolBar.SetEnabled "end", mnuEnd.Enabled
    toolBar.SetEnabled "into", mnuStepInto.Enabled
    toolBar.SetEnabled "over", mnuStepOver.Enabled
    toolBar.SetEnabled "out", mnuStepOut.Enabled
    toolBar.SetEnabled "breakpoint", mnuBreakpoint.Enabled
    ShowModeCaption
End Sub

' The title says when the program runs or is in break mode, as in VB6.
Private Sub ShowModeCaption()
    Dim text As String
    text = baseCaption
    If Len(text) = 0 Then text = "WFC Editor"
    If debugPaused Then
        text = text & " [break]"
    ElseIf toolMode = "run" Or toolMode = "debug" Then
        text = text & " [run]"
    End If
    If Me.Caption <> text Then Me.Caption = text
End Sub

Private Sub mnuOpen_Click()
    OpenFromDialog
End Sub

Private Sub mnuNewForm_Click()
    NewFormFile
End Sub

Private Sub mnuNewProject_Click()
    Dim path As String, formPath As String, name As String, startup As String
    Dim projectText As String, formText As String, disk As String
    If Not ToolIdle() Then Exit Sub
    path = PickPath("Create a Visual Basic project", "Visual Basic projects|*.vbp", _
        FolderOf(workspacePath) & "Project1.vbp", True, "vbp")
    If Len(path) = 0 Then Exit Sub
    path = FullEditorPath(path)
    If ExtensionOf(path) <> "vbp" Or FileExists(path) Then
        EditorStatus "Choose an unused .vbp file name."
        Exit Sub
    End If
    name = NewFormName(path)
    startup = name & "Form"
    formPath = FolderOf(path) & startup & ".frm"
    If FileExists(formPath) Then
        EditorStatus FileTitle(formPath) & " already exists. Choose a different project name."
        Exit Sub
    End If
    If Not CanSwitch() Then Exit Sub
    formText = StarterForm(startup)
    projectText = "Type=Exe" & vbCrLf & "Form=" & FileTitle(formPath) & vbCrLf & _
        "Startup=" & Arg(startup) & vbCrLf & "Name=" & Arg(name) & vbCrLf
    If Not CreateEditorFile(formPath, formText) Then
        EditorStatus "Could not create " & FileTitle(formPath) & "."
        Exit Sub
    End If
    If Not CreateEditorFile(path, projectText) Then
        On Error Resume Next
        If ReadFileText(formPath, disk) Then
            If disk = formText Then Kill formPath
        End If
        On Error GoTo 0
        EditorStatus "Could not create " & FileTitle(path) & "."
        Exit Sub
    End If
    SetWorkspace path
    LoadDocument formPath
    EditorStatus "Created " & FileTitle(path) & " and " & FileTitle(formPath) & "."
End Sub

Private Sub mnuNewWindow_Click()
    Dim executable As String, arguments As String, result As Long
    executable = EditorExecutable()
    If Len(workspacePath) > 0 Then arguments = Arg(workspacePath)
    If LCase$(FileTitle(executable)) = "wfc.exe" Then
        arguments = Arg(App.Path & "\wfceditor.vbp") & " -- " & arguments
    End If
    result = LaunchEditorProgram(Me.hwnd, executable, arguments, "")
    If result > 32 Then
        EditorStatus "Opened a new editor window."
    Else
        EditorStatus "Could not open another editor window (Windows error " & _
                     CStr(result) & ")."
    End If
End Sub

Private Sub mnuSave_Click()
    SaveActiveFile
End Sub

Private Sub mnuExit_Click()
    Unload Me
End Sub

Private Sub mnuUndo_Click()
    cmdUndo_Click
End Sub

Private Sub mnuDesign_Click()
    cmdDesign_Click
End Sub

Private Sub mnuSource_Click()
    cmdSource_Click
End Sub

Private Sub mnuAddFile_Click()
    cmdLink_Click
End Sub

Private Sub mnuRemoveFile_Click()
    cmdUnlink_Click
End Sub

Private Sub mnuRun_Click()
    RunProject
End Sub

Private Sub mnuBuild_Click()
    BuildProject
End Sub

Private Sub mnuDebug_Click()
    DebugProject
End Sub

Private Sub toolBar_ButtonClick(ByVal Key As String)
    Select Case Key
    Case "open": OpenFromDialog
    Case "save": SaveActiveFile
    Case "run": RunProject
    Case "build": BuildProject
    Case "debug": DebugProject
    Case "end": EndProgram
    Case "into": mnuStepInto_Click
    Case "over": mnuStepOver_Click
    Case "out": mnuStepOut_Click
    Case "breakpoint": ToggleBreakpoint
    Case "watch": OpenWatches Not watchDock.Visible
    End Select
End Sub

Private Function PickPath(ByVal title As String, ByVal filter As String, _
                          ByVal current As String, ByVal saveAs As Boolean, _
                          Optional ByVal suffix As String = "exe") As String
    On Error GoTo Cancelled
    dlgFile.CancelError = True
    dlgFile.DialogTitle = title
    dlgFile.Filter = filter
    dlgFile.FilterIndex = 1
    dlgFile.FileName = current
    If saveAs Then
        dlgFile.DefaultExt = suffix
        dlgFile.Flags = 10
        dlgFile.ShowSave
    Else
        dlgFile.Flags = 4104
        dlgFile.ShowOpen
    End If
    PickPath = dlgFile.FileName
Cancelled:
End Function

Private Sub OpenFromDialog()
    Dim path As String, i As Long
    path = PickPath("Open Visual Basic file", _
        "Visual Basic files|*.vbp;*.frm;*.bas;*.cls;*.ctl|All files|*.*", _
        workspacePath, False)
    If Len(path) = 0 Then Exit Sub
    path = FullEditorPath(path)
    For i = 0 To fileCount - 1
        If LCase$(files(i)) = LCase$(path) Then
            If path = activePath Then Exit Sub
            If CanSwitch() Then LoadDocument path
            Exit Sub
        End If
    Next i
    OpenWorkspace path
End Sub

Private Function NewFormName(ByVal path As String) As String
    Dim name As String, letter As String, i As Long
    name = FileTitle(path)
    name = Left$(name, Len(name) - 4)
    For i = 1 To Len(name)
        letter = Mid$(name, i, 1)
        If letter Like "[A-Za-z0-9_]" Then
            NewFormName = NewFormName & letter
        Else
            NewFormName = NewFormName & "_"
        End If
    Next i
    If Not Left$(NewFormName, 1) Like "[A-Za-z]" Then
        NewFormName = "Form" & NewFormName
    End If
    NewFormName = Left$(NewFormName, 40)
End Function

Private Function StarterForm(ByVal name As String) As String
    StarterForm = "VERSION 5.00" & vbCrLf & "Begin VB.Form " & name & vbCrLf & _
        "   Caption         =   " & Arg(name) & vbCrLf & _
        "   ClientHeight    =   3600" & vbCrLf & _
        "   ClientWidth     =   4800" & vbCrLf & "End" & vbCrLf & _
        "Attribute VB_Name = " & Arg(name) & vbCrLf & _
        "Attribute VB_PredeclaredId = True" & vbCrLf & "Option Explicit" & vbCrLf
End Function

Private Sub NewFormFile()
    Dim path As String, text As String, name As String
    Dim problem As String, detail As String
    path = PickPath("Create a Visual Basic form", "Visual Basic forms|*.frm", _
        FolderOf(workspacePath) & "Form1.frm", True, "frm")
    If Len(path) = 0 Then Exit Sub
    If ExtensionOf(path) <> "frm" Or FileExists(path) Then
        EditorStatus "Choose an unused .frm file name."
        Exit Sub
    End If
    If Not CanSwitch() Then Exit Sub
    path = FullEditorPath(path)
    name = NewFormName(path)
    text = StarterForm(name)
    If Not CreateEditorFile(path, text) Then
        EditorStatus "Could not create " & FileTitle(path) & "."
        Exit Sub
    End If
    If ExtensionOf(workspacePath) = "vbp" Then
        problem = AddMember(workspacePath, path, detail)
        LoadFileList
        If Len(problem) > 0 Then AddFileToList path, FileTitle(path)
        LoadDocument path
        If Len(problem) > 0 Then
            EditorStatus "Created form. Could not add it to the project: " & problem
        Else
            EditorStatus "Created " & FileTitle(path) & " in the project."
        End If
    Else
        workspacePath = path
        txtWorkspace.Text = path
        runTarget = ""
        LoadFileList
        LoadDocument path
    End If
End Sub

Private Function IsSource(ByVal path As String) As Boolean
    Select Case ExtensionOf(path)
    Case "vbp", "frm", "bas", "cls", "ctl", "pag", "dsr", "dob", "txt"
        IsSource = True
    End Select
End Function

' Opening another project while the program runs would leave it running
' without an End: VB6 asks to end it first.
Private Function ToolIdle() As Boolean
    ToolIdle = Len(toolMode) = 0
    If Not ToolIdle Then EditorStatus "End the program or wait for the build first."
End Function

Private Sub OpenWorkspace(ByVal path As String)
    If Not ToolIdle() Then Exit Sub
    If Not IsSource(path) Or Not FileExists(path) Then
        EditorStatus "Choose a readable Visual Basic project or source file."
        Exit Sub
    End If
    If Not CanSwitch() Then Exit Sub
    SetWorkspace path
    LoadDocument workspacePath
End Sub

Private Sub SetWorkspace(ByVal path As String)
    workspacePath = FullEditorPath(path)
    runTarget = ""
    If ExtensionOf(path) = "vbp" Or ExtensionOf(path) = "bas" Then
        runTarget = workspacePath
    End If
    txtWorkspace.Text = workspacePath
    LoadFileList
End Sub

Private Sub AddFileToList(ByVal path As String, ByVal label As String)
    Dim i As Long
    path = FullEditorPath(path)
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
    Dim kind As String, projectName As String
    settingLists = True
    lstFiles.Clear
    fileCount = 0
    AddFileToList workspacePath, FileTitle(workspacePath)
    If ExtensionOf(workspacePath) = "vbp" Then
        projectName = FileTitle(workspacePath)
        n = ReadKeyFile(workspacePath, entries)
        For i = 0 To n - 1
            If LCase$(entries(i).Key) = "name" And Len(Unquote(entries(i).Value)) > 0 Then
                projectName = Unquote(entries(i).Value)
            End If
            kind = MemberKind(entries(i).Key)
            If Len(kind) > 0 Then
                path = ResolvePath(FolderOf(workspacePath), _
                       Unquote(MemberFile(entries(i).Value)))
                AddFileToList path, FileTitle(path) & "  (" & kind & ")"
            End If
        Next i
    End If
    baseCaption = "WFC Editor"
    If Len(projectName) > 0 Then baseCaption = projectName & " - " & baseCaption
    ShowModeCaption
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
    SyncCommands
End Sub

Private Sub lstFiles_Click()
    Dim index As Long, path As String
    If settingLists Then Exit Sub
    index = lstFiles.ListIndex
    If index < 0 Then Exit Sub
    If Not IsSource(files(index)) Then
        cmdUnlink.Enabled = index > 0
        SyncCommands
        EditorStatus "This project member is a binary resource."
        Exit Sub
    End If
    path = files(index)
    If path <> activePath Then
        If CanSwitch() Then LoadDocument path
    End If
    SelectFileInList
End Sub

Private Sub LoadDocument(ByVal path As String)
    Dim text As String
    If Not IsSource(path) Then
        EditorStatus "This project member is a binary resource."
        Exit Sub
    End If
    If Not ReadFileText(path, text) Then
        EditorStatus "Cannot open " & FileTitle(path)
        Exit Sub
    End If
    If InStr(text, Chr$(0)) > 0 Then
        EditorStatus "This file is not supported as text."
        Exit Sub
    End If
    activePath = path
    savedText = text
    documentText = text
    hasUndo = False
    picked = 0
    SelectFileInList
    EditorStatus "Opened " & FileTitle(path)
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
    Dim text As String
    If showingSource Or Len(activePath) = 0 Or designing Then Exit Sub
    lblDocument.Caption = FileTitle(activePath) & " *"
    If FileHasBreakpoints(FileTitle(activePath)) Then
        text = txtSource.Text
        If MoveBreakpoints(FileTitle(activePath), sourceKnown, text, _
                           txtSource.SelStart + txtSource.SelLength) Then SyncCommands
        sourceKnown = text
    End If
    DrawMargin False
End Sub

' Lines that came or went without typing in the source (a layout change, or
' edits that are given up) move the breakpoints too.
Private Sub FollowDocument(ByVal before As String, ByVal after As String)
    Call MoveBreakpoints(FileTitle(activePath), WindowsLines(before), _
                         WindowsLines(after), -1)
End Sub

Private Function SaveDocument() As Boolean
    Dim problem As String
    SyncSource
    If documentText <> savedText Then
        problem = SaveEditorFile(activePath, savedText, documentText)
        If Len(problem) > 0 Then
            EditorStatus problem
            Exit Function
        End If
        savedText = documentText
        If activePath = workspacePath And ExtensionOf(workspacePath) = "vbp" Then
            LoadFileList
            SelectFileInList
        End If
        EditorStatus "Saved " & FileTitle(activePath)
    End If
    lblDocument.Caption = FileTitle(activePath)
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
        If choice = vbNo Then FollowDocument documentText, savedText
        If choice = vbCancel Then CanSwitch = False
    End If
End Function

Private Sub SaveActiveFile()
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
        EditorStatus problem
        Exit Sub
    End If
    If activePath = workspacePath Then
        LoadDocument workspacePath
    End If
    LoadFileList
    SelectFileInList
    EditorStatus detail
End Sub

Private Sub ShowView(ByVal wantDesign As Boolean)
    designing = wantDesign
    txtSource.Visible = Not designing
    picLayout.Visible = designing
    inspectorDock.ShowPane designing And inspectorDock.IsOpen
    cmdUndo.Enabled = designing And hasUndo
    cmdSource.Enabled = Len(activePath) > 0 And designing
    cmdDesign.Enabled = ExtensionOf(activePath) = "frm" And Not designing
    cmdLink.Enabled = ExtensionOf(workspacePath) = "vbp"
    cmdUnlink.Enabled = cmdLink.Enabled And lstFiles.ListIndex > 0
    SyncCommands
    If designing Then
        stsEditor.Panels("mode").Text = "Design"
    ElseIf Len(activePath) > 0 Then
        stsEditor.Panels("mode").Text = "Source"
    Else
        stsEditor.Panels("mode").Text = ""
    End If
    If designing Then
        RefreshLayouts
    Else
        showingSource = True
        txtSource.Text = WindowsLines(documentText)
        showingSource = False
        sourceShown = txtSource.Text
        sourceKnown = sourceShown
    End If
    ArrangeEditor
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
        EditorStatus "Cannot read this form header. Open Source to edit it."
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
    cboProperty.Enabled = ItemCount > 0
    cboValue.Enabled = ItemCount > 0
    If ItemCount = 0 Then Exit Sub
    hasBounds = (picked = 0 Or (Items(picked).W > 0 And Items(picked).H > 0)) _
                And LCase$(Items(picked).Kind) <> "vb.line"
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
    ShowFrameProperties
End Sub

Private Function InComponentTray(ByVal id As Long) As Boolean
    If IsMenu(id) Then Exit Function    ' the menus are on the form's menu bar
    InComponentTray = Items(id).W <= 0 Or Items(id).H <= 0
End Function

Private Sub DrawPlaceholder(ByVal id As Long, ByVal x As Double, ByVal y As Double, _
    ByVal w As Double, ByVal h As Double)
    Dim label As String, note As String, capacity As Long
    If w <= 0 Or h <= 0 Then Exit Sub
    label = Items(id).Name
    Select Case LCase$(Items(id).Kind)
    Case "vb.timer": note = "Timer"
    Case "vb.image": note = "Image"
    Case "vb.ole": note = "OLE container"
    Case "mscomdlg.commondialog", "comctllib.imagelist", "mscomctllib.imagelist": note = Items(id).Kind
    Case Else
        note = Items(id).Kind
        If Left$(LCase$(note), 3) <> "vb." And Left$(LCase$(note), 11) <> "mscomctllib" Then
            note = "Unsupported " & note
        End If
    End Select
    picLayout.Line (x, y)-(x + w, y + h), &HF9F5F0, BF
    picLayout.Line (x, y)-(x + w, y + h), &H9C8F81, B
    capacity = Int(w / 105)
    picLayout.CurrentX = x + 45
    picLayout.CurrentY = y + 15
    If h >= 315 Then
        picLayout.Print RTrim$(Left$(label, capacity))
        picLayout.CurrentX = x + 45
        picLayout.CurrentY = y + 200
        picLayout.Print RTrim$(Left$(note, capacity))
    Else
        picLayout.Print RTrim$(Left$(label & " | " & note, capacity))
    End If
End Sub

Private Sub DrawLayout()
    Dim i As Long, x As Double, y As Double, w As Double, h As Double
    Dim formRight As Double, formBottom As Double
    Dim selectionX As Double, selectionY As Double
    Dim selectionW As Double, selectionH As Double
    Dim trays As Long, columns As Long, room As Double, pixelX As Double, pixelY As Double
    Dim left As Long, top As Long, right As Long, bottom As Long, framed As Boolean
    picLayout.Cls
    If ItemCount = 0 Then Exit Sub
    pixelX = Screen.TwipsPerPixelX
    pixelY = Screen.TwipsPerPixelY
    w = Items(0).W
    h = Items(0).H
    If w <= 0 Then w = 4800
    If h <= 0 Then h = 3600
    framed = MakeFrame(hwnd, activePath, CLng(w / pixelX), CLng(h / pixelY))
    picLayout.Tag = IIf(framed, FrameSummary(), "no frame")
    If framed Then
        ' Windows does not make a window narrower than its title bar needs.
        If FrameWide * pixelX > w + pixelX Then w = FrameWide * pixelX
    End If
    For i = 1 To ItemCount - 1
        If InComponentTray(i) Then trays = trays + 1
    Next i
    columns = Int((picLayout.ScaleWidth - Margin) / 2280)
    If columns < 1 Then columns = 1
    room = picLayout.ScaleHeight - 2 * Margin
    If trays > 0 Then room = room - 180 - ((trays + columns - 1) \ columns) * 525
    If room < picLayout.ScaleHeight / 2 Then room = picLayout.ScaleHeight / 2
    scaleFactor = 1
    x = w + (FrameLeft + FrameRight) * pixelX
    y = h + (FrameTop + FrameBottom) * pixelY
    If x > picLayout.ScaleWidth - 2 * Margin Then
        scaleFactor = (picLayout.ScaleWidth - 2 * Margin) / x
    End If
    If y * scaleFactor > room Then scaleFactor = room / y
    If scaleFactor <= 0 Then Exit Sub
    w = CLng(w * scaleFactor / pixelX) * pixelX
    h = CLng(h * scaleFactor / pixelY) * pixelY
    clientX = (CLng(Margin / pixelX) + CLng(FrameLeft * scaleFactor)) * pixelX
    clientY = (CLng(Margin / pixelY) + CLng(FrameTop * scaleFactor)) * pixelY
    formRight = clientX + w
    formBottom = clientY + h
    frameEndX = formRight + CLng(FrameRight * scaleFactor) * pixelX
    frameEndY = formBottom + CLng(FrameBottom * scaleFactor) * pixelY
    picLayout.Line (clientX, clientY)-(formRight - pixelX, formBottom - pixelY), _
        WindowsFormColor(), BF
    If framed Then
        DrawFrame picLayout.hdc, CLng(clientX / pixelX), CLng(clientY / pixelY), _
                  CLng(w / pixelX), CLng(h / pixelY), scaleFactor
    End If
    trays = 0
    For i = 1 To ItemCount - 1
        w = 0
        If InComponentTray(i) Then
            x = Margin + (trays Mod columns) * 2280
            y = frameEndY + 180 + (trays \ columns) * 525
            w = 2160
            h = 435
            trays = trays + 1
            DrawPlaceholder i, x, y, w, h
        ElseIf IsMenu(i) Then
            If MenuBarArea(i, left, top, right, bottom) Then
                x = clientX + left * scaleFactor * pixelX
                y = clientY + top * scaleFactor * pixelY
                w = (right - left) * scaleFactor * pixelX
                h = (bottom - top - 1) * scaleFactor * pixelY
            End If
        Else
            x = clientX + Items(i).AbsX * scaleFactor
            y = clientY + Items(i).AbsY * scaleFactor
            w = Items(i).W * scaleFactor
            h = Items(i).H * scaleFactor
            If Not PaintNativePreview(picLayout, activePath, i, x, y, w, h, clientX, _
                                      clientY, formRight, formBottom, scaleFactor) Then
                DrawPlaceholder i, x, y, w, h
            End If
        End If
        If i = picked Then
            selectionX = x: selectionY = y
            selectionW = w: selectionH = h
        End If
    Next i
    If Not framed Or FrameOutline >= 0 Then
        x = clientX - CLng(FrameLeft * scaleFactor) * pixelX - pixelX
        y = clientY - CLng(FrameTop * scaleFactor) * pixelY - pixelY
        If framed Then
            picLayout.Line (x, y)-(frameEndX, frameEndY), FrameOutline, B
            If FrameRounded Then
                RoundCorners picLayout.hdc, CLng(x / pixelX), CLng(y / pixelY), _
                             CLng(frameEndX / pixelX), CLng(frameEndY / pixelY), _
                             PreviewColor(picLayout.BackColor), scaleFactor / pixelX
            End If
        Else
            picLayout.Line (x, y)-(frameEndX, frameEndY), &H605448, B
        End If
    End If
    If picked = 0 Then
        DrawHandle frameEndX, (clientY + formBottom) / 2
        DrawHandle (clientX + formRight) / 2, frameEndY
        DrawHandle frameEndX, frameEndY
    ElseIf selectionW > 0 Then
        picLayout.Line (selectionX, selectionY)- _
            (selectionX + selectionW, selectionY + selectionH), &HA16A13, B
    End If
End Sub

' A selected form has handles where the pointer can resize it.
Private Sub DrawHandle(ByVal x As Double, ByVal y As Double)
    picLayout.Line (x - 15, y - 45)-(x + 75, y + 45), &HA16A13, BF
End Sub

' The edge of the form's window at a point: 1 right, 2 bottom, 3 both.
Private Function FrameEdgeAt(ByVal x As Single, ByVal y As Single) As Long
    If ItemCount = 0 Or scaleFactor <= 0 Then Exit Function
    If x < clientX Or y < Margin Or x > frameEndX + 120 Or y > frameEndY + 120 Then
        Exit Function
    End If
    If x >= frameEndX - 45 Then FrameEdgeAt = 1
    If y >= frameEndY - 45 Then FrameEdgeAt = FrameEdgeAt + 2
End Function

' The outline that follows the pointer; drawing it again takes it away.
Private Sub DrawSizeOutline()
    picLayout.DrawMode = 6
    picLayout.Line (Margin, Margin)-(outlineX, outlineY), , B
    picLayout.DrawMode = 13
End Sub

Private Sub MoveSizeOutline(ByVal x As Single, ByVal y As Single)
    Dim least As Single
    least = clientX + 240 * scaleFactor
    If (resizing And 1) = 0 Then x = frameEndX
    If x < least Then x = least
    least = clientY + 15
    If (resizing And 2) = 0 Then y = frameEndY
    If y < least Then y = least
    outlineX = x
    outlineY = y
End Sub

Private Sub picLayout_MouseDown(Button As Integer, Shift As Integer, _
                                X As Single, Y As Single)
    Dim i As Long, tx As Double, ty As Double, chosen As Long
    If Button <> 1 Or scaleFactor <= 0 Or ItemCount = 0 Then Exit Sub
    tx = (X - clientX) / scaleFactor
    ty = (Y - clientY) / scaleFactor
    resizing = FrameEdgeAt(X, Y)
    picked = 0
    If resizing = 0 Then
        chosen = MenuBarItemAt(Int(tx / Screen.TwipsPerPixelX), _
                               Int(ty / Screen.TwipsPerPixelY))
        picked = chosen
        If chosen = 0 Then
            For i = ItemCount - 1 To 1 Step -1
                If tx >= Items(i).AbsX And tx < Items(i).AbsX + Items(i).W And _
                   ty >= Items(i).AbsY And ty < Items(i).AbsY + Items(i).H Then
                    picked = i
                    Exit For
                End If
            Next i
        End If
    End If
    dragging = picked > 0 And chosen = 0
    startX = X
    startY = Y
    PickObject picked
    If chosen > 0 Then
        ' The menu opens once this event is over, as it waits for the user.
        menuToOpen = chosen
        tmrMenu.Enabled = True
    ElseIf resizing <> 0 Then
        MoveSizeOutline frameEndX, frameEndY
        DrawSizeOutline
    End If
End Sub

Private Sub PickObject(ByVal id As Long)
    picked = id
    settingLists = True
    lstObjects.ListIndex = picked
    settingLists = False
    ShowProperties
    DrawLayout
End Sub

Private Sub picLayout_MouseMove(Button As Integer, Shift As Integer, _
                                X As Single, Y As Single)
    Dim edge As Long
    If resizing <> 0 And Button = 1 Then
        DrawSizeOutline
        MoveSizeOutline frameEndX + X - startX, frameEndY + Y - startY
        DrawSizeOutline
        EditorStatus SizedWidth() & " x " & SizedHeight() & " twips"
        Exit Sub
    End If
    If Button <> 0 Then Exit Sub
    edge = FrameEdgeAt(X, Y)
    Select Case edge
    Case 1: edge = 9
    Case 2: edge = 7
    Case 3: edge = 8
    End Select
    If picLayout.MousePointer <> edge Then picLayout.MousePointer = edge
End Sub

' The client size the outline stands for, in whole pixels.
Private Function SizedWidth() As String
    Dim pixel As Double
    pixel = Screen.TwipsPerPixelX
    SizedWidth = CStr(CLng(CLng((Items(0).W + (outlineX - frameEndX) / scaleFactor) _
                                / pixel) * pixel))
    If (resizing And 1) = 0 Or CLng(SizedWidth) < 1 Then SizedWidth = CStr(Items(0).W)
End Function

Private Function SizedHeight() As String
    Dim pixel As Double
    pixel = Screen.TwipsPerPixelY
    SizedHeight = CStr(CLng(CLng((Items(0).H + (outlineY - frameEndY) / scaleFactor) _
                                 / pixel) * pixel))
    If (resizing And 2) = 0 Or CLng(SizedHeight) < 1 Then SizedHeight = CStr(Items(0).H)
End Function

Private Sub picLayout_MouseUp(Button As Integer, Shift As Integer, _
                              X As Single, Y As Single)
    Dim changed As String, dx As Long, dy As Long
    If resizing <> 0 Then
        DrawSizeOutline
        MoveSizeOutline frameEndX + X - startX, frameEndY + Y - startY
        changed = documentText
        If Abs(X - startX) + Abs(Y - startY) >= 15 Then
            changed = ResizeForm(changed, SizedWidth(), SizedHeight())
        End If
        resizing = 0
        CommitLayout changed
        Exit Sub
    End If
    If Not dragging Then Exit Sub
    dragging = False
    If picked < 1 Or scaleFactor <= 0 Then Exit Sub
    If Abs(X - startX) + Abs(Y - startY) < 35 Then Exit Sub
    dx = CLng((X - startX) / scaleFactor)
    dy = CLng((Y - startY) / scaleFactor)
    If LCase$(Items(picked).Kind) = "vb.line" Then
        changed = ChangeLayoutValue(documentText, picked, "X1", CStr(Items(picked).X1 + dx))
        changed = ChangeLayoutValue(changed, picked, "Y1", CStr(Items(picked).Y1 + dy))
        changed = ChangeLayoutValue(changed, picked, "X2", CStr(Items(picked).X2 + dx))
        changed = ChangeLayoutValue(changed, picked, "Y2", CStr(Items(picked).Y2 + dy))
    Else
        changed = ChangeLayoutValue(documentText, picked, "Left", CStr(Items(picked).X + dx))
        changed = ChangeLayoutValue(changed, picked, "Top", CStr(Items(picked).Y + dy))
    End If
    CommitLayout changed
End Sub

' A menu of the form's menu bar opens as when the program runs. Choosing an
' item goes to its Click procedure, as in the VB6 IDE.
Private Sub tmrMenu_Timer()
    Dim left As Long, top As Long, right As Long, bottom As Long
    Dim id As Long, x As Long, y As Long
    tmrMenu.Enabled = False
    id = menuToOpen
    menuToOpen = 0
    If Not designing Or id <= 0 Or id >= ItemCount Then Exit Sub
    If Not MenuBarArea(id, left, top, right, bottom) Then Exit Sub
    x = CLng(clientX / Screen.TwipsPerPixelX + left * scaleFactor)
    y = CLng(clientY / Screen.TwipsPerPixelY + bottom * scaleFactor)
    ScreenPoint picLayout.hwnd, x, y
    id = ChooseFromMenu(hwnd, id, x, y)
    If id > 0 Then ShowClickProcedure id
End Sub

' Opens the source at the object's Click procedure, and writes an empty one
' when there is none.
Private Sub ShowClickProcedure(ByVal id As Long)
    Dim head As String, name As String, source As String, at As Long, ending As String
    PickObject id
    name = Items(id).Name & "_Click"
    head = "Sub " & name & "("
    source = WindowsLines(documentText)
    at = FindProcedure(source, head)
    If at = 0 Then
        If toolMode = "debug" Then
            EditorStatus "End the program to write " & name & "."
            Exit Sub
        End If
        ending = LineEnding(documentText)
        If Right$(documentText, 1) <> vbLf Then documentText = documentText & ending
        documentText = documentText & ending & "Private " & head
        If Len(Items(id).Index) > 0 Then documentText = documentText & "Index As Integer"
        documentText = documentText & ")" & ending & "    " & ending & "End Sub" & ending
        hasUndo = False
        source = WindowsLines(documentText)
        at = FindProcedure(source, head)
    End If
    ShowView False
    at = InStr(at, source, vbLf)
    If at = 0 Then at = Len(source)
    Do While Mid$(source, at + 1, 1) = " "
        at = at + 1
    Loop
    txtSource.SelStart = at
    txtSource.SelLength = 0
    On Error Resume Next
    txtSource.SetFocus
End Sub

' Where the procedure's line starts to name it, or 0.
Private Function FindProcedure(ByVal source As String, ByVal head As String) As Long
    Dim at As Long, start As Long, before As String
    at = InStr(1, source, head, vbTextCompare)
    Do While at > 0
        start = InStrRev(source, vbLf, at)
        before = LCase$(Trim$(Mid$(source, start + 1, at - start - 1)))
        If before = "" Or before = "private" Or before = "public" Or _
           before = "friend" Or before = "private static" Then
            FindProcedure = at
            Exit Function
        End If
        at = InStr(at + 1, source, head, vbTextCompare)
    Loop
End Function

' The properties of a window's frame and of a menu, which change at once.
Private Sub ShowFrameProperties()
    Dim names As Variant, i As Long, before As String
    before = cboProperty.Text
    Select Case LCase$(Items(picked).Kind)
    Case "vb.form"
        names = Array("BorderStyle", "ControlBox", "MaxButton", "MDIChild", "MinButton")
    Case "vb.menu": names = Array("Checked", "Enabled", "Visible")
    Case Else: names = Array("Enabled", "Visible")
    End Select
    settingFrame = True
    cboProperty.Clear
    For i = 0 To UBound(names)
        cboProperty.AddItem names(i)
        If names(i) = before Then cboProperty.ListIndex = i
    Next i
    If cboProperty.ListIndex < 0 Then cboProperty.ListIndex = 0
    settingFrame = False
    ShowFrameValue
End Sub

Private Function BorderNames() As Variant
    BorderNames = Array("None", "Fixed Single", "Sizable", "Fixed Dialog", _
                        "Fixed ToolWindow", "Sizable ToolWindow")
End Function

Private Sub ShowFrameValue()
    Dim names As Variant, i As Long, value As Boolean
    settingFrame = True
    cboValue.Clear
    If cboProperty.Text = "BorderStyle" Then
        names = BorderNames()
        For i = 0 To UBound(names)
            cboValue.AddItem CStr(i) & " - " & names(i)
        Next i
        If Items(picked).BorderStyle >= 0 And Items(picked).BorderStyle <= 5 Then
            cboValue.ListIndex = Items(picked).BorderStyle
        End If
    Else
        cboValue.AddItem "True"
        cboValue.AddItem "False"
        Select Case cboProperty.Text
        Case "ControlBox": value = Items(picked).ControlBox
        Case "MaxButton": value = Items(picked).MaxButton
        Case "MDIChild": value = Items(picked).MdiChild
        Case "MinButton": value = Items(picked).MinButton
        Case "Checked": value = Items(picked).MenuChecked
        Case "Enabled": value = Not Items(picked).Disabled
        Case "Visible": value = Not Items(picked).Hidden
        End Select
        cboValue.ListIndex = IIf(value, 0, 1)
    End If
    settingFrame = False
End Sub

Private Sub cboProperty_Click()
    If Not settingFrame And ItemCount > 0 Then ShowFrameValue
End Sub

Private Function WithTruth(ByVal text As String, ByVal key As String, _
                           ByVal value As Boolean) As String
    If value Then
        WithTruth = ChangeLayoutValue(text, picked, key, "-1", "True")
    Else
        WithTruth = ChangeLayoutValue(text, picked, key, "0", "False")
    End If
End Function

Private Sub cboValue_Click()
    Dim changed As String, names As Variant, border As Long
    If settingFrame Or ItemCount = 0 Or cboValue.ListIndex < 0 Then Exit Sub
    If cboProperty.Text = "BorderStyle" Then
        border = cboValue.ListIndex
        If border = Items(picked).BorderStyle Then Exit Sub
        names = BorderNames()
        changed = ChangeLayoutValue(documentText, picked, "BorderStyle", _
                                    CStr(border), names(border))
        ' As in VB6, only a sizable window has the buttons unless told so.
        changed = WithTruth(changed, "MaxButton", border = 2)
        changed = WithTruth(changed, "MinButton", border = 2)
    Else
        changed = WithTruth(documentText, cboProperty.Text, cboValue.ListIndex = 0)
    End If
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
            EditorStatus "Enter whole twips for Left and Top."
            Exit Sub
        End If
    End If
    If txtW.Enabled Then
        width = Trim$(txtW.Text)
        height = Trim$(txtH.Text)
        If width <> CStr(Items(picked).W) And Not ValidTwips(width, 1) Or _
           height <> CStr(Items(picked).H) And Not ValidTwips(height, 1) Then
            EditorStatus "Width and Height must be positive whole twips."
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
    FollowDocument documentText, changed
    undoText = documentText
    hasUndo = True
    documentText = changed
    ShowView True
    EditorStatus "Layout changed. Save to write the form file."
End Sub

Private Sub cmdUndo_Click()
    If Not hasUndo Then Exit Sub
    FollowDocument documentText, undoText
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

Private Function ToolForTarget() As String
    Dim tool As String
    If Len(runTarget) = 0 Then Exit Function
    If Not SaveDocument() Then Exit Function
    tool = ResolveCompiler(txtWfc.Text)
    If Len(tool) = 0 Then
        EditorStatus "Cannot find wfc.exe. Select it using Browse."
    Else
        ToolForTarget = tool
    End If
End Function

' Starts wfc with `arguments` in the project's folder; its output streams to
' the console until it ends (tmrBuild). `mode` is run, build or debug.
Private Function StartTool(ByVal mode As String, ByVal arguments As String) As Boolean
    Dim tool As String, inputPath As String
    If Len(toolMode) > 0 Then Exit Function
    tool = ToolForTarget()
    If Len(tool) = 0 Then Exit Function
    inputPath = "NUL"
    If mode = "debug" Then
        toolPipe = OpenEditorPipe(inputPath)
        If toolPipe = 0 Then
            EditorStatus "Could not open a pipe to the WFC debugger."
            Exit Function
        End If
    End If
    If Not LaunchEditorTool(tool, arguments, FolderOf(runTarget), inputPath, _
                            toolLog, toolProcess, toolId) Then
        CloseEditorHandle toolPipe
        toolPipe = 0
        EditorStatus "Could not start " & tool & "."
        Exit Function
    End If
    toolMode = mode
    toolOffset = 0
    toolStopping = False
    buildWarned = False
    debugPaused = False
    debugTail = ""
    debugQueue = ""
    heldReply = ""
    consoleDock.SetOpen True
    SyncCommands
    tmrBuild.Enabled = True
    StartTool = True
End Function

Private Sub RunProject()
    If Len(runTarget) = 0 Or Len(toolMode) > 0 Then Exit Sub
    If StartTool("run", Arg(runTarget) & " --gui") Then
        EditorStatus "Running " & FileTitle(runTarget) & "..."
    End If
End Sub

Private Sub BuildProject()
    Dim path As String
    If Len(runTarget) = 0 Or Len(toolMode) > 0 Then Exit Sub
    buildOutput = BuildTarget()
    If StartTool("build", "--build " & Arg(runTarget) & " -o " & Arg(buildOutput)) Then
        EditorStatus "Building " & FileTitle(runTarget) & "..."
    End If
End Sub

' Build writes the program where VB6's Make puts it, without asking: the
' project's ExeName32 (beside the project), or the project's own name.
Private Function BuildTarget() As String
    Dim entries() As KeyEntry, n As Long, i As Long, name As String
    name = Left$(FileTitle(runTarget), Len(FileTitle(runTarget)) - 4) & ".exe"
    If ExtensionOf(runTarget) = "vbp" Then
        n = ReadKeyFile(runTarget, entries)
        For i = 0 To n - 1
            If LCase$(entries(i).Key) = "exename32" Then
                If Len(Unquote(entries(i).Value)) > 0 Then name = Unquote(entries(i).Value)
            End If
        Next i
    End If
    BuildTarget = FullEditorPath(ResolvePath(FolderOf(runTarget), name))
End Function

' Debug (F5): starts the program under the WFC debugger with the
' breakpoints set, or continues it from a break.
Private Sub DebugProject()
    If toolMode = "debug" Then
        If debugPaused Then
            If Len(runToLine) > 0 Then SendDebugger "tbreak " & runToLine
            SendDebugger "continue"
        End If
        runToLine = ""
        Exit Sub
    End If
    If Len(runTarget) = 0 Or Len(toolMode) > 0 Then runToLine = "": Exit Sub
    If Not StartTool("debug", Arg(runTarget) & " --interpret --debug --gui") Then
        runToLine = ""
        Exit Sub
    End If
    EditorStatus "Debugging " & FileTitle(runTarget) & "..."
    SendBreakpoints
    If Len(runToLine) > 0 Then SendDebugger "tbreak " & runToLine
    runToLine = ""
    SendDebugger "run"
End Sub

' Sends a command to the debugger. Commands that resume the program leave
' break mode; they wait in a queue until the debugger has opened its pipe.
Private Sub SendDebugger(ByVal command As String)
    If toolMode <> "debug" Then Exit Sub
    Select Case LCase$(command)
    Case "continue", "next", "step", "finish", "run"
        debugPaused = False
        SyncCommands
    End Select
    debugQueue = debugQueue & command & vbLf
    FlushDebugger
End Sub

Private Sub FlushDebugger()
    Dim lineEnd As Long
    Do While Len(debugQueue) > 0
        lineEnd = InStr(debugQueue, vbLf)
        If Not SendEditorPipe(toolPipe, Left$(debugQueue, lineEnd - 1)) Then Exit Sub
        debugQueue = Mid$(debugQueue, lineEnd + 1)
    Loop
End Sub

' End: stops the running program, as VB6's End button does.
Private Sub EndProgram()
    If toolMode <> "run" And toolMode <> "debug" Then Exit Sub
    If toolStopping Then Exit Sub
    toolStopping = True
    StopEditorTool toolId
    EditorStatus "Ending " & FileTitle(runTarget) & "..."
End Sub

Private Sub mnuEnd_Click()
    EndProgram
End Sub

Private Sub mnuStepInto_Click()
    If debugPaused Then SendDebugger "step"
End Sub

Private Sub mnuStepOver_Click()
    If debugPaused Then SendDebugger "next"
End Sub

Private Sub mnuStepOut_Click()
    If debugPaused Then SendDebugger "finish"
End Sub

Private Sub mnuBreakpoint_Click()
    ToggleBreakpoint
End Sub

Private Sub mnuDebugEnd_Click()
    EndProgram
End Sub

Private Sub mnuClearBreakpoints_Click()
    If BreakpointCount() = 0 Then Exit Sub
    ForgetBreakpoints
    EditorStatus "Cleared all breakpoints."
    SendDebugger "delete"
    SyncCommands
    DrawMargin False
End Sub

' Run To Cursor: starts or continues the program up to the caret's line.
Private Sub mnuRunToCursor_Click()
    If Len(activePath) = 0 Or designing Then Exit Sub
    If toolMode = "debug" And Not debugPaused Then Exit Sub
    runToLine = FileTitle(activePath) & ":" & CStr(CaretLine())
    DebugProject
End Sub

Private Sub mnuShowNext_Click()
    If debugPaused Then ShowBreak
End Sub

Private Sub mnuLineNumbers_Click()
    lineNumbers = Not lineNumbers
    KeepEditorSetting "View", "LineNumbers", IIf(lineNumbers, "1", "0")
    SyncCommands
    ArrangeEditor
End Sub

' The line of the source caret, counted from 1.
Private Function CaretLine() As Long
    Dim before As String, at As Long
    before = Left$(txtSource.Text, txtSource.SelStart)
    CaretLine = 1
    at = InStr(before, vbLf)
    Do While at > 0
        CaretLine = CaretLine + 1
        at = InStr(at + 1, before, vbLf)
    Loop
End Function

' Toggle Breakpoint (F9) on the line of the caret.
Private Sub ToggleBreakpoint()
    If Len(activePath) = 0 Or designing Then
        EditorStatus "Open a source file to set a breakpoint."
        Exit Sub
    End If
    ToggleBreakpointAt CaretLine()
End Sub

Private Sub ToggleBreakpointAt(ByVal line As Long)
    Dim where As String, found As Long
    where = FileTitle(activePath) & ":" & CStr(line)
    found = FindBreakpoint(FileTitle(activePath), line)
    If found < 0 Then
        AddBreakpoint FileTitle(activePath), line
        sourceKnown = txtSource.Text
        EditorStatus "Breakpoint set at " & where & "."
        SendDebugger "break " & where
    Else
        RemoveBreakpoint found
        EditorStatus "Breakpoint cleared at " & where & "."
        SendDebugger "delete"
        SendBreakpoints
    End If
    SyncCommands
    DrawMargin False
End Sub

Private Sub SendBreakpoints()
    Dim i As Long
    For i = 0 To BreakpointCount() - 1
        SendDebugger "break " & BreakpointPlace(i)
    Next i
End Sub

' The source and, left of it, the margin with the line numbers.
Private Sub PlaceSource(ByVal x As Long, ByVal y As Long, _
                        ByVal width As Long, ByVal height As Long)
    Dim side As Long
    If lineNumbers And Not designing And Len(activePath) > 0 Then
        side = MarginWidth()
        If side > width \ 2 Then side = 0
    End If
    If side > 0 Then picMargin.Move x, y, side, height
    txtSource.Move x + side, y, width - side, height
    picMargin.Visible = side > 0
    tmrMargin.Enabled = side > 0
    If side > 0 Then DrawMargin True
End Sub

' Room for the marker and at least three digits, in twips.
Private Function MarginWidth() As Long
    Dim digits As Long
    digits = Len(CStr(SourceLineCount(txtSource.hwnd)))
    If digits < 3 Then digits = 3
    MarginWidth = (picMargin.TextWidth(String$(digits, "0")) + _
                   picMargin.TextHeight("0") + 8) * Screen.TwipsPerPixelX
End Function

' Draws the numbers of the lines in view, the breakpoints, and an arrow at
' the line where the program stands. The text box says where its lines are,
' so the margin follows scrolling, edits and the font. Unless `always`, it
' draws only when something changed.
Private Sub DrawMargin(ByVal always As Boolean)
    Dim first As Long, count As Long, top As Long, step As Long, bottom As Long
    Dim row As Long, y As Long, i As Long, state As String, name As String
    Dim current As Long, digit As String, r As Long, middle As Long
    If Not picMargin.Visible Then Exit Sub
    SourceView txtSource.hwnd, picMargin.hwnd, first, count, top, step, bottom
    If step <= 0 Then step = picMargin.TextHeight("0")
    If step <= 0 Then Exit Sub
    name = FileTitle(activePath)
    If debugPaused And LCase$(name) = LCase$(debugFile) Then current = debugLine
    state = name & "|" & first & "|" & count & "|" & top & "|" & step & "|" & _
            bottom & "|" & current
    For i = 0 To BreakpointCount() - 1
        state = state & "|" & BreakpointPlace(i)
    Next i
    If state = marginShown And Not always Then Exit Sub
    marginShown = state
    If Abs(picMargin.Width - MarginWidth()) >= Screen.TwipsPerPixelX Then
        ArrangeEditor
        Exit Sub
    End If
    picMargin.Cls
    row = first
    y = top
    r = step \ 3
    Do While row <= count And y < bottom
        digit = CStr(row)
        picMargin.CurrentX = picMargin.ScaleWidth - picMargin.TextWidth(digit) - 4
        picMargin.CurrentY = y
        picMargin.Print digit;
        middle = y + step \ 2
        If FindBreakpoint(name, row) >= 0 Then
            picMargin.FillStyle = 0
            picMargin.FillColor = &H2020C0
            picMargin.Circle (r + 4, middle), r + 1, &H2020C0
        End If
        If row = current Then DrawArrow 5, middle, r - 1
        row = row + 1
        y = y + step
    Loop
End Sub

' The yellow arrow of break mode, as in VB6's margin.
Private Sub DrawArrow(ByVal x As Long, ByVal middle As Long, ByVal r As Long)
    Dim i As Long, half As Long
    half = r \ 2
    If half < 1 Then half = 1
    picMargin.Line (x, middle - half)-(x + r, middle + half), &H40D0F0, BF
    For i = 0 To r
        picMargin.Line (x + r + i, middle - r + i)-(x + r + i, middle + r - i + 1), _
                       &H40D0F0
    Next i
End Sub

Private Sub tmrMargin_Timer()
    DrawMargin False
End Sub

Private Sub picMargin_MouseDown(Button As Integer, Shift As Integer, _
                                X As Single, Y As Single)
    Dim first As Long, count As Long, top As Long, step As Long, bottom As Long
    marginLine = 0
    If Button <> 1 Then Exit Sub
    SourceView txtSource.hwnd, picMargin.hwnd, first, count, top, step, bottom
    If step <= 0 Then step = picMargin.TextHeight("0")
    If Y < top Or step <= 0 Then Exit Sub
    marginLine = first + Int((Y - top) / step)
    If marginLine > count Then marginLine = 0
End Sub

Private Sub picMargin_DblClick()
    If marginLine > 0 Then ToggleBreakpointAt marginLine
End Sub

' ---- Shells: tabs of the console beside its output, one for each shell the
' user opens.

Private Sub PrepareShells()
    Dim i As Long, some As Boolean
    settingShells = True
    tabConsole.Tabs.Clear
    tabConsole.Tabs.Add , "output", "Output"
    settingShells = False
    some = ShellCount() > 0
    For i = 0 To ShellCount() - 1
        If i > 0 Then Load mnuShell(i)
        mnuShell(i).Caption = ShellName(i)
    Next i
    tabConsole.Visible = some
    cmdShellNew.Visible = some
    cmdShellClose.Visible = some
    mnuShells.Visible = some
    mnuShellClose.Visible = some
    mnuShellSeparator.Visible = some
    SyncShellCommands
End Sub

Private Sub SyncShellCommands()
    cmdShellClose.Enabled = frontShell >= 0
    mnuShellClose.Enabled = frontShell >= 0
End Sub

Private Sub mnuShell_Click(Index As Integer)
    OpenShell Index
End Sub

Private Sub cmdShellNew_Click()
    PopupMenu mnuShells
End Sub

Private Sub cmdShellClose_Click()
    If frontShell >= 0 Then CloseShell frontShell
End Sub

Private Sub mnuShellClose_Click()
    If frontShell >= 0 Then CloseShell frontShell
End Sub

Private Sub OpenShell(ByVal index As Long)
    Dim tool As String, folder As String, shell As WfcTerminal
    If index >= ShellCount() Then Exit Sub
    tool = ResolveCompiler(txtWfc.Text)
    If Len(tool) = 0 Then
        EditorStatus "Cannot find wfc.exe. Select it using Browse."
        Exit Sub
    End If
    folder = FolderOf(workspacePath)
    If Len(folder) = 0 Then folder = Environ$("USERPROFILE")
    Set shell = New WfcTerminal
    If Not shell.Start(tool, ShellName(index), ShellCommand(index), folder, 80, 12) Then
        EditorStatus "Could not start " & ShellName(index) & "."
        Exit Sub
    End If
    ReDim Preserve shells(0 To openShells)
    Set shells(openShells) = shell
    openShells = openShells + 1
    settingShells = True
    tabConsole.Tabs.Add , , ShellName(index)
    settingShells = False
    consoleDock.SetOpen True
    ShowShell openShells - 1
    tmrShells.Enabled = True
End Sub

' Brings a shell to the front, or the output (-1).
Private Sub ShowShell(ByVal index As Long)
    If frontShell >= 0 Then shells(frontShell).Detach
    frontShell = index
    picShell.Tag = ""
    settingShells = True
    Set tabConsole.SelectedItem = tabConsole.Tabs(index + 2)
    settingShells = False
    txtConsole.Visible = index < 0
    txtCommand.Visible = index < 0
    picShell.Visible = index >= 0
    vsbShell.Visible = index >= 0
    ArrangeEditor
    If index >= 0 Then
        shells(index).AttachTo picShell
        SyncShellScroll
        On Error Resume Next
        picShell.SetFocus
        On Error GoTo 0
    End If
    SyncShellCommands
End Sub

Private Sub CloseShell(ByVal index As Long)
    Dim i As Long, front As Long
    front = frontShell
    If front >= 0 Then shells(front).Detach
    frontShell = -1
    shells(index).Shutdown
    For i = index To openShells - 2
        Set shells(i) = shells(i + 1)
    Next i
    openShells = openShells - 1
    Set shells(openShells) = Nothing
    settingShells = True
    tabConsole.Tabs.Remove index + 2
    settingShells = False
    If front > index Or front >= openShells Then front = front - 1
    ShowShell front
    tmrShells.Enabled = openShells > 0
End Sub

Private Sub CloseAllShells()
    Dim i As Long
    tmrShells.Enabled = False
    frontShell = -1
    For i = 0 To openShells - 1
        shells(i).Shutdown
        Set shells(i) = Nothing
    Next i
    openShells = 0
End Sub

Private Sub tabConsole_Click()
    If settingShells Then Exit Sub
    If tabConsole.SelectedItem.Index - 2 <> frontShell Then
        ShowShell tabConsole.SelectedItem.Index - 2
    End If
End Sub

Private Sub tmrShells_Timer()
    Dim i As Long
    Do While i < openShells
        If shells(i).Poll() And i = frontShell Then
            SyncShellScroll
            ' (The tests wait for a prompt by this.)
            picShell.Tag = shells(i).BeforeCursor()
        End If
        If shells(i).Finished Then
            ' `exit` closes its tab.
            EditorStatus shells(i).Name & " ended."
            CloseShell i
        Else
            i = i + 1
        End If
    Loop
End Sub

Private Sub SyncShellScroll()
    Dim saved As Long
    If frontShell < 0 Then Exit Sub
    settingShells = True
    saved = shells(frontShell).SavedRows
    If vsbShell.Max <> saved Then vsbShell.Max = saved
    If vsbShell.Value <> saved - shells(frontShell).ScrolledBack Then
        vsbShell.Value = saved - shells(frontShell).ScrolledBack
    End If
    vsbShell.LargeChange = 10
    vsbShell.Enabled = saved > 0
    settingShells = False
End Sub

Private Sub vsbShell_Change()
    If settingShells Or frontShell < 0 Then Exit Sub
    shells(frontShell).ScrollBack vsbShell.Max - vsbShell.Value
End Sub

Private Sub vsbShell_Scroll()
    vsbShell_Change
End Sub

Private Sub picShell_GotFocus()
    If frontShell >= 0 Then shells(frontShell).SetFocus True
End Sub

Private Sub picShell_LostFocus()
    If frontShell >= 0 Then shells(frontShell).SetFocus False
End Sub

Private Sub picShell_KeyDown(KeyCode As Integer, Shift As Integer)
    If frontShell < 0 Then Exit Sub
    If shells(frontShell).KeyDown(KeyCode, Shift) Then
        KeyCode = 0
        SyncShellScroll
    End If
End Sub

Private Sub picShell_KeyPress(KeyAscii As Integer)
    If frontShell < 0 Then Exit Sub
    shells(frontShell).KeyPress KeyAscii
    KeyAscii = 0
    SyncShellScroll
End Sub

Private Sub picShell_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    On Error Resume Next
    picShell.SetFocus
    On Error GoTo 0
    If frontShell >= 0 Then shells(frontShell).MouseDown Button, CLng(X), CLng(Y)
End Sub

Private Sub picShell_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If frontShell >= 0 Then shells(frontShell).MouseMove Button, CLng(X), CLng(Y)
End Sub

Private Sub picShell_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If frontShell >= 0 Then shells(frontShell).MouseUp
End Sub

' ---- Watches: expressions whose values the debugger gives at each stop.

Private Sub OpenWatches(ByVal wanted As Boolean)
    watchDock.SetOpen wanted
    KeepEditorSetting "View", "Watches", IIf(wanted, "1", "0")
End Sub

Private Sub SyncWatchCommands()
    Dim chosen As Boolean
    chosen = Len(ChosenWatch()) > 0
    mnuEditWatch.Enabled = chosen
    cmdWatchEdit.Enabled = chosen
    cmdWatchRemove.Enabled = chosen
    cmdWatchAdd.Caption = IIf(Len(watchEditing) > 0, "Change", "Add")
End Sub

' The key of the watch selected in the list.
Private Function ChosenWatch() As String
    If lvwWatch.ListItems.Count = 0 Then Exit Function
    If lvwWatch.SelectedItem Is Nothing Then Exit Function
    ChosenWatch = lvwWatch.SelectedItem.Key
End Function

' What Add Watch and Quick Watch start with: the selected text, or the name
' at the caret with the objects before it (`Me.Total`).
Private Function ExpressionAtCaret() As String
    Dim text As String, first As Long, last As Long
    If designing Or Len(activePath) = 0 Then Exit Function
    text = Trim$(txtSource.SelText)
    If Len(text) > 0 Then
        If InStr(text, vbLf) = 0 Then ExpressionAtCaret = text
        Exit Function
    End If
    text = txtSource.Text
    first = txtSource.SelStart + 1
    last = first
    Do While first > 1
        If Not Mid$(text, first - 1, 1) Like "[A-Za-z0-9_.]" Then Exit Do
        first = first - 1
    Loop
    Do While last <= Len(text)
        If Not Mid$(text, last, 1) Like "[A-Za-z0-9_]" Then Exit Do
        last = last + 1
    Loop
    ExpressionAtCaret = Mid$(text, first, last - first)
End Function

Private Sub mnuAddWatch_Click()
    Dim expression As String
    expression = ExpressionAtCaret()
    OpenWatches True
    watchEditing = ""
    SyncWatchCommands
    txtWatch.Text = expression
    FocusWatchBox
End Sub

Private Sub mnuEditWatch_Click()
    If Len(ChosenWatch()) = 0 Then Exit Sub
    OpenWatches True
    watchEditing = ChosenWatch()
    txtWatch.Text = lvwWatch.ListItems(watchEditing).Text
    SyncWatchCommands
    FocusWatchBox
End Sub

Private Sub FocusWatchBox()
    On Error Resume Next
    txtWatch.SetFocus
    txtWatch.SelStart = 0
    txtWatch.SelLength = Len(txtWatch.Text)
End Sub

' Quick Watch: the value of the expression at the caret, in the console.
Private Sub mnuQuickWatch_Click()
    If Not debugPaused Then Exit Sub
    quickWatch = ExpressionAtCaret()
    If Len(quickWatch) = 0 Then
        EditorStatus "Select an expression or put the caret on a name."
    Else
        SendDebugger "evaluate quick " & quickWatch
    End If
End Sub

Private Sub cmdWatchAdd_Click()
    Dim expression As String, item As MSComctlLib.ListItem
    expression = Trim$(txtWatch.Text)
    If Len(expression) = 0 Then
        EditorStatus "Type an expression to watch."
        Exit Sub
    End If
    If Len(watchEditing) > 0 Then
        Set item = lvwWatch.ListItems(watchEditing)
        item.Text = expression
        watchEditing = ""
    Else
        watchSerial = watchSerial + 1
        Set item = lvwWatch.ListItems.Add(, "w" & CStr(watchSerial), expression)
    End If
    txtWatch.Text = ""
    ShowWatch item.Key, "", ""
    AskWatch item
    SyncWatchCommands
End Sub

Private Sub cmdWatchEdit_Click()
    mnuEditWatch_Click
End Sub

Private Sub cmdWatchRemove_Click()
    Dim key As String
    key = ChosenWatch()
    If Len(key) = 0 Then Exit Sub
    lvwWatch.ListItems.Remove key
    If key = watchEditing Then
        watchEditing = ""
        txtWatch.Text = ""
    End If
    SyncWatchCommands
    ShowWholeWatch
End Sub

Private Sub txtWatch_KeyPress(KeyAscii As Integer)
    If KeyAscii = 13 Then
        KeyAscii = 0
        cmdWatchAdd_Click
    ElseIf KeyAscii = 27 Then
        KeyAscii = 0
        watchEditing = ""
        txtWatch.Text = ""
        SyncWatchCommands
    End If
End Sub

Private Sub lvwWatch_DblClick()
    mnuEditWatch_Click
End Sub

Private Sub lvwWatch_ItemClick(ByVal Item As MSComctlLib.ListItem)
    SyncWatchCommands
    ShowWholeWatch
End Sub

' The tooltip has the selected watch in full: a value may be wider than its
' column.
Private Sub ShowWholeWatch()
    Dim text As String, item As MSComctlLib.ListItem
    If Len(ChosenWatch()) > 0 Then
        Set item = lvwWatch.SelectedItem
        text = item.Text & " = " & item.SubItems(1)
        If Len(item.SubItems(2)) > 0 Then text = text & " (" & item.SubItems(2) & ")"
    End If
    If lvwWatch.ToolTipText <> text Then lvwWatch.ToolTipText = text
End Sub

Private Sub lvwWatch_KeyDown(KeyCode As Integer, Shift As Integer)
    If KeyCode = 46 Then cmdWatchRemove_Click
End Sub

' Outside break mode there is nothing to evaluate in: VB6 says so too.
Private Sub AskWatch(ByVal item As MSComctlLib.ListItem)
    If debugPaused Then
        SendDebugger "evaluate " & item.Key & " " & item.Text
    ElseIf toolMode <> "debug" Then
        ShowWatch item.Key, "<Out of context>", "Empty"
    End If
End Sub

Private Sub AskWatches()
    Dim i As Long
    For i = 1 To lvwWatch.ListItems.Count
        AskWatch lvwWatch.ListItems(i)
    Next i
End Sub

Private Sub ShowWatch(ByVal key As String, ByVal value As String, ByVal kind As String)
    Dim i As Long, item As MSComctlLib.ListItem
    For i = 1 To lvwWatch.ListItems.Count
        If lvwWatch.ListItems(i).Key = key Then
            Set item = lvwWatch.ListItems(i)
            item.SubItems(1) = value
            item.SubItems(2) = kind
            item.ForeColor = IIf(kind = "Error", &HC0&, &H80000008)
            ShowWholeWatch
            Exit Sub
        End If
    Next i
End Sub

' An answer to `evaluate`: the watch's key, "=" and the type and value, or
' "!" and why the expression has no value.
Private Function TakeReply(ByVal text As String) As Boolean
    Dim parts() As String, value As String
    parts = Split(text, vbTab, 4)
    If UBound(parts) < 2 Then Exit Function
    If parts(1) = "=" And UBound(parts) = 3 Then
        If parts(0) = "quick" Then
            EditorStatus quickWatch & " = " & parts(3) & " (" & parts(2) & ")"
        Else
            ShowWatch parts(0), parts(3), parts(2)
        End If
    ElseIf parts(1) = "!" Then
        value = Mid$(text, Len(parts(0)) + 4)
        If parts(0) = "quick" Then
            EditorStatus quickWatch & ": " & value
        Else
            ShowWatch parts(0), "<" & value & ">", "Error"
        End If
    Else
        Exit Function
    End If
    TakeReply = True
End Function

' The debugger's output without its answers to `evaluate`, which begin with
' the character 30 and may come in pieces.
Private Function WithoutReplies(ByVal output As String) As String
    Dim at As Long, lineEnd As Long, text As String
    output = heldReply & output
    heldReply = ""
    at = InStr(output, Chr$(30))
    Do While at > 0
        WithoutReplies = WithoutReplies & Left$(output, at - 1)
        output = Mid$(output, at)
        lineEnd = InStr(output, vbLf)
        If lineEnd = 0 Then
            heldReply = output
            Exit Function
        End If
        text = Replace(Mid$(output, 2, lineEnd - 2), vbCr, "")
        If Not TakeReply(text) Then
            WithoutReplies = WithoutReplies & Left$(output, lineEnd)
        End If
        output = Mid$(output, lineEnd + 1)
        at = InStr(output, Chr$(30))
    Loop
    WithoutReplies = WithoutReplies & output
End Function

' A command typed in the console's command line goes to the debugger.
Private Sub txtCommand_KeyPress(KeyAscii As Integer)
    Dim command As String
    If KeyAscii <> 13 Then Exit Sub
    KeyAscii = 0
    command = Trim$(txtCommand.Text)
    txtCommand.Text = ""
    If Len(command) = 0 Then Exit Sub
    If toolMode <> "debug" Then
        EditorStatus "Start the program with Debug to use debugger commands."
        Exit Sub
    End If
    editorConsole.WriteLine "> " & command
    SendDebugger command
End Sub

' Reads the debugger's output a line at a time: a stop prints the line it
' stopped at ("12<tab>source"), after a "Name () at File.bas:12" header when
' the procedure changed, and then waits for a command.
Private Sub WatchDebugger(ByVal output As String)
    Dim lineEnd As Long, text As String, at As Long, number As String
    If toolMode <> "debug" Then Exit Sub
    debugTail = debugTail & Replace(output, vbCr, "")
    lineEnd = InStr(debugTail, vbLf)
    Do While lineEnd > 0
        text = Left$(debugTail, lineEnd - 1)
        debugTail = Mid$(debugTail, lineEnd + 1)
        at = InStr(text, " () at ")
        If at > 0 And Left$(text, 1) <> "#" Then
            number = Mid$(text, at + 7)
            at = InStrRev(number, ":")
            If at > 0 Then debugFile = Left$(number, at - 1)
        End If
        If Left$(text, 8) = """finish""" Then
            ' Step Out of the outermost procedure: VB6 runs on.
            debugQueue = debugQueue & "continue" & vbLf
        End If
        at = InStr(text, vbTab)
        If at > 1 Then
            number = Left$(text, at - 1)
            If IsNumeric(number) And InStr(number, " ") = 0 Then
                debugLine = CLng(number)
                debugPaused = True
            End If
        End If
        lineEnd = InStr(debugTail, vbLf)
    Loop
End Sub

' Break mode: the status bar names the line, and the source shows it
' selected when that file is open.
Private Sub ShowBreak()
    Dim i As Long, start As Long
    EditorStatus "Paused at " & debugFile & ":" & CStr(debugLine) & "."
    If Len(activePath) = 0 Or designing Then Exit Sub
    If LCase$(FileTitle(activePath)) <> LCase$(debugFile) Then Exit Sub
    start = 1
    For i = 2 To debugLine
        start = InStr(start, txtSource.Text, vbLf)
        If start = 0 Then Exit Sub
        start = start + 1
    Next i
    i = InStr(start, txtSource.Text, vbCr)
    If i = 0 Then i = Len(txtSource.Text) + 1
    txtSource.SelStart = start - 1
    txtSource.SelLength = i - start
End Sub

Private Sub tmrBuild_Timer()
    Dim output As String, state As Long, finished As Boolean, wasPaused As Boolean
    Dim mode As String, log As String
    If toolMode = "debug" Then FlushDebugger
    finished = EditorToolFinished(toolProcess, state)
    output = EditorLogChunk(toolLog, toolOffset)
    If toolMode = "debug" Then
        output = WithoutReplies(output)
        If finished Then output = output & heldReply
    End If
    If Len(output) > 0 Then
        editorConsole.Append output
        If InStr(output, "wfc: warning:") > 0 Then buildWarned = True
        wasPaused = debugPaused
        WatchDebugger output
        If debugPaused And Not wasPaused And Not finished Then
            SyncCommands
            ShowBreak
            AskWatches
        End If
    End If
    If Not finished Then Exit Sub
    mode = toolMode: log = toolLog
    CloseEditorHandle toolProcess
    CloseEditorHandle toolPipe
    toolProcess = 0: toolPipe = 0: toolId = 0
    toolMode = "": toolLog = ""
    debugPaused = False
    tmrBuild.Enabled = False
    SyncCommands
    DrawMargin False
    AskWatches
    If mode = "build" Then
        If state = 0 And FileExists(buildOutput) And buildWarned Then
            EditorStatus "Built " & buildOutput & " with warnings: see above."
        ElseIf state = 0 And FileExists(buildOutput) Then
            EditorStatus "Build succeeded: " & buildOutput
        Else
            EditorStatus "Build failed (exit " & CStr(state) & ")."
        End If
    ElseIf toolStopping Then
        EditorStatus "Ended " & FileTitle(runTarget) & "."
    ElseIf state = 0 Then
        EditorStatus FileTitle(runTarget) & " ended."
    Else
        EditorStatus FileTitle(runTarget) & " ended with exit code " & CStr(state) & "."
    End If
    toolStopping = False
    On Error Resume Next
    If FileExists(log) Then Kill log
End Sub
