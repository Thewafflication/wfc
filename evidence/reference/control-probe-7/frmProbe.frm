VERSION 5.00
Begin VB.Form frmProbe 
   Caption         =   "Control probe 7"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4500
End
Attribute VB_Name = "frmProbe"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' The data, the events and the errors of Winsock over the loopback address.
' The controls are made with Controls.Add, so the project references no OCX.
' The command line may name one group; without one, every group runs.

Private WithEvents Lst As VBControlExtender
Private WithEvents Srv As VBControlExtender
Private WithEvents Cli As VBControlExtender
Private mGroup As String
Private mEvents As String
Private mArrived As Long
Private mSent As Long
Private mCalls As Long
Private mComplete As Long
Private mReject As Boolean
Private mTake As Long

Private Sub Form_Load()
    Me.Show
    DoEvents
    Set Lst = Make("wsListen")
    Set Srv = Make("wsServer")
    Set Cli = Make("wsClient")
    RunGroup "closed"
    RunGroup "send"
    RunGroup "get"
    RunGroup "short"
    RunGroup "limit"
    RunGroup "progress"
    RunGroup "events"
    RunGroup "ends"
    RunGroup "errors"
    RunGroup "udp"
    Unload Me
End Sub

Private Sub RunGroup(ByVal Name As String)
    If Len(Command$) > 0 And Command$ <> Name Then Exit Sub
    mGroup = Name
    Select Case Name
        Case "closed": ClosedCalls
        Case "send": Sends
        Case "get": Gets
        Case "short": Shorts
        Case "limit": Limits
        Case "progress": Progress
        Case "events": EventOrder
        Case "ends": Ends
        Case "errors": Failures
        Case "udp": Datagrams
    End Select
    ShutAll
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

Private Sub ShutAll()
    Cli.object.Close
    Srv.object.Close
    Lst.object.Close
    Pause 0.05
End Sub

Private Sub Pause(ByVal Seconds As Single)
    Dim T As Single
    T = Timer
    Do While Timer - T < Seconds And Timer >= T
        DoEvents
    Loop
End Sub

Private Sub WaitState(ByVal C As Object, ByVal State As Long)
    Dim T As Single
    T = Timer
    Do While C.State <> State And Timer - T < 5 And Timer >= T
        DoEvents
    Loop
End Sub

Private Sub WaitBytes(ByVal C As Object, ByVal Count As Long)
    Dim T As Single
    T = Timer
    Do While C.BytesReceived < Count And Timer - T < 5 And Timer >= T
        DoEvents
    Loop
End Sub

' Cli and Srv are the two ends of one connection.
Private Sub Join()
    ShutAll
    Lst.object.Protocol = 0
    Srv.object.Protocol = 0
    Cli.object.Protocol = 0
    Lst.object.Bind 0, "127.0.0.1"
    Lst.object.Listen
    Cli.object.LocalPort = 0
    Cli.object.Connect "127.0.0.1", Lst.object.LocalPort
    WaitState Cli.object, 7
    WaitState Srv.object, 7
    Pause 0.05
End Sub

Private Function Ev(ByVal E As Long) As String
    If E = 0 Then Ev = "ok" Else Ev = "err" & E
End Function

Private Function HexOf(ByVal S As String) As String
    Dim I As Long
    For I = 1 To Len(S)
        HexOf = HexOf & Right$("0" & Hex$(Asc(Mid$(S, I, 1))), 2)
    Next I
End Function

' A value with its type; the bytes of an array or of a text in hex.
Private Function Fmt(ByRef V As Variant) As String
    Dim I As Long
    On Error Resume Next
    Fmt = TypeName(V) & ":"
    If IsArray(V) Then
        I = LBound(V)
        If Err.Number <> 0 Then
            Fmt = Fmt & "unset"
            Exit Function
        End If
        Fmt = Fmt & LBound(V) & " to " & UBound(V) & ":"
        For I = LBound(V) To UBound(V)
            Fmt = Fmt & Right$("0" & Hex$(V(I)), 2)
        Next I
    ElseIf VarType(V) = vbString Then
        Fmt = Fmt & HexOf(V)
    ElseIf VarType(V) = vbDate Then
        Fmt = Fmt & CDbl(V)
    ElseIf Not (IsNull(V) Or IsEmpty(V) Or IsObject(V)) Then
        Fmt = Fmt & CStr(V)
    End If
