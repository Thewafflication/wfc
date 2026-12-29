VERSION 5.00
Begin VB.Form frmProbe 
   Caption         =   "Control probe 11"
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

' The sockets of Winsock: their options and handles, ports and addresses that
' are in use or out of range, datagrams, and controls that no form holds.
' Only the loopback address is used. The controls are made with Controls.Add,
' so the project references no OCX. The command line may name one group.

Private Declare Function getsockopt Lib "ws2_32.dll" (ByVal S As Long, ByVal Level As Long, ByVal Name As Long, Value As Any, Length As Long) As Long
Private Declare Function OpenSocket Lib "ws2_32.dll" Alias "socket" (ByVal Family As Long, ByVal Kind As Long, ByVal Protocol As Long) As Long
Private Declare Function closesocket Lib "ws2_32.dll" (ByVal S As Long) As Long

Private WithEvents Lst As VBControlExtender
Private WithEvents Srv As VBControlExtender
Private WithEvents Cli As VBControlExtender
Private mGroup As String
Private mEvents As String
Private mRequest As Long
Private mPort As Long
Private mCaller As String

Private Sub Form_Load()
    Me.Show
    DoEvents
    RunGroup "options"
    RunGroup "handle"
    RunGroup "ports"
    RunGroup "bind"
    RunGroup "use"
    RunGroup "udp"
    RunGroup "methods"
    RunGroup "peer"
    Unload Me
End Sub

Private Sub RunGroup(ByVal Name As String)
    If Len(Command$) > 0 And Command$ <> Name Then Exit Sub
    mGroup = Name
    ' New controls for each group: they keep RemoteHostIP.
    Set Lst = Make("wsListen" & Name)
    Set Srv = Make("wsServer" & Name)
    Set Cli = Make("wsClient" & Name)
    Select Case Name
        Case "options": Options
        Case "handle": Handles
        Case "ports": Ports
        Case "bind": Binds
        Case "use": InUse
        Case "udp": Datagrams
        Case "methods": Methods
        Case "peer": Peers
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

Private Function Arguments(ByVal Info As EventInfo) As String
    Dim P As EventParameter
    For Each P In Info.EventParameters
        Arguments = Arguments & " " & P.Name & "=" & P.Value
    Next P
End Function

' The outcome of the statement before.
Private Function Done() As String
    Done = Ev(Err.Number)
    If Err.Number <> 0 Then Done = Done & " (" & Err.Description & ")"
    Err.Clear
End Function

' An option as a number; "default" when a new socket has the same value.
Private Function Opt(ByVal S As Long, ByVal Level As Long, ByVal Name As Long, ByVal Udp As Boolean) As String
    Dim V As Long
    Dim W As Long
    Dim N As Long
    Dim F As Long
    N = 4
    If getsockopt(S, Level, Name, V, N) <> 0 Then
        Opt = "none"
        Exit Function
    End If
    If N = 1 Then V = V And 255
    F = OpenSocket(2, IIf(Udp, 2, 1), IIf(Udp, 17, 6))
    N = 4
    getsockopt F, Level, Name, W, N
    If N = 1 Then W = W And 255
    closesocket F
    If V = W Then Opt = "default" Else Opt = CStr(V)
End Function

Private Sub OptionsOf(ByVal Label As String, ByVal C As Object, ByVal Udp As Boolean)
    Dim S As Long
    S = C.SocketHandle
    Rec Label, "reuse " & Opt(S, 65535, 4, Udp) & _
        ", exclusive " & Opt(S, 65535, -5, Udp) & _
        ", keepalive " & Opt(S, 65535, 8, Udp) & _
        ", broadcast " & Opt(S, 65535, 32, Udp) & _
        ", linger " & Opt(S, 65535, 128, Udp) & _
        ", dontlinger " & Opt(S, 65535, -129, Udp) & _
        ", oobinline " & Opt(S, 65535, 256, Udp) & _
        ", sndbuf " & Opt(S, 65535, 4097, Udp) & _
        ", rcvbuf " & Opt(S, 65535, 4098, Udp) & _
        ", nodelay " & Opt(S, 6, 1, Udp) & _
        ", ttl " & Opt(S, 0, 4, Udp)
End Sub

