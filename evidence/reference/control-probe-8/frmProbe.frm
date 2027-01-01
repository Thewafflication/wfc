VERSION 5.00
Begin VB.Form frmProbe 
   Caption         =   "Control probe 8"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6000
   Begin VB.TextBox txtA 
      Height          =   360
      Left            =   300
      TabIndex        =   0
      Text            =   "A"
      Top             =   300
      Width           =   1200
   End
   Begin VB.Label lblB 
      Caption         =   "B"
      Height          =   360
      Left            =   300
      TabIndex        =   1
      Top             =   900
      Width           =   1200
   End
   Begin VB.HScrollBar hsbC 
      Height          =   255
      Left            =   300
      Max             =   100
      TabIndex        =   2
      Top             =   1500
      Width           =   1200
   End
   Begin VB.CheckBox chkD 
      Caption         =   "D"
      Height          =   360
      Left            =   300
      TabIndex        =   3
      Top             =   2100
      Width           =   1200
   End
End
Attribute VB_Name = "frmProbe"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' The arrows and the buddy of UpDown, and the callback fields of DTPicker.
' The controls are made with Controls.Add, so the project references no OCX.
' The arrows and the keys are worked with window messages.
' The command line may name one group; without one, every group runs.

Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function GetClientRect Lib "user32" (ByVal hWnd As Long, R As RECT) As Long
Private Declare Function GetFocus Lib "user32" () As Long
Private Declare Function GetKeyboardState Lib "user32" (KeyState As Byte) As Long
Private Declare Function GetWindow Lib "user32" (ByVal hWnd As Long, ByVal Cmd As Long) As Long
Private Declare Function PostMessageA Lib "user32" (ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SendMessageA Lib "user32" (ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SetKeyboardState Lib "user32" (KeyState As Byte) As Long

Private WithEvents Ud As VBControlExtender
Private WithEvents Dp As VBControlExtender
Private mGroup As String
Private mEvents As String
Private mCount As Long
Private mAnswer As String
Private mSize As Long
Private mStep As Long
Private mLoud As Boolean
Private mHeld As Boolean
Private mLines As String
Private mLost As Boolean

Private Sub Form_Load()
    Me.Show
    DoEvents
    RunGroup "arrows"
    RunGroup "steps"
    RunGroup "wrap"
    RunGroup "reversed"
    RunGroup "code"
    RunGroup "buddy"
    RunGroup "typing"
    RunGroup "auto"
    RunGroup "property"
    RunGroup "place"
    RunGroup "refuse"
    RunGroup "fields"
    RunGroup "keys"
    RunGroup "dates"
    Unload Me
End Sub

Private Sub RunGroup(ByVal Name As String)
    If Len(Command$) > 0 And Command$ <> Name Then Exit Sub
    mGroup = Name
    txtA.Text = "A"
    lblB.Caption = "B"
    hsbC.Value = 0
    chkD.Value = 0
    Select Case Name
        Case "arrows": Arrows
        Case "steps": Steps
        Case "wrap": Wraps
        Case "reversed": Reversed
        Case "code": ByCode
        Case "buddy": Buddies
        Case "typing": Typing
        Case "auto": Autos
        Case "property": Properties
        Case "place": Places
        Case "refuse": Refusals
        Case "fields": Fields
        Case "keys": FieldKeys
        Case "dates": Dates
    End Select
    Drop
End Sub

Private Sub Rec(ByVal Label As String, ByVal Answer As String)
    Dim F As Integer
    If mHeld Then
        mLines = mLines & mGroup & " | " & Label & " = " & Answer & vbCrLf
        Exit Sub
    End If
    F = FreeFile
    Open App.Path & "\control-probe.txt" For Append As #F
    Print #F, mGroup & " | " & Label & " = " & Answer
    Close #F
End Sub

Private Sub NewUpDown()
    Drop
    txtA.Move 300, 300, 1200, 360
    lblB.Move 300, 900, 1200, 360
    hsbC.Move 300, 1500, 1200, 255
    chkD.Move 300, 2100, 1200, 360
    On Error Resume Next
    Licenses.Add "MSComCtl2.UpDown.2"
    Err.Clear
    Set Ud = Me.Controls.Add("MSComCtl2.UpDown.2", "udOne")
    If Err.Number <> 0 Then Rec "make UpDown", "err" & Err.Number
    Ud.Move 3000, 300, 300, 600
    Ud.Visible = True
    DoEvents
    mEvents = ""
End Sub

Private Sub NewPicker()
    Drop
    On Error Resume Next
    Licenses.Add "MSComCtl2.DTPicker.2"
    Err.Clear
    Set Dp = Me.Controls.Add("MSComCtl2.DTPicker.2", "dpOne")
    If Err.Number <> 0 Then Rec "make DTPicker", "err" & Err.Number
    Dp.Move 2400, 2700, 3000, 360
    Dp.Visible = True
    Dp.object.Value = DateSerial(2026, 3, 14)
    DoEvents
    mEvents = ""
End Sub

Private Sub Drop()
    On Error Resume Next
    Set Ud = Nothing
    Set Dp = Nothing
    Me.Controls.Remove "udOne"
    Me.Controls.Remove "dpOne"
    DoEvents
End Sub

' The events since the last call.
Private Function Took() As String
    Took = "[" & mEvents & "]"
    mEvents = ""
End Function

Private Function Ev(ByVal E As Long) As String
    If E = 0 Then Ev = "ok" Else Ev = "err" & E
End Function

Private Sub Ud_ObjectEvent(Info As EventInfo)
    Dim V As String
    On Error Resume Next
    If Left$(Info.Name, 5) = "Mouse" Then Exit Sub
    V = CStr(Ud.object.Value)
    mEvents = mEvents & Info.Name & " " & V & " txt=" & txtA.Text & ";"
End Sub

Private Sub txtA_Change()
    If mLoud Then mEvents = mEvents & "text " & txtA.Text & ";"
End Sub

Private Sub hsbC_Change()
    If mLoud Then mEvents = mEvents & "scroll " & hsbC.Value & ";"
End Sub

' The window that holds the arrows: the control's own or its only child.
Private Function Inner(ByVal H As Long) As Long
    Dim C As Long
    C = GetWindow(H, 5)
    If C <> 0 Then Inner = C Else Inner = H
End Function

' Part 0 is the up (or right) arrow, 1 the down (or left) arrow.
Private Sub ClickArrow(ByVal Part As Long, Optional ByVal Both As Boolean = True)
    Dim R As RECT
    Dim H As Long
    Dim X As Long
    Dim Y As Long
    H = Inner(Ud.object.hWnd)
    GetClientRect H, R
    If Ud.object.Orientation = 1 Then
        Y = R.Bottom \ 2
        X = IIf(Part = 0, R.Right - R.Right \ 4, R.Right \ 4)
    Else
        X = R.Right \ 2
        Y = IIf(Part = 0, R.Bottom \ 4, R.Bottom - R.Bottom \ 4)
    End If
    SendMessageA H, &H201, 1, Y * &H10000 + X
    If Not Both Then Exit Sub
    SendMessageA H, &H202, 0, Y * &H10000 + X
    DoEvents
End Sub

Private Sub RecClick(ByVal Label As String, ByVal Part As Long)
    ClickArrow Part
    Rec Label, "value " & Ud.object.Value & " " & Took
End Sub

Private Sub Arrows()
    NewUpDown
    Ud.object.Value = 5
    Took
    RecClick "up from 5", 0
    RecClick "down from 6", 1
    Ud.object.Increment = 3
    RecClick "up by 3", 0
    RecClick "up by 3 past the end", 0
    RecClick "up at the end", 0
    Ud.object.Value = 1
    Took
    RecClick "down by 3 past the start", 1
    RecClick "down at the start", 1
    Ud.object.Increment = 0
    RecClick "up by 0", 0
    Ud.object.Increment = 1
    Ud.object.Enabled = False
    RecClick "up while disabled", 0
    Ud.object.Enabled = True
    RecClick "up when enabled again", 0
    Ud.object.Max = 0
    Took
    RecClick "up with Min and Max 0", 0
    Ud.object.Max = 10
    Ud.object.Value = 2
    Took
    ClickArrow 0, False
    DoEvents
    Rec "up arrow held down", "value " & Ud.object.Value & " " & Took
    SendMessageA Inner(Ud.object.hWnd), &H202, 0, 0
    DoEvents
    Rec "and let go", "value " & Ud.object.Value & " " & Took
End Sub

' Steps from Values that are no multiple of Increment.
Private Sub RecSteps(ByVal Low As Long, ByVal High As Long, ByVal By As Long, ByVal First As Long, ByVal Last As Long)
    Dim V As Long
    Dim U As String
    Dim D As String
    NewUpDown
    Ud.object.Min = Low
    Ud.object.Max = High
    Ud.object.Increment = By
    For V = First To Last
        Ud.object.Value = V
        ClickArrow 0
        U = U & " " & Ud.object.Value
        Ud.object.Value = V
        ClickArrow 1
        D = D & " " & Ud.object.Value
    Next V
    Rec Low & " to " & High & " by " & By & " from " & First & " to " & Last, "up" & U & " down" & D
End Sub

Private Sub Steps()
    RecSteps 0, 100, 3, 4, 10
    RecSteps 0, 100, 5, 10, 20
    RecSteps 1, 100, 5, 10, 20
    RecSteps 2, 99, 10, 2, 12
    RecSteps -50, 50, 5, -12, 2
    RecSteps 100, 0, 5, 10, 16
    RecSteps 0, 12, 5, 8, 12
End Sub

Private Sub Wraps()
    NewUpDown
    Ud.object.Wrap = True
    Ud.object.Value = 10
    Took
    RecClick "up at the end", 0
    RecClick "down at the start", 1
    Ud.object.Increment = 4
    Ud.object.Value = 8
    Took
    RecClick "up by 4 from 8", 0
    Ud.object.Value = 2
    Took
    RecClick "down by 4 from 2", 1
End Sub

Private Sub Reversed()
    NewUpDown
    On Error Resume Next
    Ud.object.Min = 10
    Rec "Min 10", Ev(Err.Number) & " " & Ud.object.Value & " " & Took
    Err.Clear
    Ud.object.Max = 0
    Rec "Max 0", Ev(Err.Number) & " " & Ud.object.Value & " " & Took
    Err.Clear
    Ud.object.Value = 5
    Rec "Value 5", Ev(Err.Number) & " " & Ud.object.Value & " " & Took
    RecClick "up from 5", 0
    RecClick "down from there", 1
    Ud.object.Value = 10
    Took
    RecClick "down at 10", 1
    Ud.object.Value = 0
    Took
    RecClick "up at 0", 0
End Sub

Private Sub ByCode()
    NewUpDown
    On Error Resume Next
    Ud.object.Value = 4
    Rec "Value 4", Ev(Err.Number) & " " & Took
    Ud.object.Value = 4
    Rec "Value 4 again", Ev(Err.Number) & " " & Took
    Ud.object.Value = 99
    Rec "Value 99", Ev(Err.Number) & " " & Ud.object.Value & " " & Took
    Err.Clear
    Ud.object.Max = 3
    Rec "Max 3 below Value", Ev(Err.Number) & " " & Ud.object.Value & " " & Took
    Ud.object.Min = 3
    Ud.object.Max = 9
    Ud.object.Min = 5
    Rec "Min 5 above Value", Ev(Err.Number) & " " & Ud.object.Value & " " & Took
End Sub

Private Sub RecSync(ByVal Label As String)
    Rec Label, "value " & Ud.object.Value & " txt " & txtA.Text & " lbl " & lblB.Caption & _
        " hsb " & hsbC.Value & " chk " & chkD.Value & " " & Took
End Sub

Private Sub Buddies()
    Dim E As Long
    NewUpDown
    mLoud = True
    On Error Resume Next
    Ud.object.Value = 3
    Took
    Ud.object.BuddyControl = txtA
    Rec "BuddyControl txtA", Ev(Err.Number) & " " & "'" & CStr(Ud.object.BuddyControl) & "'"
    Err.Clear
    Rec "BuddyProperty after it", TypeName(Ud.object.BuddyProperty) & " " & CStr(Ud.object.BuddyProperty)
    Rec "SyncBuddy after it", CStr(Ud.object.SyncBuddy)
    Err.Clear
    RecSync "before SyncBuddy"
    Ud.object.SyncBuddy = True
    E = Err.Number: Err.Clear
    Rec "SyncBuddy True", Ev(E)
    Rec "BuddyProperty then", TypeName(Ud.object.BuddyProperty) & " " & CStr(Ud.object.BuddyProperty)
    Err.Clear
    RecSync "after SyncBuddy"
    Ud.object.BuddyProperty = "Text"
    E = Err.Number: Err.Clear
    Rec "BuddyProperty Text", Ev(E) & " " & CStr(Ud.object.BuddyProperty)
    RecSync "after BuddyProperty"
    Ud.object.Value = 4
    RecSync "Value 4"
    ClickArrow 0
    RecSync "up"
    ClickArrow 1
    RecSync "down"
    Ud.object.Value = 10
    Took
    ClickArrow 0
    RecSync "up at the end"
    Ud.object.Max = 6
    RecSync "Max 6"
    Ud.object.SyncBuddy = False
    Ud.object.Value = 2
    RecSync "not synchronized"
    Ud.object.SyncBuddy = True
    RecSync "synchronized again"
    Ud.object.BuddyControl = hsbC
    E = Err.Number: Err.Clear
    Rec "BuddyControl hsbC", Ev(E) & " " & "'" & CStr(Ud.object.BuddyControl) & "'" & " " & CStr(Ud.object.BuddyProperty)
    Err.Clear
    RecSync "after hsbC"
    Ud.object.BuddyProperty = "Value"
    E = Err.Number: Err.Clear
    Rec "BuddyProperty Value", Ev(E)
    ClickArrow 0
    RecSync "up with hsbC"
    mLoud = False
End Sub

Private Sub RecTyped(ByVal Text As String)
    txtA.Text = Text
    DoEvents
    Rec "typed '" & Text & "'", "before reading " & Took
    Rec "typed '" & Text & "' read", Ud.object.Value & " txt " & txtA.Text & " " & Took
    ClickArrow 0
    Rec "typed '" & Text & "' then up", Ud.object.Value & " txt " & txtA.Text & " " & Took
End Sub

Private Sub Typing()
    NewUpDown
    On Error Resume Next
    Ud.object.BuddyControl = txtA
    Ud.object.BuddyProperty = "Text"
    Ud.object.SyncBuddy = True
    Ud.object.Value = 3
    Took
    RecTyped "7"
    RecTyped "99"
    RecTyped "-5"
    RecTyped "abc"
    RecTyped ""
    RecTyped "4x"
    RecTyped " 5 "
    RecTyped "6.5"
    RecTyped "7.5"
    Ud.object.Min = 2
    Ud.object.Value = 6
    Took
    RecTyped "abc"
    Ud.object.Value = 6
    Took
    RecTyped ""
    Ud.object.Min = -20
    Ud.object.Value = 6
    Took
    RecTyped "abc"
    RecTyped "-5"
    RecTyped "1e1"
    RecTyped "&H3"
    RecTyped "1,000"
    txtA.Text = "8"
    ClickArrow 1
    Rec "typed 8, then down", Ud.object.Value & " txt " & txtA.Text & " " & Took
    txtA.Text = "8"
    Ud.object.Value = 2
    Rec "typed 8, then Value 2", Ud.object.Value & " txt " & txtA.Text & " " & Took
    hsbC.Value = 60
    Ud.object.BuddyControl = hsbC
    Ud.object.BuddyProperty = "Value"
    hsbC.Value = 7
    DoEvents
    Rec "scrolled to 7", Ud.object.Value & " " & Took
    hsbC.Value = 60
    Rec "scrolled to 60", Ud.object.Value & " hsb " & hsbC.Value & " " & Took
    ClickArrow 1
    Rec "scrolled to 60, then down", Ud.object.Value & " hsb " & hsbC.Value & " " & Took
End Sub

Private Sub RecAuto(ByVal Label As String)
    Dim E As Long
    Dim P As Long
    On Error Resume Next
    Ud.object.AutoBuddy = True
    E = Err.Number: Err.Clear
    DoEvents
    Rec Label, Ev(E) & " auto " & CStr(Ud.object.AutoBuddy) & " buddy '" & CStr(Ud.object.BuddyControl) & _
        "' prop '" & CStr(Ud.object.BuddyProperty) & "' at " & Place(Ud) & " tab " & Ud.TabIndex
    Err.Clear
    Ud.object.SyncBuddy = True
    E = Err.Number: Err.Clear
    Ud.object.Value = 1
    Rec Label & ", synchronized", Ev(E) & " txt " & txtA.Text & " lbl " & lblB.Caption & " hsb " & hsbC.Value & " chk " & chkD.Value
    txtA.Text = "A": lblB.Caption = "B": hsbC.Value = 0: chkD.Value = 0
    Err.Clear
End Sub

Private Sub Autos()
    NewUpDown
    On Error Resume Next
    Rec "TabIndex", CStr(Ud.TabIndex)
    RecAuto "last in the tab order"
    NewUpDown
    Ud.TabIndex = 3
    RecAuto "after the scroll bar"
    NewUpDown
    Ud.TabIndex = 2
    RecAuto "after the label"
    NewUpDown
    Ud.TabIndex = 1
    RecAuto "after the text box"
    NewUpDown
    Ud.TabIndex = 0
    RecAuto "first in the tab order"
    Ud.TabIndex = 4
    RecAuto "moved, set again"
    Ud.object.AutoBuddy = False
    Rec "AutoBuddy False", Ev(Err.Number) & " " & "'" & CStr(Ud.object.BuddyControl) & "'"
    Err.Clear
    RecAuto "off and on"
    Set Ud.object.BuddyControl = txtA
    Rec "Set BuddyControl", Ev(Err.Number) & " auto " & CStr(Ud.object.AutoBuddy) & " '" & CStr(Ud.object.BuddyControl) & "' at " & Place(Ud)
End Sub

Private Sub RecProperty(ByVal B As Object, ByVal Name As Variant)
    Dim E As Long
    Dim P As String
    On Error Resume Next
    NewUpDown
    Ud.object.BuddyControl = B
    Ud.object.Value = 1
    Err.Clear
    Ud.object.BuddyProperty = Name
    E = Err.Number: Err.Clear
    P = CStr(Ud.object.BuddyProperty)
    Err.Clear
    Ud.object.SyncBuddy = True
    P = P & " sync " & Ev(Err.Number) & " " & CStr(Ud.object.SyncBuddy)
    Err.Clear
    Ud.object.Value = 2
    P = P & " put " & Ev(Err.Number)
    Err.Clear
    Rec B.Name & " " & TypeName(Name) & " " & CStr(Name), Ev(E) & " is " & P & " value " & Ud.object.Value & _
        " txt " & txtA.Text & " lbl " & lblB.Caption & " hsb " & hsbC.Value & " max " & hsbC.Max & " chk " & chkD.Value
    txtA.Text = "A": lblB.Caption = "B": hsbC.Value = 0: hsbC.Max = 100: chkD.Value = 0
End Sub

Private Sub Properties()
    RecProperty txtA, "text"
    RecProperty txtA, "Tag"
    RecProperty txtA, "MaxLength"
    RecProperty txtA, "Nothing"
    RecProperty txtA, ""
    RecProperty txtA, 0
    RecProperty lblB, "Caption"
    RecProperty hsbC, "Max"
    RecProperty chkD, "Value"
End Sub

Private Function Place(ByVal C As Object) As String
    ' In pixels: a control of an OCX is measured in HIMETRIC.
    Place = Round(C.Left / 15) & "," & Round(C.Top / 15) & "," & Round(C.Width / 15) & "," & Round(C.Height / 15)
End Function

Private Sub Places()
    On Error Resume Next
    NewUpDown
    Rec "start", Place(Ud) & " txt " & Place(txtA)
    Ud.object.BuddyControl = txtA
    DoEvents
    Rec "buddy", Ev(Err.Number) & " " & Place(Ud) & " txt " & Place(txtA) & " align " & Ud.object.Alignment
    Err.Clear
    Ud.object.Alignment = 0
    DoEvents
    Rec "Alignment 0", Ev(Err.Number) & " " & Place(Ud) & " txt " & Place(txtA) & " align " & Ud.object.Alignment
    Err.Clear
    Ud.object.Alignment = 1
    DoEvents
    Rec "Alignment 1", Ev(Err.Number) & " " & Place(Ud) & " txt " & Place(txtA) & " align " & Ud.object.Alignment
    Err.Clear
    Ud.object.Alignment = 2
    Rec "Alignment 2", Ev(Err.Number) & " align " & Ud.object.Alignment
    Err.Clear
    txtA.Left = 600
    DoEvents
    Rec "txtA moved", Place(Ud) & " txt " & Place(txtA)
    Ud.object.BuddyControl = lblB
    DoEvents
    Rec "other buddy", Ev(Err.Number) & " " & Place(Ud) & " txt " & Place(txtA) & " lbl " & Place(lblB)
    Err.Clear
    Ud.object.BuddyControl = Nothing
    DoEvents
    Rec "no buddy", Ev(Err.Number) & " " & Place(Ud) & " lbl " & Place(lblB)
    Err.Clear
    NewUpDown
    Ud.object.Orientation = 1
    Rec "Orientation 1", Ev(Err.Number) & " " & Ud.object.Orientation & " " & Place(Ud)
    Err.Clear
    Ud.object.BuddyControl = hsbC
    DoEvents
    Rec "wide scroll bar", Ev(Err.Number) & " " & Place(Ud) & " hsb " & Place(hsbC)
End Sub

Private Sub Refusals()
    On Error Resume Next
    NewUpDown
    Ud.object.SyncBuddy = True
    Rec "SyncBuddy without a buddy", Ev(Err.Number) & " " & CStr(Ud.object.SyncBuddy)
    Err.Clear
    Ud.object.BuddyProperty = "Text"
    Rec "BuddyProperty without a buddy", Ev(Err.Number) & " " & CStr(Ud.object.BuddyProperty)
    Err.Clear
    Ud.object.BuddyControl = "txtA"
    Rec "BuddyControl by name", Ev(Err.Number) & " " & "'" & CStr(Ud.object.BuddyControl) & "'"
    Err.Clear
    Ud.object.BuddyControl = "nobody"
    Rec "BuddyControl unknown name", Ev(Err.Number) & " " & "'" & CStr(Ud.object.BuddyControl) & "'"
    Err.Clear
    Ud.object.BuddyControl = 5
    Rec "BuddyControl 5", Ev(Err.Number) & " " & "'" & CStr(Ud.object.BuddyControl) & "'"
    Err.Clear
    Ud.object.BuddyControl = Ud.object
    Rec "BuddyControl itself", Ev(Err.Number) & " " & "'" & CStr(Ud.object.BuddyControl) & "'"
    Err.Clear
    Set Ud.object.BuddyControl = Nothing
    Rec "BuddyControl Nothing", Ev(Err.Number) & " " & "'" & CStr(Ud.object.BuddyControl) & "'"
End Sub

' ----- DTPicker

Private Sub Dp_ObjectEvent(Info As EventInfo)
    Dim P As EventParameter
    Dim S As String
    On Error Resume Next
    If Left$(Info.Name, 5) = "Mouse" Then Exit Sub
    mCount = mCount + 1
    If mCount > 400 Then Exit Sub
    For Each P In Info.EventParameters
        If P.Name <> "State" Then S = S & " " & P.Name & "=" & TypeName(P.Value) & ":" & CStr(P.Value)
    Next P
    S = Info.Name & S & ";"
    ' A repaint asks again: each question is told once.
    If InStr(mEvents, S) = 0 Then mEvents = mEvents & S
    Select Case Info.Name
        Case "Format": Info.EventParameters("FormattedString").Value = mAnswer
        Case "FormatSize": Info.EventParameters("Size").Value = mSize
        Case "CallbackKeyDown"
            If mStep <> 0 Then Info.EventParameters("CallbackDate").Value = _
                Info.EventParameters("CallbackDate").Value + mStep
    End Select
    If Err.Number <> 0 Then mEvents = mEvents & "err" & Err.Number & ";"
    Err.Clear
End Sub

Private Sub RecFormat(ByVal Custom As String)
    Dim E As Long
    On Error Resume Next
    NewPicker
    mCount = 0
    mAnswer = "wk"
    mSize = 40
    Dp.object.Format = 3
    Took
    Dp.object.CustomFormat = Custom
    E = Err.Number
    DoEvents
    Rec "CustomFormat " & Custom, Ev(E) & " '" & Dp.object.CustomFormat & "' " & Took
    Dp.object.Refresh
    DoEvents
    Rec "Refresh " & Custom, Took
    Dp.object.Value = DateSerial(2026, 5, 1)
    DoEvents
    Rec "Value " & Custom, Took
End Sub

Private Sub Fields()
    RecFormat "X"
    RecFormat "XX"
    RecFormat "'Week 'XX"
    RecFormat "X dd XX"
    RecFormat "XXyyyyX"
    RecFormat "'X' dd"
    RecFormat "x"
    RecFormat "XXXX"
End Sub

' Caps Lock of the keyboard must not change what a key types here. This is the
' key state of this program only.
Private Sub IgnoreCapsLock()
    Dim Keys(255) As Byte
    GetKeyboardState Keys(0)
    Keys(&H14) = 0
    SetKeyboardState Keys(0)
End Sub

Private Sub PressKey(ByVal Label As String, ByVal Key As Long)
    IgnoreCapsLock
    PostMessageA Dp.object.hWnd, &H100, Key, 1
    DoEvents
    PostMessageA Dp.object.hWnd, &H101, Key, &HC0000001
    DoEvents
    If GetFocus() <> Dp.object.hWnd Then mLost = True
    Rec Label, "value " & Format$(Dp.object.Value, "yyyy-mm-dd") & " " & Took
End Sub

' Another program's window may take the focus, and a picker without it has no
' selected field: the keys are pressed again then.
Private Sub FieldKeys()
    Dim F As Integer
    Dim Attempt As Integer
    For Attempt = 1 To 5
        mLines = ""
        mLost = False
        mHeld = True
        TryFieldKeys
        mHeld = False
        If Not mLost Then Exit For
    Next Attempt
    F = FreeFile
    Open App.Path & "\control-probe.txt" For Append As #F
    Print #F, mLines;
    Close #F
End Sub

Private Sub TryFieldKeys()
    On Error Resume Next
    NewPicker
    mAnswer = "wk"
    mSize = 40
    mStep = 0
    Dp.object.Format = 3
    Dp.object.CustomFormat = "XX dd"
    Dp.SetFocus
    DoEvents
    Took
    mCount = 0
    PressKey "Home", 36
    PressKey "up", 38
    PressKey "down", 40
    mStep = 7
    PressKey "up, a week on", 38
    PressKey "down, a week on", 40
    PressKey "page up, a week on", 33
    mStep = 0
    PressKey "A", 65
    PressKey "right", 39
    PressKey "up in the day", 38
End Sub

Private Sub RecDate(ByVal Label As String)
    Dim E As Long
    Dim S As String
    E = Err.Number
    Err.Clear
    DoEvents
    If IsNull(Dp.object.Value) Then S = "Null" Else S = Format$(Dp.object.Value, "yyyy-mm-dd")
    Rec Label, Ev(E) & " " & S & " " & Took
End Sub

' What a program sets raises which events.
Private Sub Dates()
    On Error Resume Next
    NewPicker
    mCount = 0
    Dp.object.Value = DateSerial(2026, 5, 1)
    RecDate "DTPicker Value"
    Dp.object.Day = 9
    RecDate "DTPicker Day"
    Dp.object.Month = 7
    RecDate "DTPicker Month"
    Dp.object.Year = 2025
    RecDate "DTPicker Year"
    Dp.object.MaxDate = DateSerial(2025, 1, 1)
    RecDate "DTPicker MaxDate below Value"
    Dp.object.MaxDate = DateSerial(2030, 1, 1)
    Dp.object.MinDate = DateSerial(2028, 1, 1)
    RecDate "DTPicker MinDate above Value"
    Dp.object.CheckBox = True
    RecDate "DTPicker CheckBox"
    Dp.object.Value = Null
    RecDate "DTPicker Null"
    Dp.object.Value = DateSerial(2029, 1, 1)
    RecDate "DTPicker Value again"
End Sub