End Function

Private Sub ClosedCalls()
    Dim V As Variant
    Dim S As String
    Dim B() As Byte
    On Error Resume Next
    Cli.object.GetData V
    Rec "getdata variant", Ev(Err.Number) & ", " & Fmt(V)
    Err.Clear
    Cli.object.PeekData V
    Rec "peekdata variant", Ev(Err.Number) & ", " & Fmt(V)
    Err.Clear
    S = "keep"
    Cli.object.GetData S
    Rec "getdata string", Ev(Err.Number) & ", " & Fmt(S)
    Err.Clear
    ReDim B(2)
    Cli.object.SendData B
    Rec "senddata bytes", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Cli.object.Accept 1
    Rec "accept", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Cli.object.Connect "", 80
    Rec "connect no host", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Cli.object.Close
End Sub

' What SendData writes for each type: the bytes the other end gets.
Private Sub SendOne(ByVal Label As String, ByRef V As Variant, _
        ByVal Count As Long)
    Dim G As Variant
    Dim E As Long
    Dim D As String
    On Error Resume Next
    Err.Clear
    Cli.object.SendData (V)
    E = Err.Number
    D = Err.Description
    If E <> 0 Then
        Rec Label, Ev(E) & ", " & D
        If Cli.object.State <> 7 Then Join
        Exit Sub
    End If
    If Count > 0 Then WaitBytes Srv.object, Count Else Pause 0.1
    Pause 0.02
    Srv.object.GetData G, vbArray + vbByte
    If Err.Number <> 0 Then
        Rec Label, "ok, get err" & Err.Number
    Else
        Rec Label, "ok, " & Fmt(G)
    End If
End Sub

Private Sub Sends()
    Dim B() As Byte
    Dim F(1 To 3) As Byte
    Dim N() As Byte
    Dim M(1, 1) As Byte
    Dim W(1) As Integer
    Dim L(1) As Long
    Dim T(1) As String
    Dim A(1) As Variant
    Dim D As Date
    Dim S As String
    Join
    ReDim B(3)
    B(0) = 0: B(1) = 65: B(2) = 200: B(3) = 255
    SendOne "byte array", B, 4
    F(1) = 1: F(2) = 2: F(3) = 3
    SendOne "fixed byte array", F, 3
    SendOne "byte array not set", N, 0
    M(0, 0) = 1: M(1, 0) = 2: M(0, 1) = 3: M(1, 1) = 4
    SendOne "byte array of two dimensions", M, 4
    W(0) = 1: W(1) = 258
    SendOne "integer array", W, 4
    L(0) = 1: L(1) = 66051
    SendOne "long array", L, 8
    T(0) = "a": T(1) = "bc"
    SendOne "string array", T, 3
    A(0) = 1: A(1) = "x"
    SendOne "variant array", A, 2
    SendOne "string", "Abc", 3
    S = Chr$(65) & Chr$(0) & Chr$(233) & Chr$(128)
    SendOne "string with high characters", S, 4
    SendOne "empty string", "", 0
    SendOne "byte", CByte(200), 1
    SendOne "integer", 258, 2
    SendOne "long", 66051, 4
    SendOne "single", CSng(1.5), 4
    SendOne "double", 1.5, 8
    SendOne "currency", CCur(1.5), 8
    D = DateSerial(2000, 1, 2)
    SendOne "date", D, 8
    SendOne "true", True, 2
    SendOne "decimal", CDec(1.5), 0
    SendOne "empty", Empty, 0
    SendOne "null", Null, 0
    SendOne "error", CVErr(5), 0
    SendOne "variant of bytes", CVar(B), 4
End Sub

' Sends eight bytes and empties the buffer when the test is over.
Private Sub Feed(ByVal Text As String)
    Dim G As Variant
    On Error Resume Next
    If Srv.object.State <> 7 Then Join
    Srv.object.GetData G, vbArray + vbByte
    If Len(Text) = 0 Then Exit Sub
    Cli.object.SendData (Text)
    WaitBytes Srv.object, Len(Text)
    Pause 0.02