Private Sub Options()
    On Error Resume Next
    Lst.object.Bind 0, "127.0.0.1"
    OptionsOf "tcp bound", Lst.object, False
    ShutAll
    Join
    OptionsOf "listening", Lst.object, False
    OptionsOf "client", Cli.object, False
    OptionsOf "accepted", Srv.object, False
    ShutAll
    Srv.object.Protocol = 1
    Srv.object.Bind 0, "127.0.0.1"
    OptionsOf "udp bound", Srv.object, True
    Cli.object.Protocol = 1
    Cli.object.RemoteHost = "127.0.0.1"
    Cli.object.RemotePort = Srv.object.LocalPort
    Cli.object.SendData "a"
    OptionsOf "udp sent", Cli.object, True
    ShutAll
    Cli.object.Protocol = 0
    Srv.object.Protocol = 0
End Sub

Private Function Known(ByVal H As Long) As String
    If H = 0 Or H = -1 Then Known = CStr(H) Else Known = "a handle"
End Function

Private Sub Handles()
    Dim H As Long
    On Error Resume Next
    Rec "closed", Known(Lst.object.SocketHandle)
    Lst.object.Bind 0, "127.0.0.1"
    H = Lst.object.SocketHandle
    Rec "bound", Known(H)
    Lst.object.Listen
    Rec "listening, the same", CStr(H = Lst.object.SocketHandle)
    Cli.object.Connect "127.0.0.1", Lst.object.LocalPort
    Rec "connecting", Known(Cli.object.SocketHandle)
    WaitState Cli.object, 7
    WaitState Srv.object, 7
    Rec "connected", Known(Cli.object.SocketHandle)
    Rec "accepted, the request", CStr(Srv.object.SocketHandle = mRequest)
    Srv.object.Close
    Rec "accepted and closed", Known(Srv.object.SocketHandle)
    WaitState Cli.object, 8
    Rec "peer closed", Known(Cli.object.SocketHandle)
    ShutAll
    Rec "all closed", Known(Cli.object.SocketHandle) & ", " & Known(Lst.object.SocketHandle)
    Cli.object.Connect "127.0.0.1", 1
    WaitState Cli.object, 9
    Rec "refused", Known(Cli.object.SocketHandle) & ", state " & Cli.object.State
    Cli.object.Connect "127.0.0.1", 1
    Rec "connect in state 9", Done
End Sub

' Values of LocalPort, RemotePort and the arguments.
Private Sub Ports()
    Dim K As Variant
    On Error Resume Next
    For Each K In Array(-1, 0, 65535, 65536, 70000, "80", "x", "", Empty, Null, 80.5)
        Cli.object.LocalPort = 5
        Err.Clear
        Cli.object.LocalPort = K
        Rec "LocalPort " & TypeName(K) & " " & K, Done & " " & Cli.object.LocalPort
        Cli.object.RemotePort = 5
        Err.Clear
        Cli.object.RemotePort = K
        Rec "RemotePort " & TypeName(K) & " " & K, Done & " " & Cli.object.RemotePort
    Next K
    Cli.object.LocalPort = 0
    For Each K In Array(-1, 0, 65536, 70000, "x", "", Empty, Null)
        Cli.object.RemotePort = 5
        Err.Clear
        Cli.object.Connect "127.0.0.1", K
        Rec "Connect " & TypeName(K) & " " & K, Done & " state " & Cli.object.State & " port " & Cli.object.RemotePort
        Cli.object.Close
        DoEvents
    Next K
    For Each K In Array(1, "", Empty, Null)
        Cli.object.RemoteHost = "127.0.0.1"
        Err.Clear
        Cli.object.RemotePort = 1
        Cli.object.Connect K
        Rec "Connect host " & TypeName(K) & " " & K, Done & " host " & Cli.object.RemoteHost
        Cli.object.Close
        DoEvents
    Next K
    ' What follows when the call was accepted.
    Rec "RemoteHostIP at first", Cli.object.RemoteHostIP & "."
    For Each K In Array("", 1, "256.1.1.1", "127.1", "0.0.0.0")
        mEvents = ""
        Cli.object.Connect K, 1
        Rec "Connect to '" & K & "'", Done & " state " & Cli.object.State
        WaitState Cli.object, 9
        Rec "Connect to '" & K & "', later", "state " & Cli.object.State & ", ip " & Cli.object.RemoteHostIP & " " & mEvents
        Cli.object.Close
    Next K
    Cli.object.RemotePort = 0
    Cli.object.RemoteHost = ""
