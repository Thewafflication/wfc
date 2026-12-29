VERSION 5.00
Begin VB.Form frmProbe 
   Caption         =   "Control probe 12"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4500
   Begin VB.Timer tmrWatch 
      Enabled         =   0   'False
      Interval        =   40000
      Left            =   0
      Top             =   0
   End
End
Attribute VB_Name = "frmProbe"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' Much data and quick answers through Winsock: what SendData and its events do
' with more bytes than Windows takes at once, and how soon a program that waits
' for its events gets them. Only the loopback address is used. The controls
' are made with Controls.Add, so the project references no OCX.

Private Declare Function timeGetTime Lib "winmm.dll" () As Long

Private WithEvents Lst As VBControlExtender
Private WithEvents Srv As VBControlExtender
Private WithEvents Cli As VBControlExtender
Private mGroup As String
Private mRead As Boolean
Private mGot As Long
Private mGood As Boolean
Private mArrivals As Long
Private mFirst As Long
Private mTotals As String
Private mProgress As Long
Private mSent As Long
Private mSteps As String
Private mBiggest As Long
Private mComplete As Long
Private mOrder As String
Private mTrips As Long
Private mStart As Long
Private mPingPong As Boolean
Private mStream As Boolean
Private mWant As Long

Private Sub Form_Load()
    Me.Show
    DoEvents
    Set Lst = Make("wsListen")
    Set Srv = Make("wsServer")
    Set Cli = Make("wsClient")
    If Wanted("large") Then Large
    If Wanted("unread") Then Unread
    If Wanted("close") Then Closing
    If Not Wanted("wait") Then
        Unload Me
        Exit Sub
    End If
    ' The rest runs from events only: Form_Load ends and the program waits.
    mGroup = "wait"
    Join
    mPingPong = True
    mTrips = 0
    mStart = timeGetTime
    tmrWatch.Enabled = True
    Cli.object.SendData "ping"
End Sub

' The command line may name one group.
Private Function Wanted(ByVal Name As String) As Boolean
    Wanted = Len(Command$) = 0 Or Command$ = Name
End Function

Private Sub tmrWatch_Timer()
    Rec "it took", "too long, " & mTrips & " trips, " & mGot & " bytes"
    Unload Me
End Sub

Private Sub Rec(ByVal Label As String, ByVal Answer As String)
    Dim F As Integer
    F = FreeFile
    Open App.Path & "\control-probe.txt" For Append As #F
    Print #F, mGroup & " | " & Label & " = " & Answer
    Close #F
End Sub

Private Function Make(ByVal Name As String) As VBControlExtender
    On Error Resume Next
    Licenses.Add "MSWinsock.Winsock.1"
    Err.Clear
    Set Make = Me.Controls.Add("MSWinsock.Winsock.1", Name)
    If Err.Number <> 0 Then Rec "make " & Name, "err" & Err.Number
End Function

Private Sub Pause(ByVal Milliseconds As Long)
    Dim T As Long
    T = timeGetTime
    Do While timeGetTime - T < Milliseconds
        DoEvents
    Loop
End Sub

Private Sub WaitState(ByVal C As Object, ByVal State As Long)
    Dim T As Long
    T = timeGetTime
    Do While C.State <> State And timeGetTime - T < 5000
        DoEvents
    Loop
End Sub

Private Sub Join()
    Cli.object.Close
    Srv.object.Close
    Lst.object.Close
    Pause 50
    Lst.object.Bind 0, "127.0.0.1"
    Lst.object.Listen
    Cli.object.Connect "127.0.0.1", Lst.object.LocalPort
    WaitState Cli.object, 7
    WaitState Srv.object, 7
    Pause 50
    mGot = 0
    mGood = True
    mArrivals = 0
    mFirst = 0
    mTotals = ""
    mProgress = 0
    mSent = 0
    mSteps = ""
    mBiggest = 0
    mComplete = 0
    mOrder = ""
    mRead = True
    mPingPong = False
    mStream = False
End Sub

' The letters from "!" to "z", again and again. No loop over the bytes: it would
' take longer than the transfer.
Private Function Bytes(ByVal Count As Long) As Byte()
    Dim B() As Byte
    Dim Text As String
    Dim I As Long
    For I = 33 To 122
        Text = Text & Chr$(I)
    Next I
    Do While Len(Text) < Count
        Text = Text & Text
    Loop
    B = StrConv(Left$(Text, Count), vbFromUnicode)
    ReDim Preserve B(0 To Count - 1)
    Bytes = B
End Function

Private Sub Large1(ByVal Count As Long, ByVal Times As Long)
    Dim T As Long
    Dim I As Long
    Dim B() As Byte
    Dim Label As String
    On Error Resume Next
    Join
    mWant = Count
    B = Bytes(Count)
    Label = Count & " x " & Times
    Err.Clear
    T = timeGetTime
    For I = 1 To Times
        Cli.object.SendData B
    Next I
    Rec Label & " | SendData", IIf(Err.Number = 0, "ok", "err" & Err.Number) & ", events " & mProgress & "/" & mComplete & "/" & mArrivals & ", state " & Cli.object.State
    Do While (mGot < Count * Times Or mComplete = 0) And timeGetTime - T < 20000
        DoEvents
    Loop
    Pause 50
    Rec Label & " | sent", "progress adds up " & (mSent = Count * Times) & ", complete " & mComplete & IIf(Count <= 65536, ", steps " & mSteps, "")
    Rec Label & " | arrived", "at most 65536 at once " & (mBiggest <= 65536) & ", " & mGot & " bytes, right " & mGood