End Sub

Private Function Eight() As String
    Dim I As Long
    For I = 1 To 8
        Eight = Eight & Chr$(Choose(I, 2, 1, 0, 0, 0, 0, 248, 63))
    Next I
End Function

Private Sub GetTyped(ByVal Text As String, ByVal Kind As Long)
    Dim V As Variant
    Dim E As Long
    Dim D As String
    On Error Resume Next
    Feed Text
    Err.Clear
    Srv.object.GetData V, Kind
    E = Err.Number
    D = Err.Description
    Rec "type " & Kind & " of " & Len(Text), Ev(E) & IIf(E <> 0, " " & D, "") _
        & ", " & Fmt(V) & ", left " & Srv.object.BytesReceived
End Sub

Private Sub Gets()
    Dim V As Variant
    Dim S As String
    Dim B() As Byte
    Dim F(1 To 3) As Byte
    Dim I As Integer
    Dim L As Long
    Dim G As Single
    Dim D As Double
    Dim C As Currency
    Dim T As Date
    Dim O As Boolean
    Dim Y As Byte
    Dim N As Long
    Dim K As Variant
    Join
    On Error Resume Next
    Feed Eight
    Srv.object.PeekData V
    Rec "peek variant", Ev(Err.Number) & ", " & Fmt(V) & ", left " & _
        Srv.object.BytesReceived
    Err.Clear
    V = Empty
    Srv.object.GetData V
    Rec "variant", Ev(Err.Number) & ", " & Fmt(V) & ", left " & _
        Srv.object.BytesReceived
    Err.Clear
    Feed Eight: V = 7&
    Srv.object.GetData V
    Rec "variant with a long", Ev(Err.Number) & ", " & Fmt(V)
    Err.Clear
    Feed Eight: V = "x"
    Srv.object.GetData V
    Rec "variant with a text", Ev(Err.Number) & ", " & Fmt(V)
    Err.Clear
    Feed Eight
    Srv.object.GetData S
    Rec "string variable", Ev(Err.Number) & ", " & Fmt(S) & ", left " & _
        Srv.object.BytesReceived
    Err.Clear
    Feed Eight
    Srv.object.GetData B
    Rec "byte array variable", Ev(Err.Number) & ", " & Fmt(B) & ", left " & _
        Srv.object.BytesReceived
    Err.Clear
    Feed Eight
    Srv.object.GetData F
    Rec "fixed byte array variable", Ev(Err.Number) & ", " & Fmt(F)
    Err.Clear
    Feed Eight
    Srv.object.GetData I
    Rec "integer variable", Ev(Err.Number) & ", " & I & ", left " & _
        Srv.object.BytesReceived
    Err.Clear
    Feed Eight
    Srv.object.GetData L
    Rec "long variable", Ev(Err.Number) & ", " & L & ", left " & _
        Srv.object.BytesReceived
    Err.Clear
    Feed Eight
    Srv.object.GetData G
    Rec "single variable", Ev(Err.Number) & ", " & G
    Err.Clear
    Feed Eight
    Srv.object.GetData D
    Rec "double variable", Ev(Err.Number) & ", " & D
    Err.Clear
    Feed Eight
    Srv.object.GetData C
    Rec "currency variable", Ev(Err.Number) & ", " & C
    Err.Clear
    Feed Eight
    Srv.object.GetData T
    Rec "date variable", Ev(Err.Number) & ", " & CDbl(T)
    Err.Clear
    Feed Eight
    Srv.object.GetData O
    Rec "boolean variable", Ev(Err.Number) & ", " & O
    Err.Clear
    Feed Eight
    Srv.object.GetData Y
    Rec "byte variable", Ev(Err.Number) & ", " & Y & ", left " & _
        Srv.object.BytesReceived
    Err.Clear
    Feed Eight
    Srv.object.GetData S, vbArray + vbByte
    Rec "string variable, type bytes", Ev(Err.Number) & ", " & Fmt(S)
    Err.Clear
    Feed Eight
    Srv.object.GetData B, vbString
    Rec "byte array variable, type string", Ev(Err.Number) & ", " & Fmt(B)
    Err.Clear
    Feed Eight
    Srv.object.GetData L, vbInteger
    Rec "long variable, type integer", Ev(Err.Number) & ", " & L
    Err.Clear
    For Each K In Array(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 17, _
            8194, 8200, 8204, 8209)
        N = K
        GetTyped Eight, N
    Next K