End Sub

Private Sub Bind1(ByVal Label As String, ByVal Port As Variant, ByVal Address As Variant)
    On Error Resume Next
    Lst.object.LocalPort = 0
    Err.Clear
    Lst.object.Bind Port, Address
    Rec Label, Done & " state " & Lst.object.State & ", port " & IIf(Lst.object.LocalPort > 0, "given", Lst.object.LocalPort) & ", handle " & Known(Lst.object.SocketHandle)
    Lst.object.Close
End Sub

Private Sub Binds()
    Dim P As Long
    On Error Resume Next
    Bind1 "any", 0, ""
    Bind1 "address", 0, "127.0.0.1"
    Bind1 "another loopback address", 0, "127.0.0.2"
    Bind1 "an address elsewhere", 0, "192.0.2.1"
    Bind1 "localhost", 0, "localhost"
    Bind1 "a text", 0, "not an address"
    Bind1 "a number", 0, 5
    Bind1 "no address", 0, Empty
    Bind1 "port -1", -1, "127.0.0.1"
    Bind1 "port 65536", 65536, "127.0.0.1"
    Bind1 "port text", "x", "127.0.0.1"
    Bind1 "port empty", Empty, "127.0.0.1"
    Lst.object.Bind
    Rec "no arguments", Done & " state " & Lst.object.State & ", port " & (Lst.object.LocalPort > 0)
    P = Lst.object.LocalPort
    Lst.object.Bind
    Rec "again", Done & " state " & Lst.object.State & ", port " & (Lst.object.LocalPort = P)
    Lst.object.Close
    Rec "LocalPort after Close", CStr(Lst.object.LocalPort)
    Lst.object.Bind 0, "127.0.0.1"
    P = Lst.object.LocalPort
    Lst.object.Close
    Lst.object.Bind P, "127.0.0.1"
    Rec "a port that was given", Done & " " & (Lst.object.LocalPort = P)
    Lst.object.Close
    Rec "LocalPort after Close", CStr(Lst.object.LocalPort = P)
    Lst.object.LocalPort = 0
End Sub

' Two sockets on one port.
Private Sub InUse1(ByVal Label As String, ByVal Protocol As Long, ByVal First As String, ByVal Second As String)
    Dim P As Long
    On Error Resume Next
    Lst.object.Protocol = Protocol
    Srv.object.Protocol = Protocol
    Lst.object.Bind 0, First
    P = Lst.object.LocalPort
    Err.Clear
    Srv.object.Bind P, Second
    Rec Label & " | bind", Done & " state " & Srv.object.State & ", port " & (Srv.object.LocalPort = P) & ", handle " & Known(Srv.object.SocketHandle)
    Srv.object.Bind 0, Second
    Rec Label & " | bind another", Done & " state " & Srv.object.State
    ShutAll
    Srv.object.LocalPort = 0
    Lst.object.LocalPort = 0
    Lst.object.Protocol = 0
    Srv.object.Protocol = 0
End Sub

Private Sub InUse()
    Dim P As Long
    On Error Resume Next
    InUse1 "tcp, one address", 0, "127.0.0.1", "127.0.0.1"
    InUse1 "tcp, two addresses", 0, "127.0.0.1", "127.0.0.2"
    InUse1 "tcp, any and one", 0, "", "127.0.0.1"
    InUse1 "tcp, one and any", 0, "127.0.0.1", ""
    InUse1 "udp, one address", 1, "127.0.0.1", "127.0.0.1"
    InUse1 "udp, any and one", 1, "", "127.0.0.1"
    Lst.object.Bind 0, "127.0.0.1"
    P = Lst.object.LocalPort
    Srv.object.LocalPort = P
    Srv.object.Bind , "127.0.0.1"
    Rec "by LocalPort | bind", Done & " state " & Srv.object.State
    Srv.object.Close
    Lst.object.Listen
    Cli.object.LocalPort = P
    Cli.object.Connect "127.0.0.1", P
    Rec "connect from that port", Done & " state " & Cli.object.State
    ShutAll
    Cli.object.LocalPort = 0
    Srv.object.LocalPort = 0
    ' The port of a connection that was closed a moment ago.
    Join
    P = Lst.object.LocalPort
    Srv.object.Close
    ShutAll
    Lst.object.Bind P, "127.0.0.1"
    Rec "listen again", Done & " state " & Lst.object.State
    Lst.object.Listen
    Rec "listen again, Listen", Done & " state " & Lst.object.State
    Lst.object.Close
    Lst.object.LocalPort = 0
