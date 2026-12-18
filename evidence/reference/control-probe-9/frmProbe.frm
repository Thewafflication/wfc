VERSION 5.00
Begin VB.Form frmProbe 
   Caption         =   "Control probe 9"
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   9000
   LinkTopic       =   "Form1"
   ScaleHeight     =   6000
   ScaleWidth      =   9000
   Begin VB.TextBox txtA 
      Height          =   360
      Left            =   120
      TabIndex        =   0
      Text            =   "A"
      Top             =   120
      Width           =   900
   End
End
Attribute VB_Name = "frmProbe"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' The selection, the bold days, the mouse and the keys of a MonthView.
' The control is made with Controls.Add, so the project references no OCX.
' The clicks and the keys are window messages; HitTest finds the day cells.
' The command line may name one group; without one, every group runs.

Private Declare Function GetCapture Lib "user32" () As Long
Private Declare Function GetForegroundWindow Lib "user32" () As Long
Private Declare Function PostMessageA Lib "user32" (ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function SendMessageA Lib "user32" (ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long

Private WithEvents Mv As VBControlExtender
Private mGroup As String
Private mEvents As String
Private mBold As String
Private mCancel As Boolean
Private mText As String
Private mLines As String
Private mFront As Long
Private mHeld As Boolean
Private mLost As Boolean
Private mUps As Long
Private mSpots(255) As Long
Private mSpotCount As Integer

Private Sub Form_Load()
    Me.Show
    DoEvents
    RunGroup "single"
    RunGroup "multi"
    RunGroup "count"
    RunGroup "parts"
    RunGroup "range"
    RunGroup "one"
    RunGroup "visible"
    RunGroup "months"
    RunGroup "bold"
    RunGroup "ask"
    RunGroup "hit"
    RunGroup "click"
    RunGroup "clicks"
    RunGroup "drag"
    RunGroup "cancel"
    RunGroup "title"
    RunGroup "keys"
    RunGroup "interrupt"
    Unload Me
End Sub

' Runs a group again when another window took over meanwhile: Windows then
' cancels the press of the mouse.
Private Sub RunGroup(ByVal Name As String)
    Dim Tries As Integer
    If Len(Command$) > 0 And Command$ <> Name Then Exit Sub
    mGroup = Name
    For Tries = 1 To 10
        mLines = ""
        mLost = False
        mHeld = False
        DoEvents
        mFront = GetForegroundWindow
        TryGroup Name
        If Not mLost Then Exit For
    Next Tries
    WriteLines
End Sub

Private Sub TryGroup(ByVal Name As String)
    Select Case Name
        Case "single": Singles
        Case "multi": Multis
        Case "count": Counts
        Case "parts": Parts
        Case "range": Ranges
        Case "one": Ones
        Case "visible": Visibles
        Case "months": Months
        Case "bold": Bolds
        Case "ask": Asks
        Case "hit": Hits
        Case "click": Clicks
        Case "clicks": mGroup = "click": RangeClicks
        Case "drag": Drags
        Case "cancel": Cancels
        Case "title": Titles
        Case "keys": Keys
        Case "interrupt": Interrupts
    End Select
    Drop
End Sub

Private Sub Rec(ByVal Label As String, ByVal Answer As String)
    mLines = mLines & mGroup & " | " & Label & " = " & Answer & vbCrLf
End Sub

Private Sub WriteLines()
    Dim F As Integer
    F = FreeFile
    Open App.Path & "\control-probe.txt" For Append As #F
    Print #F, mLines;
    Close #F
End Sub

' A calendar that shows March 2026 with the 14th (a Saturday) selected.
Private Sub NewMonth(ByVal Multi As Boolean)
    Drop
    On Error Resume Next
    Licenses.Add "MSComCtl2.MonthView.2"
    Err.Clear
    Set Mv = Me.Controls.Add("MSComCtl2.MonthView.2", "mvOne")
    If Err.Number <> 0 Then Rec "make MonthView", "err" & Err.Number
    Mv.Move 1200, 120
    Mv.Visible = True
    Mv.object.StartOfWeek = 1
    If Multi Then Mv.object.MultiSelect = True
    Mv.object.Value = DateSerial(2026, 3, 14)
    DoEvents
    Err.Clear
    Took
End Sub

Private Sub Drop()
    On Error Resume Next
    Set Mv = Nothing
    Me.Controls.Remove "mvOne"
    mCancel = False
    DoEvents
End Sub

Private Function D(ByVal When As Variant) As String
    If IsNull(When) Then
        D = "Null"
    Else
        D = Format$(When, "yyyy-mm-dd")
        If CDbl(When) <> Int(CDbl(When)) Then D = D & "+time"
    End If
End Function

' The selection as `value start..end`.
Private Function Sel() As String
    Sel = D(Mv.object.Value) & " " & D(Mv.object.SelStart) & ".." & D(Mv.object.SelEnd)
End Function

' The events since the last call; those of GetDayBold apart.
Private Function Took() As String
    Took = "[" & mEvents & "]"
    If Len(mBold) > 0 Then Took = Took & " asked " & mBold
    mEvents = ""
    mBold = ""
End Function

Private Function Ev(ByVal E As Long) As String
    If E = 0 Then Ev = "ok" Else Ev = "err" & E
    If Len(mText) > 0 Then Ev = Ev & " (" & mText & ")"
    mText = ""
End Function

' What the statement before did: its error, the selection and the events.
Private Sub RecSel(ByVal Label As String)
    Dim E As Long
    Dim S As String
    E = Err.Number
    mText = Err.Description
    Err.Clear
    DoEvents
    S = Ev(E) & " " & Sel
    Rec Label, S & " " & Took
End Sub

Private Sub Mv_ObjectEvent(Info As EventInfo)
    Dim S As String
    Dim I As Integer
    On Error Resume Next
    If Info.Name = "MouseUp" Then mUps = mUps + 1
    Select Case Info.Name
        Case "MouseMove"
            Exit Sub
        Case "GetDayBold"
            mBold = mBold & D(Info.EventParameters(0).Value) & " " & Info.EventParameters(1).Value & ";"
            Exit Sub
        Case "SelChange"
            S = " " & D(Info.EventParameters(0).Value) & ".." & D(Info.EventParameters(1).Value) & " " & Info.EventParameters(2).Value & " at " & Sel
            If mCancel Then
                Err.Clear
                Info.EventParameters(2).Value = True
                S = S & " cancel err" & Err.Number & " " & Info.EventParameters(2).Value
            End If
        Case "DateClick", "DateDblClick"
            S = " " & D(Info.EventParameters(0).Value) & " at " & Sel
        Case "KeyDown", "KeyUp", "KeyPress"
            ' A key that no keyboard has: another program takes over with it.
            If Info.EventParameters(0).Value = 232 Then
                mLost = True
                Exit Sub
            End If
            S = " " & Info.EventParameters(0).Value
    End Select
    mEvents = mEvents & Info.Name & S & ";"
End Sub

' ----- Set by the program

Private Sub Singles()
    On Error Resume Next
    NewMonth False
    RecSel "new"
    Mv.object.Value = DateSerial(2026, 3, 20)
    RecSel "Value"
    Mv.object.Value = DateSerial(2026, 3, 20)
    RecSel "Value again"
    Mv.object.Value = DateSerial(2026, 3, 21) + 0.4375
    RecSel "Value with a time"
    Mv.object.SelStart = DateSerial(2026, 3, 10)
    RecSel "SelStart"
    Mv.object.SelEnd = DateSerial(2026, 3, 12)
    RecSel "SelEnd after"
    Mv.object.SelEnd = DateSerial(2026, 3, 8)
    RecSel "SelEnd before"
    Mv.object.SelStart = DateSerial(2026, 3, 25)
    RecSel "SelStart after"
    Mv.object.SelStart = DateSerial(2026, 5, 25)
    RecSel "SelStart in another month"
    Mv.object.SelEnd = DateSerial(2026, 8, 25)
    RecSel "SelEnd in another month"
    Mv.object.Value = Null
    RecSel "Value Null"
    Mv.object.Value = "2026-04-02"
    RecSel "Value text"
    Mv.object.Value = "word"
    RecSel "Value a word"
    Mv.object.Value = 46100
    RecSel "Value number"
    Mv.object.SelStart = Null
    RecSel "SelStart Null"
End Sub

Private Sub Multis()
    On Error Resume Next
    NewMonth True
    RecSel "new"
    Mv.object.SelEnd = DateSerial(2026, 3, 16)
    RecSel "SelEnd +2"
    Mv.object.SelStart = DateSerial(2026, 3, 12)
    RecSel "SelStart -2"
    Mv.object.SelStart = DateSerial(2026, 3, 10)
    RecSel "SelStart to 7 days"
    Mv.object.SelStart = DateSerial(2026, 3, 9)
    RecSel "SelStart to 8 days"
    Mv.object.SelStart = DateSerial(2026, 2, 1)
    RecSel "SelStart far before"
    Mv.object.SelEnd = DateSerial(2026, 3, 17)
    RecSel "SelEnd to 8 days"
    Mv.object.SelEnd = DateSerial(2026, 6, 17)
    RecSel "SelEnd far after"
    Mv.object.Value = DateSerial(2026, 3, 14)
    RecSel "Value drops the range"
    Mv.object.SelStart = DateSerial(2026, 3, 18)
    RecSel "SelStart after the end"
    Mv.object.SelEnd = DateSerial(2026, 3, 11)
    RecSel "SelEnd before the start"
    Mv.object.SelEnd = DateSerial(2026, 3, 1)
    RecSel "SelEnd far before"
    Mv.object.SelStart = DateSerial(2026, 4, 20)
    RecSel "SelStart far after"
    Mv.object.SelEnd = Mv.object.SelEnd
    RecSel "SelEnd the same"
    Mv.object.Value = DateSerial(2026, 3, 14)
    Mv.object.SelEnd = DateSerial(2026, 3, 16)
    Mv.object.SelStart = DateSerial(2026, 3, 15)
    RecSel "SelStart inside"
    Mv.object.SelEnd = DateSerial(2026, 3, 15)
    RecSel "SelEnd inside"
    Mv.object.SelEnd = DateSerial(2026, 3, 17) + 0.5
    RecSel "SelEnd with a time"
    Mv.object.SelEnd = DateSerial(2026, 3, 30)
    RecSel "SelEnd to 16 days"
End Sub

Private Sub Counts()
    On Error Resume Next
    NewMonth True
    Mv.object.SelEnd = DateSerial(2026, 3, 18)
    RecSel "five days"
    Mv.object.MaxSelCount = 3
    RecSel "MaxSelCount 3"
    Rec "MaxSelCount", CStr(Mv.object.MaxSelCount)
    Mv.object.SelStart = DateSerial(2026, 3, 17)
    RecSel "SelStart to two days"
    Mv.object.MultiSelect = False
    RecSel "MultiSelect False"
    Mv.object.MultiSelect = True
    RecSel "MultiSelect True"
    Rec "MaxSelCount after", CStr(Mv.object.MaxSelCount)
    Mv.object.MaxSelCount = 40
    Mv.object.SelEnd = DateSerial(2026, 4, 20)
    RecSel "SelEnd with 40"
    Mv.object.MultiSelect = False
    RecSel "MultiSelect False again"
End Sub

Private Sub Parts()
    On Error Resume Next
    NewMonth True
    Mv.object.SelEnd = DateSerial(2026, 3, 16)
    Mv.object.Day = 20
    RecSel "Day"
    Mv.object.SelEnd = DateSerial(2026, 3, 22)
    Mv.object.Month = 5
    RecSel "Month"
    Mv.object.SelEnd = DateSerial(2026, 5, 22)
    Mv.object.Year = 2025
    RecSel "Year"
    Mv.object.SelEnd = DateSerial(2025, 5, 22)
    Mv.object.DayOfWeek = 2
    RecSel "DayOfWeek"
    Mv.object.Week = 10
    RecSel "Week"
    Mv.object.Value = DateSerial(2026, 1, 31)
    Mv.object.Month = 2
    RecSel "Month from the 31st"
    Mv.object.Value = DateSerial(2024, 2, 29)
    Mv.object.Year = 2025
    RecSel "Year from 29 February"
    Mv.object.Day = 0
    RecSel "Day 0"
    Mv.object.Day = 31
    RecSel "Day 31"
    Mv.object.Month = 13
    RecSel "Month 13"
    Mv.object.Year = 1700
    RecSel "Year 1700"
    Mv.object.Year = 30
    RecSel "Year 30"
End Sub

Private Sub Ranges()
    On Error Resume Next
    NewMonth True
    Mv.object.SelEnd = DateSerial(2026, 3, 18)
    Mv.object.MinDate = DateSerial(2026, 3, 16)
    RecSel "MinDate inside the selection"
    Rec "MinDate", D(Mv.object.MinDate)
    Mv.object.SelEnd = DateSerial(2026, 3, 20)
    Mv.object.MaxDate = DateSerial(2026, 3, 18)
    RecSel "MaxDate inside the selection"
    Rec "MaxDate", D(Mv.object.MaxDate)
    Mv.object.Value = DateSerial(2026, 3, 10)
    RecSel "Value before MinDate"
    Mv.object.Value = DateSerial(2026, 3, 30)
    RecSel "Value after MaxDate"
    Mv.object.SelStart = DateSerial(2026, 3, 10)
    RecSel "SelStart before MinDate"
    Mv.object.SelEnd = DateSerial(2026, 3, 30)
    RecSel "SelEnd after MaxDate"
    Mv.object.Day = 30
    RecSel "Day after MaxDate"
    Mv.object.Month = 2
    RecSel "Month before MinDate"
    Mv.object.MinDate = DateSerial(2026, 4, 1)
    RecSel "MinDate above MaxDate"
    Rec "MinDate after", D(Mv.object.MinDate)
    Mv.object.MaxDate = DateSerial(2026, 3, 1)
    RecSel "MaxDate below MinDate"
    Rec "MaxDate after", D(Mv.object.MaxDate)
    Mv.object.MinDate = DateSerial(1700, 1, 1)
    RecSel "MinDate 1700"
    Rec "MinDate 1700 after", D(Mv.object.MinDate)
    Mv.object.MaxDate = Null
    RecSel "MaxDate Null"
    Mv.object.MaxDate = DateSerial(2030, 1, 1) + 0.25
    RecSel "MaxDate with a time"
    Rec "MaxDate with a time after", D(Mv.object.MaxDate)
End Sub

' The parts and the range without MultiSelect.
Private Sub Ones()
    On Error Resume Next
    NewMonth False
    Mv.object.Day = 20
    RecSel "Day"
    Mv.object.Month = 5
    RecSel "Month"
    Mv.object.Year = 2025
    RecSel "Year"
    Mv.object.DayOfWeek = 2
    RecSel "DayOfWeek"
    Mv.object.Week = 10
    RecSel "Week"
    Mv.object.Value = DateSerial(2026, 1, 31)
    Mv.object.Month = 2
    RecSel "Month from the 31st"
    Mv.object.Value = DateSerial(2024, 2, 29)
    Mv.object.Year = 2025
    RecSel "Year from 29 February"
    Mv.object.Day = 0
    RecSel "Day 0"
    Mv.object.Day = 31
    RecSel "Day 31"
    Mv.object.Month = 13
    RecSel "Month 13"
    Mv.object.Year = 1700
    RecSel "Year 1700"
    Mv.object.Year = 30
    RecSel "Year 30"
    Mv.object.Value = DateSerial(2026, 3, 14) + 0.5
    Mv.object.Day = 15
    RecSel "Day of a Value with a time"
    Mv.object.Value = DateSerial(2026, 3, 14)
    Mv.object.MinDate = DateSerial(2026, 3, 16)
    RecSel "MinDate after Value"
    Mv.object.Value = DateSerial(2026, 3, 25)
    Mv.object.MaxDate = DateSerial(2026, 3, 22)
    RecSel "MaxDate before Value"
    Mv.object.Value = DateSerial(2026, 3, 18)
    RecSel "Value inside"
    Mv.object.Value = DateSerial(2026, 3, 10)
    RecSel "Value before MinDate"
    Mv.object.Value = DateSerial(2026, 3, 30)
    RecSel "Value after MaxDate"
    Mv.object.Value = DateSerial(2026, 3, 22) + 0.5
    RecSel "Value on MaxDate with a time"
    Mv.object.Day = 10
    RecSel "Day before MinDate"
    Mv.object.Day = 30
    RecSel "Day after MaxDate"
    Mv.object.Month = 2
    RecSel "Month before MinDate"
    Mv.object.Month = 4
    RecSel "Month after MaxDate"
    Mv.object.Year = 2027
    RecSel "Year after MaxDate"
    Mv.object.DayOfWeek = 7
    RecSel "DayOfWeek after MaxDate"
    Mv.object.Week = 20
    RecSel "Week after MaxDate"
    Mv.object.DayOfWeek = 9
    RecSel "DayOfWeek 9"
    Mv.object.Week = 60
    RecSel "Week 60"
    Mv.object.StartOfWeek = 9
    RecSel "StartOfWeek 9"
    Mv.object.DayOfWeek = 2
    RecSel "DayOfWeek in the range"
    Mv.object.Value = DateSerial(2026, 3, 18) + 0.5
    Mv.object.DayOfWeek = 1
    RecSel "DayOfWeek before MinDate"
    Mv.object.Week = 1
    RecSel "Week before MinDate"
    Mv.object.Year = 2020
    RecSel "Year before MinDate"
    NewMonth False
    Mv.object.Year = 30
    RecSel "Year 30 of March"
    Mv.object.Year = 99
    RecSel "Year 99 of March"
    Mv.object.Year = 1752
    RecSel "Year 1752"
    Mv.object.Year = 1753
    RecSel "Year 1753"
    Mv.object.Year = 9999
    RecSel "Year 9999"
    Mv.object.Year = 10000
    RecSel "Year 10000"
    Mv.object.Value = DateSerial(2026, 3, 14) + 0.5
    RecSel "Value with a time"
    Mv.object.Week = 12
    RecSel "Week with a time"
    Mv.object.DayOfWeek = 3
    RecSel "DayOfWeek with a time"
    Mv.object.Month = 4
    RecSel "Month with a time"
    Mv.object.MinDate = DateSerial(2026, 5, 1) + 0.25
    RecSel "MinDate with a time"
    Rec "MinDate after", D(Mv.object.MinDate)
    Mv.object.Value = DateSerial(2026, 5, 1)
    RecSel "Value on MinDate without its time"
    Mv.object.Value = DateSerial(2026, 5, 20) + 0.5
    Mv.object.MultiSelect = True
    RecSel "MultiSelect with a time"
    Mv.object.SelEnd = DateSerial(2026, 5, 21)
    RecSel "SelEnd with a time in Value"
    Mv.object.Value = DateSerial(2026, 5, 20) + 0.5
    Mv.object.SelStart = DateSerial(2026, 5, 19) + 0.5
    RecSel "SelStart with a time"
End Sub

' The months shown as the number of them changes.
Private Sub RecMonths(ByVal Label As String)
    Dim A As Date
    Dim E As Long
    E = Err.Number
    mText = Err.Description
    DoEvents
    A = Mv.object.VisibleDays(8)
    Rec Label, Ev(E) & " first " & Format$(A, "yyyy-mm") & " value " & D(Mv.object.Value) & " " & Took
End Sub

Private Sub Months()
    Dim I As Integer
    Dim Rows As Variant
    Dim Cols As Variant
    On Error Resume Next
    Rows = Array(1, 1, 2, 2, 3, 2, 1, 1, 1, 4, 1)
    Cols = Array(1, 2, 2, 3, 3, 3, 3, 4, 1, 1, 1)
    NewMonth False
    For I = 0 To 10
        Mv.object.MonthRows = Rows(I)
        Mv.object.MonthColumns = Cols(I)
        RecMonths "March " & Rows(I) & " by " & Cols(I)
    Next I
    Mv.object.Value = DateSerial(2027, 6, 5)
    For I = 0 To 10
        Mv.object.MonthRows = Rows(I)
        Mv.object.MonthColumns = Cols(I)
        RecMonths "June 2027 " & Rows(I) & " by " & Cols(I)
    Next I
    Mv.object.MonthRows = 1
    Mv.object.MonthColumns = 3
    For I = 1 To 12
        Mv.object.Value = DateSerial(2027, ((I * 5) Mod 12) + 1, 5)
        RecMonths "by three, month " & ((I * 5) Mod 12) + 1
    Next I
    ClickArea "next of three", 8
    ClickArea "next of three again", 8
    ClickArea "previous of three", 9
    Mv.object.MonthColumns = 5
    Mv.object.MonthRows = 3
    RecMonths "too many"
    Mv.object.MonthRows = 0
    RecMonths "MonthRows 0"
End Sub

Private Sub RecShown(ByVal Label As String)
    Dim E As Long
    Dim S As String
    Dim I As Long
    Dim A As Date
    Dim Z As Date
    E = Err.Number
    mText = Err.Description
    On Error Resume Next
    DoEvents
    S = Took
    A = Mv.object.VisibleDays(1)
    If Err.Number <> 0 Then S = "err" & Err.Number & " " & S
    Err.Clear
    For I = 1 To 600
        Z = Mv.object.VisibleDays(I)
        If Err.Number <> 0 Then Exit For
    Next I
    S = Ev(E) & " " & Format$(A, "yyyy-mm-dd") & " to " & Format$(Z, "yyyy-mm-dd") & ", " & I & " is err" & Err.Number & " " & S
    Err.Clear
    Rec Label, S
End Sub

Private Sub Visibles()
    On Error Resume Next
    NewMonth False
    RecShown "March 2026"
    Mv.object.Value = DateSerial(2026, 2, 10)
    RecShown "February 2026"
    Mv.object.StartOfWeek = 2
    RecShown "from Monday"
    Mv.object.Value = DateSerial(2026, 6, 10)
    RecShown "June 2026 from Monday"
    Mv.object.StartOfWeek = 1
    Mv.object.MonthColumns = 2
    RecShown "two columns"
    Mv.object.Value = DateSerial(2026, 7, 10)
    RecShown "Value in the second month"
    Mv.object.Value = DateSerial(2026, 8, 10)
    RecShown "Value after the second month"
    Mv.object.Value = DateSerial(2026, 3, 10)
    RecShown "Value before the first month"
    Mv.object.MonthColumns = 1
    RecShown "one column"
    Mv.object.ShowWeekNumbers = True
    RecShown "ShowWeekNumbers"
    Mv.object.ShowToday = False
    RecShown "ShowToday"
    Mv.object.MaxDate = DateSerial(2026, 3, 20)
    RecShown "MaxDate"
    Mv.object.MinDate = DateSerial(2026, 3, 5)
    RecShown "MinDate"
End Sub

Private Sub RecBold(ByVal Label As String, ByVal When As Date)
    Dim E As Long
    Dim S As String
    E = Err.Number
    mText = Err.Description
    On Error Resume Next
    S = CStr(Mv.object.DayBold(When))
    If Err.Number <> 0 Then S = "err" & Err.Number
    Err.Clear
    DoEvents
    Rec Label, Ev(E) & " " & S & " " & Took
End Sub

Private Sub Bolds()
    On Error Resume Next
    NewMonth False
    RecBold "not set", DateSerial(2026, 3, 15)
    Mv.object.DayBold(DateSerial(2026, 3, 15)) = True
    RecBold "set", DateSerial(2026, 3, 15)
    RecBold "the next day", DateSerial(2026, 3, 16)
    RecBold "another month", DateSerial(2026, 7, 16)
    Mv.object.DayBold(DateSerial(2026, 7, 16)) = True
    RecBold "another month set", DateSerial(2026, 7, 16)
    Mv.object.DayBold(DateSerial(2026, 3, 1)) = True
    RecBold "the first", DateSerial(2026, 3, 1)
    Mv.object.DayBold(DateSerial(2026, 4, 11)) = True
    RecBold "the last shown", DateSerial(2026, 4, 11)
    Mv.object.DayBold(DateSerial(2026, 4, 12)) = True
    RecBold "after the last shown", DateSerial(2026, 4, 12)
    Mv.object.DayBold(DateSerial(2026, 2, 28)) = True
    RecBold "before the first shown", DateSerial(2026, 2, 28)
    Mv.object.Value = DateSerial(2026, 3, 20)
    RecBold "after a new Value", DateSerial(2026, 3, 15)
    Mv.object.Value = DateSerial(2026, 5, 20)
    RecBold "after another month", DateSerial(2026, 3, 15)
    Mv.object.Value = DateSerial(2026, 3, 20)
    RecBold "back in the month", DateSerial(2026, 3, 15)
    Mv.object.DayBold(DateSerial(2026, 3, 15)) = True
    Mv.object.StartOfWeek = 2
    RecBold "after StartOfWeek", DateSerial(2026, 3, 15)
    Mv.object.DayBold(DateSerial(2026, 3, 15)) = True
    Mv.object.MonthColumns = 2
    RecBold "after MonthColumns", DateSerial(2026, 3, 15)
    Mv.object.DayBold(DateSerial(2026, 3, 15)) = False
    RecBold "cleared", DateSerial(2026, 3, 15)
End Sub

' When GetDayBold is raised, with the first day and the count.
Private Sub RecAsk(ByVal Label As String)
    Dim E As Long
    E = Err.Number
    Err.Clear
    DoEvents
    Rec Label, Ev(E) & " " & Took
End Sub

Private Sub Asks()
    On Error Resume Next
    NewMonth False
    Mv.object.Value = DateSerial(2026, 3, 20)
    RecAsk "Value in the month"
    Mv.object.Value = DateSerial(2026, 4, 20)
    RecAsk "Value in the next month"
    Mv.object.Value = DateSerial(2026, 8, 20)
    RecAsk "Value in August"
    Mv.object.Month = 3
    RecAsk "Month"
    Mv.object.MultiSelect = True
    RecAsk "MultiSelect True"
    Mv.object.MultiSelect = True
    RecAsk "MultiSelect True again"
    Mv.object.MultiSelect = False
    RecAsk "MultiSelect False"
    Mv.object.StartOfWeek = 2
    RecAsk "StartOfWeek 2"
    Mv.object.StartOfWeek = 2
    RecAsk "StartOfWeek 2 again"
    Mv.object.StartOfWeek = 1
    RecAsk "StartOfWeek 1"
    Mv.object.MonthColumns = 2
    RecAsk "MonthColumns 2"
    Mv.object.MonthRows = 2
    RecAsk "MonthRows 2"
    Mv.object.Value = DateSerial(2026, 4, 2)
    RecAsk "Value in the second month"
    Mv.object.Value = DateSerial(2027, 4, 2)
    RecAsk "Value next year"
    Mv.object.MonthRows = 1
    RecAsk "MonthRows 1"
    Mv.object.MonthColumns = 1
    RecAsk "MonthColumns 1"
    Mv.object.ShowWeekNumbers = True
    RecAsk "ShowWeekNumbers"
    Mv.object.ShowToday = False
    RecAsk "ShowToday"
    Mv.object.MinDate = DateSerial(2026, 1, 1)
    RecAsk "MinDate"
    Mv.object.MaxDate = DateSerial(2028, 1, 1)
    RecAsk "MaxDate"
    Mv.object.BackColor = vbRed
    RecAsk "BackColor"
    Mv.object.Refresh
    RecAsk "Refresh"
    Mv.Visible = False
    RecAsk "hidden"
    Mv.Visible = True
    RecAsk "shown"
    Mv.object.Enabled = False
    RecAsk "disabled"
    Mv.object.Enabled = True
    RecAsk "enabled"
    Mv.object.Font.Bold = True
    RecAsk "Font.Bold"
    Mv.object.BorderStyle = 1
    RecAsk "BorderStyle"
    Mv.object.Appearance = 0
    RecAsk "Appearance"
End Sub

' ----- Worked by the user

' The middle of the cell of a day, as the lParam of a mouse message; 0 when
' the calendar does not show it.
Private Function Cell(ByVal When As Date) As Long
    Dim X As Integer
    Dim Y As Integer
    Dim Area As Long
    Dim At As Date
    Dim I As Integer
    On Error Resume Next
    ' A place where a day was before is soon looked at; all of them are not.
    For I = 0 To mSpotCount - 1
        X = (mSpots(I) And 65535) - 6
        Y = mSpots(I) \ 65536 - 4
        At = 0
        Area = Mv.object.HitTest(X * Screen.TwipsPerPixelX, Y * Screen.TwipsPerPixelY, At)
        If Area >= 1 And Area <= 3 And Int(CDbl(At)) = CLng(When) Then
            Cell = mSpots(I)
            Exit Function
        End If
    Next I
    For Y = 2 To 320 Step 7
        For X = 2 To 400 Step 11
            At = 0
            Area = Mv.object.HitTest(X * Screen.TwipsPerPixelX, Y * Screen.TwipsPerPixelY, At)
            If Area >= 1 And Area <= 3 And Int(CDbl(At)) = CLng(When) Then
                Cell = (Y + 4) * 65536 + X + 6
                If mSpotCount <= 255 Then
                    mSpots(mSpotCount) = Cell
                    mSpotCount = mSpotCount + 1
                End If
                Exit Function
            End If
        Next X
    Next Y
End Function

' A point of an area of the calendar (a button of the title, the today link).
Private Function AreaAt(ByVal Wanted As Long) As Long
    Dim X As Integer
    Dim Y As Integer
    Dim At As Date
    On Error Resume Next
    For Y = 2 To 320 Step 6
        For X = 2 To 640 Step 6
            If Mv.object.HitTest(X * Screen.TwipsPerPixelX, Y * Screen.TwipsPerPixelY, At) = Wanted Then
                AreaAt = (Y + 3) * 65536 + X + 3
                Exit Function
            End If
        Next X
    Next Y
End Function

' Which areas HitTest finds and the date it gives for each; the unit of x and y.
Private Sub Hits()
    Dim Area As Long
    Dim X As Integer
    Dim Y As Integer
    Dim At As Date
    Dim Found(12) As String
    Dim W As Single
    Dim H As Single
    On Error Resume Next
    NewMonth False
    Mv.object.ShowWeekNumbers = True
    For Y = 2 To 157 Step 3
        For X = 2 To 204 Step 3
            At = DateSerial(2000, 1, 1)
            Area = Mv.object.HitTest(X * Screen.TwipsPerPixelX, Y * Screen.TwipsPerPixelY, At)
            If Len(Found(Area)) = 0 Then Found(Area) = D(At)
        Next X
    Next Y
    For Area = 0 To 12
        Rec "area " & Area, Found(Area)
    Next Area
    X = Cell(DateSerial(2026, 3, 18)) Mod 65536
    Y = Cell(DateSerial(2026, 3, 18)) \ 65536
    Me.ScaleMode = vbPixels
    At = 0
    Area = Mv.object.HitTest(X, Y, At)
    Rec "pixels in a form in pixels", Area & " " & D(At)
    At = 0
    Area = Mv.object.HitTest(X * Screen.TwipsPerPixelX, Y * Screen.TwipsPerPixelY, At)
    Rec "twips in a form in pixels", Area & " " & D(At)
    Me.ScaleMode = vbTwips
    At = 0
    Area = Mv.object.HitTest(30000, 30000, At)
    Rec "outside", Area & " " & D(At)
    Area = Mv.object.HitTest(-30, -30, At)
    Rec "before", Area & " " & D(At)
    Mv.object.ComputeControlSize 2, 3, W, H
    Rec "size of 2 rows by 3", W & " " & H
End Sub

Private Sub Mouse(ByVal Msg As Long, ByVal Keys As Long, ByVal Where As Long)
    Dim Ups As Long
    If mHeld And GetCapture <> Mv.object.hWnd Then mLost = True
    Ups = mUps
    PostMessageA Mv.object.hWnd, Msg, Keys, Where
    DoEvents
    mHeld = (GetCapture = Mv.object.hWnd)
    ' A day that is pressed holds the mouse (not for a double click).
    If Msg = &H201 And Not mHeld Then mLost = True
    ' Only a press that was cancelled ends without MouseUp.
    If Msg = &H202 And mUps = Ups Then mLost = True
    If GetForegroundWindow <> mFront Then mLost = True
End Sub

' A press that Windows cancels, as it does when another window takes over.
Private Sub Cancelled(ByVal Label As String)
    Dim At As Long
    Dim Lost As Boolean
    Mv.object.Value = DateSerial(2026, 3, 20)
    At = Cell(DateSerial(2026, 3, 11))
    Took
    Mouse &H201, 1, At
    PostMessageA Mv.object.hWnd, &H1F, 0, 0
    DoEvents
    Rec Label, Sel & " " & Took
    mHeld = False
    Lost = mLost
    Mouse &H202, 0, At
    mLost = Lost Or GetForegroundWindow <> mFront
    Rec Label & " released", Sel & " " & Took
End Sub

Private Sub ClickDay(ByVal Label As String, ByVal When As Date)
    Dim At As Long
    Dim S As String
    At = Cell(When)
    If At = 0 Then
        Rec Label, "no cell"
        Exit Sub
    End If
    Took
    Mouse &H201, 1, At
    S = "down " & Sel & " " & Took
    Mouse &H202, 0, At
    Rec Label, S & " up " & Sel & " " & Took
End Sub

Private Sub Clicks()
    Dim At As Long
    On Error Resume Next
    NewMonth False
    ClickDay "another day", DateSerial(2026, 3, 18)
    ClickDay "the same day", DateSerial(2026, 3, 18)
    ClickDay "a trailing day", DateSerial(2026, 4, 3)
    ClickDay "a leading day", DateSerial(2026, 3, 30)
    Mv.object.Value = DateSerial(2026, 3, 20) + 0.5
    ClickDay "a Value with a time", DateSerial(2026, 3, 20)
    At = Cell(DateSerial(2026, 3, 11))
    Mouse &H201, 1, At
    Mouse &H202, 0, At
    Mouse &H203, 1, At
    Mouse &H202, 0, At
    Rec "double click", Sel & " " & Took
    At = Cell(DateSerial(2026, 3, 24))
    Mouse &H204, 2, At
    Mouse &H205, 0, At
    Rec "right button", Sel & " " & Took
    Mv.object.MaxDate = DateSerial(2026, 3, 25)
    Took
    ClickDay "after MaxDate", DateSerial(2026, 3, 27)
End Sub

Private Sub RangeClicks()
    Dim At As Long
    On Error Resume Next
    NewMonth True
    ClickDay "with MultiSelect", DateSerial(2026, 3, 18)
    ClickDay "the same with MultiSelect", DateSerial(2026, 3, 18)
    At = Cell(DateSerial(2026, 3, 11))
    Mouse &H201, 1, At
    Mouse &H202, 0, At
    Mouse &H203, 1, At
    Mouse &H202, 0, At
    Rec "double click with MultiSelect", Sel & " " & Took
    Cancelled "cancelled with MultiSelect"
    NewMonth False
    Cancelled "cancelled"
    ClickDay "after it", DateSerial(2026, 3, 18)
End Sub

Private Sub DragDays(ByVal Label As String, ByVal A As Date, ByVal B As Date, ByVal C As Date)
    Dim S As String
    Dim PA As Long
    Dim PB As Long
    Dim PC As Long
    PA = Cell(A)
    PB = Cell(B)
    PC = Cell(C)
    Took
    Mouse &H201, 1, PA
    S = "down " & Sel & " " & Took
    Mouse &H200, 1, PB
    S = S & " move " & Sel & " " & Took
    Mouse &H200, 1, PC
    S = S & " move " & Sel & " " & Took
    Mouse &H202, 0, PC
    Rec Label, S & " up " & Sel & " " & Took
End Sub

Private Sub Drags()
    Dim At As Long
    On Error Resume Next
    NewMonth True
    DragDays "forward", DateSerial(2026, 3, 9), DateSerial(2026, 3, 10), DateSerial(2026, 3, 12)
    DragDays "backward", DateSerial(2026, 3, 19), DateSerial(2026, 3, 18), DateSerial(2026, 3, 16)
    DragDays "too long", DateSerial(2026, 3, 9), DateSerial(2026, 3, 11), DateSerial(2026, 3, 25)
    DragDays "there and back", DateSerial(2026, 3, 9), DateSerial(2026, 3, 11), DateSerial(2026, 3, 9)
    At = Cell(DateSerial(2026, 3, 12))
    Mouse &H201, 1 + 4, At
    Mouse &H202, 4, At
    Rec "shift click", Sel & " " & Took
    NewMonth False
    DragDays "single", DateSerial(2026, 3, 9), DateSerial(2026, 3, 10), DateSerial(2026, 3, 12)
End Sub

Private Sub Cancels()
    On Error Resume Next
    NewMonth False
    mCancel = True
    ClickDay "click", DateSerial(2026, 3, 18)
    Mv.object.Value = DateSerial(2026, 3, 20)
    RecSel "Value"
    Mv.object.SelStart = DateSerial(2026, 3, 22)
    RecSel "SelStart"
    mCancel = False
    ClickDay "click again", DateSerial(2026, 3, 18)
    NewMonth True
    mCancel = True
    DragDays "drag", DateSerial(2026, 3, 9), DateSerial(2026, 3, 10), DateSerial(2026, 3, 12)
End Sub

Private Sub ClickArea(ByVal Label As String, ByVal Area As Long)
    Dim Ups As Long
    Dim At As Long
    Dim S As String
    At = AreaAt(Area)
    If At = 0 Then
        Rec Label, "no area"
        Exit Sub
    End If
    Took
    Ups = mUps
    ' Both at once: a title button held down scrolls again by a timer.
    PostMessageA Mv.object.hWnd, &H201, 1, At
    PostMessageA Mv.object.hWnd, &H202, 0, At
    DoEvents
    If mUps = Ups Then mLost = True
    If GetForegroundWindow <> mFront Then mLost = True
    S = Sel & " " & Took
    Rec Label, S & " shows " & Format$(Mv.object.VisibleDays(1), "yyyy-mm-dd")
End Sub

Private Sub Titles()
    On Error Resume Next
    NewMonth False
    ClickArea "next month", 8
    ClickArea "next month again", 8
    ClickArea "previous month", 9
    Mv.object.ScrollRate = 3
    RecSel "ScrollRate"
    ClickArea "next by three", 8
    Mv.object.Value = DateSerial(2026, 3, 14)
    RecSel "Value after scrolling"
    Rec "shown after", Format$(Mv.object.VisibleDays(1), "yyyy-mm-dd")
    ClickArea "title", 7
    NewMonth True
    Mv.object.SelEnd = DateSerial(2026, 3, 16)
    DoEvents
    Took
    ClickArea "next month with a range", 8
    NewMonth False
    Mv.object.MaxDate = DateSerial(2026, 4, 10)
    Took
    ClickArea "next month to MaxDate", 8
    ClickArea "next month past MaxDate", 8
End Sub

Private Sub PressKey(ByVal Label As String, ByVal Key As Long)
    PostMessageA Mv.object.hWnd, &H100, Key, 1
    DoEvents
    PostMessageA Mv.object.hWnd, &H101, Key, &HC0000001
    DoEvents
    If GetForegroundWindow <> mFront Then mLost = True
    Rec Label, Sel & " " & Took
End Sub

Private Sub Keys()
    On Error Resume Next
    NewMonth False
    Mv.SetFocus
    DoEvents
    Rec "focus", Sel & " " & Took
    PressKey "right", 39
    PressKey "left", 37
    PressKey "down", 40
    PressKey "up", 38
    PressKey "home", 36
    PressKey "end", 35
    PressKey "page down", 34
    PressKey "page up", 33
    PressKey "return", 13
    PressKey "space", 32
    Mv.object.MaxDate = DateSerial(2026, 4, 1)
    Took
    PressKey "right to MaxDate", 39
    PressKey "right past MaxDate", 39
    mCancel = True
    PressKey "left cancelled", 37
    mCancel = False
    NewMonth True
    Mv.SetFocus
    Mv.object.SelEnd = DateSerial(2026, 3, 16)
    DoEvents
    Took
    PressKey "right from a range", 39
    PressKey "left again", 37
    mCancel = True
    PressKey "right cancelled", 39
End Sub

' What the calendar did, and whether it still holds the mouse.
Private Function Held() As String
    Held = Sel & " " & Took & IIf(GetCapture() = Mv.object.hWnd, " held", " free")
End Function

' Windows sends WM_CANCELMODE to the window that holds the mouse when the
' window of another program comes to the front.
Private Sub Interrupt(ByVal Label As String, ByVal Down As Long, ByVal Keys As Long, ByVal At As Long, ByVal Last As Long)
    Dim S As String
    Took
    Mouse Down, Keys, At
    If Last <> At Then Mouse &H200, Keys, Last
    S = "down " & Held
    SendMessageA Mv.object.hWnd, &H1F, 0, 0
    DoEvents
    S = S & " cancel " & Held
    Quiet IIf(Keys = 2, &H205, &H202), 0, Last
    Rec Label, S & " up " & Held
End Sub

' A message that is meant to raise nothing: only another window taking over
' runs the group again.
Private Sub Quiet(ByVal Msg As Long, ByVal Keys As Long, ByVal Where As Long)
    Dim Lost As Boolean
    Lost = mLost
    mHeld = False
    Mouse Msg, Keys, Where
    mLost = Lost Or GetForegroundWindow <> mFront
End Sub

' Both buttons, pressed left first and let go in the order given.
Private Sub Both(ByVal Label As String, ByVal At As Long, ByVal First As Long, ByVal Left As Long, ByVal Second As Long)
    Dim S As String
    Took
    Mouse &H201, 1, At
    Mouse &H204, 3, At
    S = "down " & Held
    Mouse First, Left, At
    S = S & " up " & Held
    Mouse Second, 0, At
    Rec Label, S & " up " & Held
End Sub

Private Sub Interrupts()
    Dim Multi As Integer
    Dim T As String
    Dim S As String
    Dim A As Long
    Dim B As Long
    On Error Resume Next
    For Multi = 0 To 1
        T = IIf(Multi = 1, " with MultiSelect", "")
        NewMonth Multi = 1
        A = Cell(DateSerial(2026, 3, 18))
        B = Cell(DateSerial(2026, 3, 20))
        Interrupt "another day" & T, &H201, 1, A, A
        Interrupt "the same day" & T, &H201, 1, A, A
        Interrupt "a drag" & T, &H201, 1, A, B
        Mouse &H201, 1, B
        S = "down " & Held
        Mouse &H202, 0, B
        Rec "a click after it" & T, S & " up " & Held
        Interrupt "a double click" & T, &H203, 1, B, B
        Interrupt "the right button" & T, &H204, 2, A, A
        SendMessageA Mv.object.hWnd, &H1F, 0, 0
        DoEvents
        Rec "nothing pressed" & T, Held
        Quiet &H202, 0, A
        Rec "only a release" & T, Held
        Quiet &H205, 0, A
        Rec "only a release of the right button" & T, Held
        Both "the right button let go first" & T, A, &H205, 1, &H202
        Both "the left button let go first" & T, A, &H202, 2, &H205
    Next Multi
End Sub