End Sub

' Fewer bytes than the type has, or none.
Private Sub Shorts()
    Dim K As Variant
    Dim V As Variant
    Join
    For Each K In Array(2, 3, 5, 6, 8, 11, 17, 8209)
        GetTyped "", CLng(K)
        GetTyped "A", CLng(K)
    Next K
    On Error Resume Next
    Feed ""
    Srv.object.GetData V
    Rec "variant, empty buffer", Ev(Err.Number) & ", " & Fmt(V)
End Sub

Private Sub Limit1(ByVal Kind As Long, ByVal Most As Long)
    Dim V As Variant
    Dim W As Variant
    On Error Resume Next
    Feed "ABCDEFGH"
    Err.Clear
    Srv.object.PeekData W, Kind, Most
    Rec "peek type " & Kind & " most " & Most, Ev(Err.Number) & ", " & Fmt(W) _
        & ", left " & Srv.object.BytesReceived
    Err.Clear
    Srv.object.GetData V, Kind, Most
    Rec "type " & Kind & " most " & Most, Ev(Err.Number) & _
        Err.Description & ", " & Fmt(V) & ", left " & Srv.object.BytesReceived
End Sub

Private Sub Limits()
    Dim V As Variant
    Dim S As String
    Join
    Limit1 8, 3
    Limit1 8, 0
    Limit1 8, -1
    Limit1 8, 20
    Limit1 8209, 3
    Limit1 8209, 0
    Limit1 8209, 20
    Limit1 3, 2
    On Error Resume Next
    Feed "ABCDEFGH"
    Srv.object.GetData V, , 3
    Rec "variant, most 3", Ev(Err.Number) & ", " & Fmt(V)
    Err.Clear
    Srv.object.GetData S, , 2
    Rec "string, most 2", Ev(Err.Number) & ", " & Fmt(S) & ", left " & _
        Srv.object.BytesReceived
End Sub

Private Sub SendSize(ByVal Size As Long)
    Dim B() As Byte
    Dim T As Single
    If Size > 0 Then ReDim B(Size - 1) Else B = ""
    mArrived = 0: mSent = 0: mCalls = 0: mComplete = 0: mEvents = ""
    Cli.object.SendData B
    Rec Size & " | events during the call", mCalls & ", " & mComplete
    T = Timer
    Do While (mArrived < Size Or mComplete = 0) And Timer - T < 10 _
            And Timer >= T
        DoEvents
    Loop
    Pause 0.05
    Rec Size & " | progress", mEvents
    Rec Size & " | sent, arrived, complete", mSent & ", " & mArrived & _
        ", " & mComplete
End Sub

Private Sub Progress()
    Join
    SendSize 0
    SendSize 1
    SendSize 100
    SendSize 8191
    SendSize 8192
    SendSize 8193
    SendSize 20000
    SendSize 100000
End Sub

Private Sub EventOrder()
    ShutAll
    mEvents = ""
    Lst.object.Bind 0, "127.0.0.1"
    Rec "state after bind", CStr(Lst.object.State)
    Lst.object.Listen
    Rec "state after listen", CStr(Lst.object.State)
    Cli.object.Connect "127.0.0.1", Lst.object.LocalPort
    Rec "state after connect", CStr(Cli.object.State)
    WaitState Cli.object, 7
    Pause 0.1
    Rec "client remote host", Cli.object.RemoteHost & ", " & _
        Cli.object.RemoteHostIP
    Rec "server remote host", Srv.object.RemoteHost & ", " & _
        Srv.object.RemoteHostIP
    Rec "server remote port is the client's", _
        CStr(Srv.object.RemotePort = Cli.object.LocalPort)
    Rec "server local port is the listener's", _
        CStr(Srv.object.LocalPort = Lst.object.LocalPort)
    Srv.object.Close
    WaitState Cli.object, 8
    Pause 0.1
    Rec "client after the peer closed", CStr(Cli.object.State)
    Cli.object.Close
    Rec "client after close", CStr(Cli.object.State)
    Rec "events", mEvents
    mEvents = ""
    mReject = True
    Cli.object.Connect "127.0.0.1", Lst.object.LocalPort
    WaitState Cli.object, 8
    Pause 0.1
    Rec "nobody accepts | state", CStr(Cli.object.State)
    mReject = False
    ShutAll
    Cli.object.Connect "localhost", 1
    Rec "state after connect by name", CStr(Cli.object.State)
    Cli.object.Close