End Sub

Private Sub UdpSend(ByVal Label As String, ByVal Host As String, ByVal Port As Long, ByVal Size As Long)
    Dim T As Single
    On Error Resume Next
    mEvents = ""
    Cli.object.RemoteHost = Host
    Cli.object.RemotePort = Port
    Err.Clear
    Cli.object.SendData String$(Size, "a")
    Rec Label, Done & " state " & Cli.object.State
    T = Timer
    Do While Len(mEvents) = 0 And Timer - T < 0.3 And Timer >= T
        DoEvents
    Loop
    Rec Label & " | events", mEvents
End Sub

Private Sub Datagrams()
    Dim P As Long
    On Error Resume Next
    Srv.object.Protocol = 1
    Cli.object.Protocol = 1
    Srv.object.Listen
    Rec "Listen when closed", Done & " state " & Srv.object.State
    Srv.object.Close
    Srv.object.Bind 0, "127.0.0.1"
    P = Srv.object.LocalPort
    Srv.object.Listen
    Rec "Listen", Done & " state " & Srv.object.State
    Srv.object.Accept 5
    Rec "Accept", Done & " state " & Srv.object.State
    Rec "RemoteHostIP at first", Cli.object.RemoteHostIP & "."
    UdpSend "to the server", "127.0.0.1", P, 3
    Rec "RemoteHostIP after a send", Cli.object.RemoteHostIP & "."
    Rec "LocalPort after a send", CStr(Cli.object.LocalPort > 0)
    UdpSend "by name", "localhost", P, 3
    Rec "RemoteHostIP after a send by name", Cli.object.RemoteHostIP & "."
    UdpSend "no port", "127.0.0.1", 0, 3
    UdpSend "no host", "", P, 3
    UdpSend "a name nobody has", "nobody.invalid", P, 3
    UdpSend "nothing", "127.0.0.1", P, 0
    UdpSend "60000 bytes", "127.0.0.1", P, 60000
    UdpSend "65507 bytes", "127.0.0.1", P, 65507
    UdpSend "65508 bytes", "127.0.0.1", P, 65508
    UdpSend "after it", "127.0.0.1", P, 3
    UdpSend "a closed port", "127.0.0.1", 1, 3
    UdpSend "after that", "127.0.0.1", P, 3
    Cli.object.Close
    Rec "Close", Done & " state " & Cli.object.State
    Cli.object.Connect "127.0.0.1", P
    Rec "Connect", Done & " state " & Cli.object.State & ", host " & Cli.object.RemoteHost & ", handle " & Known(Cli.object.SocketHandle) & ", port " & (Cli.object.LocalPort > 0) & ", ip " & Cli.object.RemoteHostIP
    Pause 0.1
    Rec "Connect, later", "state " & Cli.object.State
    mEvents = ""
    Cli.object.SendData "abc"
    Rec "send after Connect", Done
    Pause 0.1
    Rec "send after Connect | events", mEvents
    Cli.object.RemotePort = 1
    Rec "RemotePort while open", Done
    Cli.object.Connect "127.0.0.1", P
    Rec "Connect again", Done & " state " & Cli.object.State
    Cli.object.Close
    Cli.object.Connect "localhost", P
    Rec "Connect by name", Done & " state " & Cli.object.State
    Pause 0.3
    Rec "Connect by name, later", "state " & Cli.object.State & ", ip " & Cli.object.RemoteHostIP
    Cli.object.Close
    Cli.object.Connect "nobody.invalid", P
    Rec "Connect to nobody", Done & " state " & Cli.object.State & ", ip " & Cli.object.RemoteHostIP
    Pause 0.5
    Rec "Connect to nobody, later", "state " & Cli.object.State
    Cli.object.Close
    Cli.object.Connect "127.0.0.1", 0
    Rec "Connect to port 0", Done & " state " & Cli.object.State
    Cli.object.Close
    Cli.object.Connect "", P
    Rec "Connect to no host", Done & " state " & Cli.object.State
    Cli.object.Close
    UdpSend "nothing to no host, closed", "", P, 0
    UdpSend "nothing to no host, open", "", P, 0
    UdpSend "something to no host after it", "", P, 3
    Cli.object.Close
    UdpSend "something to no host, closed", "", P, 3
    Cli.object.Close
    UdpSend "nothing to a name nobody has", "nobody.invalid", P, 0
    Cli.object.Close
    Cli.object.LocalPort = 0
    ShutAll
    Cli.object.Protocol = 0
    Srv.object.Protocol = 0
