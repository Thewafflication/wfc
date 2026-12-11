VERSION 5.00
Begin VB.Form Form1
   Caption         =   "FocusHost"
   ClientHeight    =   4000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   ScaleHeight     =   4000
   ScaleWidth      =   6000
   Begin VB.Timer Timer1
      Interval        =   200
      Left            =   5000
      Top             =   3500
   End
   Begin VB.TextBox Text1
      Height          =   300
      Left            =   100
      TabIndex        =   0
      Top             =   3000
      Width           =   1200
   End
   Begin Project1.Plain Pl
      Height          =   900
      Left            =   100
      TabIndex        =   1
      Top             =   100
      Width           =   1800
      _ExtentX        =   3175
      _ExtentY        =   1588
   End
   Begin Project1.Lab La
      Height          =   900
      Left            =   2000
      TabIndex        =   4
      Top             =   100
      Width           =   1800
      _ExtentX        =   3175
      _ExtentY        =   1588
   End
   Begin Project1.Two Tw
      Height          =   900
      Left            =   100
      TabIndex        =   2
      Top             =   1200
      Width           =   1800
      _ExtentX        =   3175
      _ExtentY        =   1588
   End
   Begin VB.CommandButton Command1
      Caption         =   "Go"
      Height          =   400
      Left            =   1500
      TabIndex        =   3
      Top             =   3000
      Width           =   900
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private StepNo As Long
Private Sub Form_Activate()
    Ev "Form1 Activate"
End Sub
Private Sub Form_Deactivate()
    Ev "Form1 Deactivate"
End Sub
Private Sub Command1_Click()
    Ev "Command1 click"
End Sub
Private Sub Command1_GotFocus()
    Ev "Command1 got"
End Sub
Private Sub Command1_LostFocus()
    Ev "Command1 lost"
End Sub
Private Sub Text1_GotFocus()
    Ev "Text1 got"
End Sub
Private Sub Text1_LostFocus()
    Ev "Text1 lost"
End Sub
Private Sub Text1_Validate(Cancel As Boolean)
    Ev "Text1 validate"
End Sub
Private Sub Pl_GotFocus()
    Ev "Pl host got"
End Sub
Private Sub Pl_LostFocus()
    Ev "Pl host lost"
End Sub
Private Sub Pl_Validate(Cancel As Boolean)
    Ev "Pl host validate"
End Sub
Private Sub Tw_GotFocus()
    Ev "Tw host got"
End Sub
Private Sub Tw_LostFocus()
    Ev "Tw host lost"
End Sub
Private Sub Tw_Validate(Cancel As Boolean)
    Ev "Tw host validate"
End Sub
Private Sub Timer1_Timer()
    On Error GoTo failed
    StepNo = StepNo + 1
    Select Case StepNo
    Case 1
        Ev "# Pl.SetFocus"
        Pl.SetFocus
    Case 2
        Ev "# Ev"
        Ev "active " & Me.ActiveControl.Name
    Case 3
        Ev "# Tw.SetFocus"
        Tw.SetFocus
    Case 4
        Ev "# Ev"
        Ev "active " & Me.ActiveControl.Name & " " & Tw.Act
    Case 5
        Ev "# Tw.GoB"
        Tw.GoB
    Case 6
        Ev "# Text1.SetFocus"
        Text1.SetFocus
    Case 7
        Ev "# Ev"
        Ev "act " & Tw.Act
    Case 8
        Ev "# Tw.SetFocus"
        Tw.SetFocus
    Case 9
        Ev "# Text1.SetFocus"
        Text1.SetFocus
    Case 10
        Ev "# Tw.GoB"
        Tw.GoB
    Case 11
        Ev "# Pl.SetFocus"
        Pl.SetFocus
    Case 12
        Ev "# Text1.SetFocus"
        Text1.SetFocus
    Case 13
        Ev "# Form2.Show"
        Form2.Show
    Case 14
        Ev "# Unload Form2"
        Unload Form2
    Case 15
        Ev "# Tw.SetFocus"
        Tw.SetFocus
    Case 16
        Ev "# Form2.Show"
        Form2.Show
    Case 17
        Ev "# Unload Form2"
        Unload Form2
    Case 18
        Ev "# Text1.SetFocus"
        Text1.SetFocus
    Case 19
        Ev "# key {TAB}"
        SendKeys "{TAB}"
    Case 20
        Ev "# key {TAB}"
        SendKeys "{TAB}"
    Case 21
        Ev "# key {TAB}"
        SendKeys "{TAB}"
    Case 22
        Ev "# key {TAB}"
        SendKeys "{TAB}"
    Case 23
        Ev "# key +{TAB}"
        SendKeys "+{TAB}"
    Case 24
        Ev "# key +{TAB}"
        SendKeys "+{TAB}"
    Case 25
        Ev "# key +{TAB}"
        SendKeys "+{TAB}"
    Case 26
        Ev "# key +{TAB}"
        SendKeys "+{TAB}"
    Case 27
        Ev "# key %k"
        SendKeys "%k"
    Case 28
        Ev "# key %t"
        SendKeys "%t"
    Case 29
        Ev "# key %t"
        SendKeys "%t"
    Case 30
        Ev "# key %l"
        SendKeys "%l"
    Case 31
        Ev "# key %k"
        SendKeys "%k"
    Case 32
        Ev "# key %l"
        SendKeys "%l"
    Case 33
        Ev "# Text1.SetFocus"
        Text1.SetFocus
        Tw.Default = True
    Case 34
        Ev "# key {ENTER}"
        SendKeys "{ENTER}"
    Case 35
        Ev "# Pl.SetFocus"
        Pl.SetFocus
    Case 36
        Ev "# key {ENTER}"
        SendKeys "{ENTER}"
    Case 37
        Ev "# Tw.Cancel = True"
        Tw.Cancel = True
    Case 38
        Ev "# key {ESC}"
        SendKeys "{ESC}"
    Case 39
        Ev "# Tw.SetFocus"
        Tw.SetFocus
    Case 40
        Ev "# key {ENTER}"
        SendKeys "{ENTER}"
    Case 41
        Ev "# key {ESC}"
        SendKeys "{ESC}"
    Case 42
        Ev "# Command1.SetFocus"
        Command1.SetFocus
    Case 43
        Ev "# key {ENTER}"
        SendKeys "{ENTER}"
    Case 44
        Ev "# Tw.Default = False"
        Tw.Default = False
    Case 45
        Ev "# Tw.SetFocus"
        Tw.SetFocus
    Case 46
        Ev "# key {ENTER}"
        SendKeys "{ENTER}"
    Case 47
        Ev "# Text1.SetFocus"
        Text1.SetFocus
    Case 48
        Ev "# key +{TAB}"
        SendKeys "+{TAB}"
    Case 49
        Ev "# key +{TAB}"
        SendKeys "+{TAB}"
    Case 50
        Ev "# key +{TAB}"
        SendKeys "+{TAB}"
    Case 51
        Ev "# Text1.SetFocus"
        Text1.SetFocus
    Case 52
        Ev "# Pl.TabStop = False"
        Pl.TabStop = False
    Case 53
        Ev "# key {TAB}"
        SendKeys "{TAB}"
    Case 54
        Ev "# key {TAB}"
        SendKeys "{TAB}"
    Case 55
        Ev "# Text1.SetFocus"
        Text1.SetFocus
    Case Else
        Ev "# end"
        Timer1.Enabled = False
        Unload Me
    End Select
    Exit Sub
failed:
    Ev "error " & Err.Number
End Sub