End Sub

' Sends that follow each other, and a connection that ends with data on it.
Private Sub Ends()
    Dim V As Variant
    On Error Resume Next
    Join
    mEvents = ""
    Cli.object.SendData "one"
    Cli.object.SendData "three"
    Pause 0.2
    Rec "two sends | client", OnlyOf("client")
    Rec "two sends | bytes", CStr(Srv.object.BytesReceived)
    Srv.object.GetData V, vbString, 2
    Rec "part | left", CStr(Srv.object.BytesReceived)
    mEvents = ""
    Pause 0.1
    Rec "part | events", mEvents
    Cli.object.Close
    WaitState Srv.object, 8
    Pause 0.1
    Rec "peer closed | events", mEvents
    Rec "peer closed | state, bytes", Srv.object.State & ", " & _
        Srv.object.BytesReceived
    Err.Clear
    V = Empty
    Srv.object.GetData V, vbString
    Rec "peer closed | read", Ev(Err.Number) & ", " & Fmt(V)
    Err.Clear
    Srv.object.SendData "x"
    Rec "peer closed | send", Ev(Err.Number) & ", " & Err.Description
    Srv.object.Close
    Err.Clear
    Srv.object.GetData V
    Rec "closed | read", Ev(Err.Number)
    Join
    mEvents = ""
    Cli.object.SendData "bye"
    Cli.object.Close
    WaitState Srv.object, 8
    Pause 0.1
    Rec "send and close | client", OnlyOf("client")
    Rec "send and close | bytes", CStr(Srv.object.BytesReceived)
End Sub

Private Function OnlyOf(ByVal Who As String) As String
    Dim P As Variant
    For Each P In Split(mEvents, "[")
        If Left$(P, Len(Who)) = Who Then OnlyOf = OnlyOf & "[" & P
    Next P
End Function

Private Sub Fails(ByVal Label As String, ByVal Host As String, _
        ByVal Port As Long)
    Dim T As Single
    On Error Resume Next
    ShutAll
    mEvents = ""
    Cli.object.Connect Host, Port
    If Err.Number <> 0 Then
        Rec Label & " | connect", Ev(Err.Number) & ", " & Err.Description
        Exit Sub
    End If
    T = Timer
    Do While InStr(mEvents, "Error") = 0 And Timer - T < 20 And Timer >= T
        DoEvents
    Loop
    Rec Label & " | state", CStr(Cli.object.State)
    Rec Label & " | event", mEvents
    Rec Label & " | address", Cli.object.RemoteHostIP
End Sub

Private Sub Failures()
    Dim P As Long
    On Error Resume Next
    ' A port that was free a moment ago refuses a connection.
    Lst.object.Bind 0, "127.0.0.1"
    P = Lst.object.LocalPort
    Lst.object.Close
    Fails "refused", "127.0.0.1", P
    Fails "unknown name", "no-such-host.invalid", 80
    ShutAll
    Lst.object.Bind 0, "127.0.0.1"
    Lst.object.Listen
    Err.Clear
    Lst.object.Listen
    Rec "listen twice", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Srv.object.Bind Lst.object.LocalPort, "127.0.0.1"
    Rec "port in use", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Lst.object.LocalPort = 5
    Rec "local port while open", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Lst.object.Protocol = 1
    Rec "protocol while open", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Lst.object.RemoteHost = "x"
    Rec "remote host while open", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Lst.object.RemotePort = 5
    Rec "remote port while open", Ev(Err.Number) & ", " & Err.Description
    Err.Clear
    Lst.object.SendData "x"
    Rec "send while listening", Ev(Err.Number) & ", " & Err.Description