End Sub

' Methods in states that do not allow them, and the wrong number of arguments.
Private Sub Methods()
    Dim V As Variant
    On Error Resume Next
    Lst.object.Close
    Rec "Close when closed", Done
    Lst.object.Protocol = 2
    Rec "Protocol 2", Done & " " & Lst.object.Protocol
    Lst.object.Protocol = -1
    Rec "Protocol -1", Done & " " & Lst.object.Protocol
    Lst.object.Protocol = "1"
    Rec "Protocol text", Done & " " & Lst.object.Protocol
    Lst.object.Protocol = 0
    Join
    Cli.object.Connect "127.0.0.1", 1
    Rec "Connect when connected", Done
    Cli.object.Bind 0
    Rec "Bind when connected", Done
    Cli.object.Listen
    Rec "Listen when connected", Done
    Cli.object.Accept mRequest
    Rec "Accept when connected", Done
    Lst.object.GetData V
    Rec "GetData when listening", Done
    Cli.object.SendData
    Rec "SendData without data", Done
    Cli.object.GetData
    Rec "GetData without a variable", Done
    Cli.object.Accept
    Rec "Accept without a request", Done
    Cli.object.State = 1
    Rec "State is set", Done
    Cli.object.BytesReceived = 1
    Rec "BytesReceived is set", Done
    Cli.object.LocalIP = "x"
    Rec "LocalIP is set", Done
    Cli.object.Nothing1
    Rec "an unknown member", Done
    Lst.object.Close
    Cli.object.SendData "abc"
    Pause 0.1
    Rec "the listener closed", Done & " " & Srv.object.BytesReceived
    Srv.object.Close
    WaitState Cli.object, 8
    Cli.object.Listen
    Rec "Listen when closing", Done & " state " & Cli.object.State
    Cli.object.Close
    Cli.object.Connect "127.0.0.1", 1
    Cli.object.Listen
    Rec "Listen when connecting", Done & " state " & Cli.object.State
    WaitState Cli.object, 9
    Cli.object.Listen
    Rec "Listen after an error", Done & " state " & Cli.object.State
    Cli.object.SendData "a"
    Rec "SendData after an error", Done
    Rec "LocalPort after an error", CStr(Cli.object.LocalPort > 0)
    Cli.object.Close
    Cli.object.Connect "localhost", 1
    Cli.object.Listen
    Rec "Listen when resolving", Done & " state " & Cli.object.State
    Cli.object.Close
    Cli.object.Accept "x"
    Rec "Accept a text", Done
    Cli.object.Accept 0
    Rec "Accept 0", Done
    Cli.object.SendData "a", 2
    Rec "SendData with two arguments", Done
    Cli.object.Listen 1
    Rec "Listen with an argument", Done
    Cli.object.Connect "127.0.0.1", 1, 2
    Rec "Connect with three arguments", Done & " state " & Cli.object.State
    Cli.object.Close
    Cli.object.Connect "127.0.0.1", 1
    Cli.object.Close
    mEvents = ""
    Pause 0.2
    Rec "closed while connecting", "state " & Cli.object.State & " " & mEvents
    Srv.object.Accept mRequest
    Rec "Accept an old request", Done & " state " & Srv.object.State
End Sub

Private Sub Argument1(ByVal Label As String, ByVal Kind As Variant, ByVal Most As Variant)
    Dim V As Variant
    On Error Resume Next
    Cli.object.SendData "abcd"
    Pause 0.05
    V = "x"
    Srv.object.PeekData V, Kind, Most
    Rec Label, Done & " " & TypeName(V) & " " & Len(V)
    Srv.object.GetData V, vbString