End Sub

Private Sub Large()
    mGroup = "large"
    Large1 1000, 1
    Large1 65536, 1
    Large1 65537, 1
    Large1 100000, 1
    Large1 300000, 1
    Large1 100000, 3
End Sub

Private Sub WaitData(ByVal Count As Long)
    Dim T As Long
    T = timeGetTime
    Do While (Srv.object.BytesReceived < Count Or mComplete = 0) And timeGetTime - T < 20000
        DoEvents
    Loop
    Pause 50
End Sub

' Nobody reads: how much does the control take from Windows?
Private Sub Unread1(ByVal Count As Long)
    Dim V As Variant
    Dim T As Long
    On Error Resume Next
    Join
    mRead = False
    Cli.object.SendData Bytes(Count)
    WaitData Count
    Rec Count & " | unread", "waiting " & Srv.object.BytesReceived & ", first totals " & mTotals
    Rec Count & " | sender", "progress adds up " & (mSent = Count) & ", complete " & mComplete
    Srv.object.GetData V, vbArray + vbByte
    Rec Count & " | first read", (UBound(V) + 1) & ", waiting " & Srv.object.BytesReceived
    mRead = True
    Pause 100
    Rec Count & " | later", "got " & mGot & ", waiting " & Srv.object.BytesReceived & ", complete " & mComplete
    T = 0
    Do While T < 100
        Err.Clear
        Srv.object.GetData V, vbArray + vbByte
        If Err.Number <> 0 Then Exit Do
        If UBound(V) < 0 Then Exit Do
        mGot = mGot + UBound(V) + 1
        T = T + 1
        Pause 20
    Loop
    Rec Count & " | read by hand", mGot & " more, complete " & mComplete
End Sub

Private Sub Unread()
    mGroup = "unread"
    Unread1 1000
    Unread1 20000
    Unread1 200000
End Sub

Private Sub Closing()
    Dim T As Long
    On Error Resume Next
    mGroup = "close"
    Join
    Cli.object.SendData Bytes(1000)
    T = timeGetTime
    Do While mComplete = 0 And timeGetTime - T < 5000
        DoEvents
    Loop
    Cli.object.Close
    WaitState Srv.object, 8
    Rec "after SendComplete", "state " & Cli.object.State & ", arrived " & mGot & ", server state " & Srv.object.State
    Join
    Cli.object.SendData Bytes(1000)
    Cli.object.Close
    WaitState Srv.object, 8
    Pause 50
    Rec "after SendData", "state " & Cli.object.State & ", arrived " & mGot & ", events " & mProgress & "/" & mComplete & ", server state " & Srv.object.State
End Sub

Private Function Num(ByVal V As Variant) As Long
    Num = V
End Function

Private Sub Lst_ObjectEvent(Info As EventInfo)
    If Info.Name = "ConnectionRequest" Then
        Srv.object.Close
        Srv.object.Accept Num(Info.EventParameters(0).Value)
    End If
End Sub

Private Sub Srv_ObjectEvent(Info As EventInfo)
    Dim V As Variant
    Dim B() As Byte
    Dim I As Long
    If Info.Name <> "DataArrival" Then Exit Sub
    mArrivals = mArrivals + 1
    If mArrivals = 1 Then mFirst = Num(Info.EventParameters(0).Value)
    If Num(Info.EventParameters(0).Value) > mBiggest Then mBiggest = Num(Info.EventParameters(0).Value)
    If mArrivals <= 3 Then mTotals = mTotals & Num(Info.EventParameters(0).Value) & " "
    If Not mRead Then Exit Sub
    Srv.object.GetData V, vbArray + vbByte
    If mPingPong Then
        Srv.object.SendData "pong"
        Exit Sub
    End If
    B = V
    If UBound(B) < 0 Then Exit Sub
    If Not mStream And mGood Then
        ' The first and the last byte of each piece.
        If B(0) <> Expected(mGot) Then mGood = False
        If B(UBound(B)) <> Expected(mGot + UBound(B)) Then mGood = False
    End If
    mGot = mGot + UBound(B) + 1
    If mStream And mGot >= mWant Then Finished
End Sub

Private Function Expected(ByVal At As Long) As Long
    If mGroup = "large" And mWant > 0 Then At = At Mod mWant
    Expected = 33 + At Mod 90
End Function

Private Sub Cli_ObjectEvent(Info As EventInfo)
    Dim V As Variant
    Select Case Info.Name
        Case "SendProgress"
            mProgress = mProgress + 1
            mSent = mSent + Num(Info.EventParameters(0).Value)
            If mProgress <= 4 Then mSteps = mSteps & Num(Info.EventParameters(0).Value) & "/" & Num(Info.EventParameters(1).Value) & " "
        Case "SendComplete"
            mComplete = mComplete + 1
        Case "DataArrival"
            Cli.object.GetData V, vbString
            If Not mPingPong Then Exit Sub
            mTrips = mTrips + 1
            If mTrips < 200 Then
                Cli.object.SendData "ping"
            Else
                TripsDone
            End If
    End Select
End Sub

Private Sub TripsDone()
    Dim T As Long
    T = timeGetTime - mStart
    Rec "200 answers", "ok"
    mPingPong = False
    mStream = True
    mGot = 0
    mWant = 200000
    mStart = timeGetTime
    Cli.object.SendData Bytes(mWant)
End Sub

Private Sub Finished()
    Dim T As Long
    T = timeGetTime - mStart
    Rec "200000 bytes", "ok"
    Unload Me
End Sub