End Sub

Private Sub Datagrams()
    Dim V As Variant
    Dim B() As Byte
    ShutAll
    On Error Resume Next
    Srv.object.Protocol = 1
    Cli.object.Protocol = 1
    Srv.object.Bind 0, "127.0.0.1"
    Cli.object.Bind 0, "127.0.0.1"
    Rec "state", CStr(Srv.object.State)
    Cli.object.RemoteHost = "127.0.0.1"
    Cli.object.RemotePort = Srv.object.LocalPort
    ReDim B(2)
    B(0) = 1: B(1) = 0: B(2) = 255
    Datagram "not read", 0, B, "second"
    Datagram "read", 8209, B, "second"
    Datagram "read as text", 8, B, "second"
    Datagram "two bytes read", -2, B, "second"
    Datagram "a byte read", 17, B, "second"
    Rec "remote", Srv.object.RemoteHost & ", " & Srv.object.RemoteHostIP & _
        ", " & (Srv.object.RemotePort = Cli.object.LocalPort)
End Sub

' Two datagrams, one after the other. `Take` is what the handler reads: no
' bytes, a type, or (below 0) at most that many bytes.
Private Sub Datagram(ByVal Label As String, ByVal Take As Long, _
        ByRef B() As Byte, ByVal Text As String)
    Dim V As Variant
    On Error Resume Next
    mTake = Take
    mEvents = ""
    Err.Clear
    Cli.object.SendData B
    Pause 0.1
    Rec Label & " | first", Ev(Err.Number) & ", " & mEvents & ", left " & _
        Srv.object.BytesReceived
    mEvents = ""
    Cli.object.SendData (Text)
    Pause 0.1
    Rec Label & " | second", mEvents & ", left " & Srv.object.BytesReceived
    Err.Clear
    Srv.object.GetData V
    Rec Label & " | after", Ev(Err.Number) & ", " & Fmt(V)
End Sub

Private Function Arguments(ByVal Info As EventInfo) As String
    Dim P As EventParameter
    For Each P In Info.EventParameters
        Arguments = Arguments & " " & P.Name & "=" & P.Value
    Next P
End Function

Private Sub Lst_ObjectEvent(Info As EventInfo)
    If Info.Name = "ConnectionRequest" Then
        mEvents = mEvents & "[listener ConnectionRequest]"
        If Not mReject Then
            Srv.object.Close
            Srv.object.Accept Info.EventParameters(0).Value
            mEvents = mEvents & "[accepted " & Srv.object.State & "]"
        End If
    Else
        mEvents = mEvents & "[listener " & Info.Name & Arguments(Info) & "]"
    End If
End Sub

Private Sub Srv_ObjectEvent(Info As EventInfo)
    Dim V As Variant
    On Error Resume Next
    If Info.Name = "DataArrival" Then
        If mGroup = "progress" Then
            mArrived = mArrived + Srv.object.BytesReceived
            Srv.object.GetData V, vbArray + vbByte
            Exit Sub
        End If
    End If
    mEvents = mEvents & "[server " & Info.Name & Arguments(Info) & "]"
    If mGroup <> "udp" Or Info.Name <> "DataArrival" Or mTake = 0 Then Exit Sub
    If mTake > 0 Then
        Srv.object.GetData V, mTake
    Else
        Srv.object.GetData V, vbArray + vbByte, -mTake
    End If
    mEvents = mEvents & "[got " & Ev(Err.Number) & Err.Description & " " & Fmt(V) & "]"
End Sub

Private Sub Cli_ObjectEvent(Info As EventInfo)
    Select Case Info.Name
        Case "SendProgress"
            mCalls = mCalls + 1
            mSent = mSent + Info.EventParameters(0).Value
        Case "SendComplete"
            mComplete = mComplete + 1
    End Select
    mEvents = mEvents & "[client " & Info.Name & Arguments(Info) & " state " _
        & Cli.object.State & "]"
End Sub