End Sub

' What each end tells of the other, and the port of a client.
Private Sub Peers()
    Dim P As Long
    On Error Resume Next
    Join
    Rec "in ConnectionRequest", mCaller
    Rec "client port is the request's", CStr(mPort = Cli.object.LocalPort)
    Rec "listener afterwards", Lst.object.RemoteHost & ", " & Lst.object.RemoteHostIP & ", " & (Lst.object.RemotePort = mPort)
    Rec "server", Srv.object.RemoteHost & ", " & Srv.object.RemoteHostIP & ", " & (Srv.object.RemotePort = mPort)
    Rec "client", Cli.object.RemoteHost & ", " & Cli.object.RemoteHostIP
    Argument1 "type text number", "8", 4
    Argument1 "type text", "x", 4
    Argument1 "type null", Null, 4
    Argument1 "type empty", Empty, 4
    Argument1 "type double", 8.2, 4
    Argument1 "most text number", 8, "3"
    Argument1 "most text", 8, "x"
    Argument1 "most null", 8, Null
    Argument1 "most empty", 8, Empty
    Cli.object.Close
    Rec "client closed", Cli.object.RemoteHost & ", " & Cli.object.RemoteHostIP & ", " & (Cli.object.RemotePort = Lst.object.LocalPort)
    Srv.object.Close
    Rec "server closed", Srv.object.RemoteHost & ", " & Srv.object.RemoteHostIP & ", " & (Srv.object.RemotePort = mPort) & ", " & (Srv.object.LocalPort = Lst.object.LocalPort)
    ' A client with a port of its own.
    ShutAll
    Srv.object.Bind 0, "127.0.0.1"
    P = Srv.object.LocalPort
    ShutAll
    Lst.object.Bind 0, "127.0.0.1"
    Lst.object.Listen
    Cli.object.LocalPort = P
    mEvents = ""
    Cli.object.Connect "127.0.0.1", Lst.object.LocalPort
    Rec "client with LocalPort", Done & " state " & Cli.object.State
    WaitState Cli.object, 7
    Pause 0.05
    Rec "client with LocalPort, later", "state " & Cli.object.State & ", its port " & (Cli.object.LocalPort = P) & ", told " & (mPort = P)
    ' The port of the listener, at every address.
    ShutAll
    Srv.object.Bind 0
    Cli.object.LocalPort = Srv.object.LocalPort
    Srv.object.Listen
    mEvents = ""
    Cli.object.Connect "127.0.0.1", Srv.object.LocalPort
    Rec "client with a port in use", Done & " state " & Cli.object.State & ", handle " & Known(Cli.object.SocketHandle)
    Pause 0.3
    Rec "client with a port in use, later", "state " & Cli.object.State & " " & mEvents
End Sub

Private Sub Lst_ObjectEvent(Info As EventInfo)
    If Info.Name = "ConnectionRequest" Then
        mPort = Lst.object.RemotePort
        mCaller = Lst.object.RemoteHost & ", " & Lst.object.RemoteHostIP & ", state " & Lst.object.State & ", port " & (mPort > 0)
        mRequest = Info.EventParameters(0).Value
        Srv.object.Close
        Srv.object.Accept mRequest
    End If
End Sub

Private Sub Srv_ObjectEvent(Info As EventInfo)
    Dim V As Variant
    On Error Resume Next
    mEvents = mEvents & "[server " & Info.Name & Arguments(Info) & "]"
    If mGroup = "udp" And Info.Name = "DataArrival" Then Srv.object.GetData V, vbString
End Sub

Private Sub Cli_ObjectEvent(Info As EventInfo)
    Dim V As Variant
    On Error Resume Next
    If Info.Name = "Error" Then
        mEvents = mEvents & "[client Error " & Info.EventParameters(0).Value & "]"
    Else
        mEvents = mEvents & "[client " & Info.Name & Arguments(Info) & "]"
    End If
    If mGroup = "udp" And Info.Name = "DataArrival" Then
        Cli.object.GetData V, vbString
        mEvents = mEvents & "[got " & Done & " " & Len(V) & "]"
    End If
End Sub
