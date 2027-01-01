VERSION 5.00
Begin VB.Form frmProbe 
   Caption         =   "Control probe 10"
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

' The clips, the playing and the mouse of an Animation.
' The control is made with Controls.Add, so the project references no OCX.
' Every frame of the clips has a color of its own (make_clips.py): what the
' control shows is read from its window. The clicks are window messages.

Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Type POINTAPI
    X As Long
    Y As Long
End Type

Private Declare Function PostMessageA Lib "user32" (ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetWindow Lib "user32" (ByVal hWnd As Long, ByVal Cmd As Long) As Long
Private Declare Function GetClientRect Lib "user32" (ByVal hWnd As Long, R As RECT) As Long
Private Declare Function GetWindowRect Lib "user32" (ByVal hWnd As Long, R As RECT) As Long
Private Declare Function IsWindowVisible Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function GetDC Lib "user32" (ByVal hWnd As Long) As Long
Private Declare Function RedrawWindow Lib "user32" (ByVal hWnd As Long, ByVal Update As Long, ByVal Region As Long, ByVal Flags As Long) As Long
Private Declare Function ReleaseDC Lib "user32" (ByVal hWnd As Long, ByVal hDC As Long) As Long
Private Declare Function GetPixel Lib "gdi32" (ByVal hDC As Long, ByVal X As Long, ByVal Y As Long) As Long
Private Declare Function SetWindowPos Lib "user32" (ByVal hWnd As Long, ByVal After As Long, ByVal X As Long, ByVal Y As Long, ByVal W As Long, ByVal H As Long, ByVal Flags As Long) As Long
Private Declare Function ClientToScreen Lib "user32" (ByVal hWnd As Long, P As POINTAPI) As Long
Private Declare Function SendMessageA Lib "user32" (ByVal hWnd As Long, ByVal Msg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private Declare Function GetTickCount Lib "kernel32" () As Long
Private Declare Sub Sleep Lib "kernel32" (ByVal Milliseconds As Long)

Private WithEvents An As VBControlExtender
Private mGroup As String
Private mEvents As String
Private mText As String
Private mX As Long
Private mY As Long

Private Sub Form_Load()
    Me.Show
    ' On top of every window: what covers the form would cover the clip.
    SetWindowPos Me.hWnd, -1, 0, 0, 0, 0, 19
    DoEvents
    RunGroup "open"
    RunGroup "play"
    RunGroup "arguments"
    RunGroup "stop"
    RunGroup "auto"
    RunGroup "look"
    RunGroup "mouse"
    Unload Me
End Sub

Private Sub RunGroup(ByVal Name As String)
    If Len(Command$) > 0 And Command$ <> Name Then Exit Sub
    mGroup = Name
    Select Case Name
        Case "open": Opens
        Case "play": Plays
        Case "arguments": Argument
        Case "stop": Stops
        Case "auto": Autos
        Case "look": Looks
        Case "mouse": Mouses
    End Select
    Drop
End Sub

Private Sub Rec(ByVal Label As String, ByVal Answer As String)
    Dim F As Integer
    F = FreeFile
    Open App.Path & "\control-probe.txt" For Append As #F
    Print #F, mGroup & " | " & Label & " = " & Answer
    Close #F
End Sub

Private Sub NewClip()
    Drop
    On Error Resume Next
    Licenses.Add "MSComCtl2.Animation.2"
    Err.Clear
    Set An = Me.Controls.Add("MSComCtl2.Animation.2", "anOne")
    If Err.Number <> 0 Then Rec "make Animation", "err" & Err.Number
    An.Move 300, 300, 1200, 900
    An.Visible = True
    mX = 20
    mY = 15
    DoEvents
    Err.Clear
    Took
End Sub

Private Sub Drop()
    On Error Resume Next
    Set An = Nothing
    Me.Controls.Remove "anOne"
    DoEvents
End Sub

Private Function Took() As String
    Took = "[" & mEvents & "]"
    mEvents = ""
End Function

' The error of the statement before.
Private Function Ev() As String
    Dim E As Long
    Dim T As String
    E = Err.Number
    T = Err.Description
    Err.Clear
    If E = 0 Then Ev = "ok" Else Ev = "err" & E & " (" & T & ")"
End Function

Private Function ClipFile(ByVal FileName As String) As String
    ClipFile = App.Path & "\clips\" & FileName
End Function

' The window that draws the clip.
Private Function Screen1() As Long
    Dim H As Long
    Screen1 = An.object.hWnd
    H = GetWindow(Screen1, 5)
    If H <> 0 Then Screen1 = H
End Function

Private Function ColorName(ByVal C As Long) As String
    If C = &HFF00FF Then
        ColorName = "field"
    ElseIf (C And &HFFFF00) = &H28C800 Then
        ColorName = CStr(((C And &HFF) - 20) \ 20)
    ElseIf C = &HFFFFFFFF Then
        ColorName = "none"
    Else
        ColorName = "#" & Right$("00000" & Hex$(C), 6)
    End If
End Function

' The color at a pixel of the control: of the clip's own window where there is
' one, or of the control behind it.
Private Function PixelColor(ByVal X As Long, ByVal Y As Long) As Long
    Dim C As RECT
    Dim Tries As Integer
    PixelColor = PixelNow(X, Y)
    Do While PixelColor = -1 And Tries < 40
        GetClientRect An.object.hWnd, C
        If X >= C.Right Or Y >= C.Bottom Then Exit Do
        ' Another window covers the place: back on top, and look again.
        SetWindowPos Me.hWnd, -1, 0, 0, 0, 0, 19
        Sleep 25
        DoEvents
        PixelColor = PixelNow(X, Y)
        Tries = Tries + 1
    Loop
End Function

Private Function PixelNow(ByVal X As Long, ByVal Y As Long) As Long
    Dim H As Long
    Dim DC As Long
    Dim A As RECT
    Dim B As RECT
    H = Screen1
    PixelNow = -1
    If H <> An.object.hWnd And IsWindowVisible(H) <> 0 Then
        GetWindowRect An.object.hWnd, A
        GetWindowRect H, B
        DC = GetDC(H)
        PixelNow = GetPixel(DC, X - (B.Left - A.Left), Y - (B.Top - A.Top))
        ReleaseDC H, DC
    End If
    If PixelNow = -1 Then
        H = An.object.hWnd
        DC = GetDC(H)
        PixelNow = GetPixel(DC, X, Y)
        ReleaseDC H, DC
    End If
End Function

Private Function Pixel(ByVal X As Long, ByVal Y As Long) As String
    Pixel = ColorName(PixelColor(X, Y))
End Function

' The frame shown a moment later.
Private Function Shown() As String
    Dim Since As Long
    Since = GetTickCount
    Do
        DoEvents
        Sleep 5
    Loop While GetTickCount - Since < 60
    Shown = " " & Pixel(mX, mY)
End Function

' The frames shown from now until nothing changes for half a second, or until
' there were Most of them.
Private Function Watch(Optional ByVal Most As Long = 30) As String
    Dim Was As String
    Dim Now1 As String
    Dim Since As Long
    Dim N As Long
    Dim Looks As Long
    Since = GetTickCount
    Do
        Looks = Looks + 1
        DoEvents
        Now1 = Pixel(mX, mY)
        If Now1 <> Was Then
            Watch = Watch & " " & Now1
            Was = Now1
            Since = GetTickCount
            N = N + 1
            Looks = 0
        End If
        Sleep 5
    Loop While N < Most And (Looks < 20 Or GetTickCount - Since < 500)
    If N >= Most Then Watch = Watch & " ..."
End Function

' Whether the clip starts again from its first frame, goes on from the one it
' shows, or stands still.
Private Function Way() As String
    Dim Text As String
    Dim Parts() As String
    Dim I As Long
    Text = Trim$(Watch(5))
    Parts = Split(Text, " ")
    If UBound(Parts) = 0 Then
        Way = IIf(Parts(0) = "0", " stands at 0", " stands still")
        Exit Function
    End If
    Way = IIf(Parts(0) = "0", " from the start", " goes on")
    For I = 1 To UBound(Parts)
        If Parts(I) = "..." Then Exit For
        If CLng(Parts(I)) <> (CLng(Parts(I - 1)) + 1) Mod 8 Then Way = " jumps " & Text
    Next I
End Function

' Waits until the frame is shown (at most three seconds).
Private Sub WaitFor(ByVal Frame As String)
    Dim Since As Long
    Since = GetTickCount
    Do While Pixel(mX, mY) <> Frame And GetTickCount - Since < 3000
        DoEvents
        Sleep 5
    Loop
End Sub

' Where the block of the clip is drawn, in pixels of the control.
Private Function Place() As String
    Dim X As Long
    Dim Y As Long
    Dim L As Long
    Dim T As Long
    Dim R As Long
    Dim B As Long
    Dim C As RECT
    GetClientRect An.object.hWnd, C
    L = 9999
    T = 9999
    For Y = 0 To IIf(C.Bottom > 40, 40, C.Bottom) - 1
        For X = 0 To IIf(C.Right > 60, 60, C.Right) - 1
            If (PixelColor(X, Y) And &HFFFF00) = &H28C800 Then
                If X < L Then L = X
                If Y < T Then T = Y
                If X > R Then R = X
                If Y > B Then B = Y
            End If
        Next X
    Next Y
    If L = 9999 Then Place = "nowhere" Else Place = L & "," & T & " to " & R & "," & B
    Place = Place & " in " & C.Right & "x" & C.Bottom
End Function

Private Function Window1() As String
    Dim C As RECT
    GetClientRect An.object.hWnd, C
    Window1 = C.Right & "x" & C.Bottom
End Function

Private Sub Opens()
    Dim Names As Variant
    Dim N As Variant
    Dim E As String
    On Error Resume Next
    NewClip
    Rec "new", Shown
    Names = Array("rle.avi", "plain.avi", "true.avi", "cvid.avi", "sound.avi", "one.avi", "cut.avi", "head.avi", "empty.avi", "text.avi", "sound.wav", "missing.avi", "")
    For Each N In Names
        NewClip
        An.object.Open ClipFile(N)
        E = Ev
        Rec "Open " & N, E & Shown & Took
        An.object.Play 1
        If Err.Number = 0 Then
            Rec "Play " & N, "ok" & Watch & Took
        Else
            E = Ev
            Rec "Play " & N, E & Shown & Took
        End If
    Next N
    NewClip
    An.object.Open ""
    E = Ev
    Rec "Open nothing", E & Shown
    An.object.Open ClipFile("rle.avi")
    E = Ev
    Rec "Open after nothing", E & Shown
    An.object.Open ClipFile("missing.avi")
    E = Ev
    Rec "a missing clip after one", E & Shown & " in " & Window1
    An.object.Play 1, 2, 3
    E = Ev
    Rec "Play after the missing clip", E & Shown
    An.object.Open ClipFile("text.avi")
    E = Ev
    Rec "a text after a clip", E & Shown
    An.object.Open ClipFile("one.avi")
    E = Ev
    Rec "another clip", E & Shown
    An.object.Open ClipFile("rle.avi")
    An.object.Play
    WaitFor "3"
    Ev
    An.object.Open ClipFile("plain.avi")
    E = Ev
    Rec "another clip while playing", E & Shown
    ChDrive App.Path
    ChDir App.Path & "\clips"
    An.object.Open "rle.avi"
    E = Ev
    Rec "a relative name", E & Shown
    ChDir App.Path
    An.object.Open """" & ClipFile("rle.avi") & """"
    E = Ev
    Rec "a name in quotes", E & Shown & " in " & Window1
    An.object.Open ClipFile("rle.avi")
    An.object.Open ""
    E = Ev
    Rec "nothing after a clip", E & Shown & " in " & Window1
    An.object.Open App.Path & "\clips"
    E = Ev
    Rec "a folder", E & Shown & " in " & Window1
End Sub

Private Sub Plays()
    Dim E As String
    On Error Resume Next
    NewClip
    An.object.Play
    E = Ev
    Rec "Play without a clip", E & Shown
    An.object.Open ClipFile("rle.avi")
    Ev
    An.object.Play
    E = Ev
    Rec "Play", E & Watch(6)
    An.object.Play 1, 2, 4
    E = Ev
    Rec "Play 1, 2, 4 while playing", E & Watch
    An.object.Play 2, 2, 4
    E = Ev
    Rec "Play 2, 2, 4", E & Watch
    An.object.Play 1
    E = Ev
    Rec "Play 1", E & Watch
    An.object.Play 1, 5
    E = Ev
    Rec "Play 1, 5", E & Watch
    An.object.Play 1, , 2
    E = Ev
    Rec "Play 1, , 2", E & Watch
    An.object.Play 1, 3, 3
    E = Ev
    Rec "Play 1, 3, 3", E & Watch
    An.object.Play , 6, 7
    E = Ev
    Rec "Play , 6, 7", E & Watch(5)
    An.object.Stop
    Ev
End Sub

Private Sub TryPlay(ByVal Label As String, ByVal Times As Variant, ByVal First As Variant, ByVal Last As Variant)
    Dim E As String
    On Error Resume Next
    An.object.Play 1, 1, 1
    WaitFor "1"
    Err.Clear
    An.object.Play Times, First, Last
    If Err.Number = 0 Then
        E = "ok" & Watch(6)
    Else
        E = Ev & Shown
    End If
    Rec Label, E
    An.object.Stop
    DoEvents
    Err.Clear
End Sub

Private Sub Argument()
    On Error Resume Next
    NewClip
    An.object.Open ClipFile("rle.avi")
    TryPlay "repeat 0", 0, 2, 4
    TryPlay "repeat -1", -1, 2, 4
    TryPlay "repeat -2", -2, 2, 4
    TryPlay "repeat 1.6", 1.6, 2, 4
    TryPlay "repeat 40000", 40000, 2, 4
    TryPlay "repeat 70000", 70000, 2, 4
    TryPlay "repeat 65536", 65536, 2, 4
    TryPlay "repeat 3000000000", 3000000000#, 2, 4
    TryPlay "repeat 0.5", 0.5, 2, 4
    TryPlay "repeat text 1", "1", 2, 4
    TryPlay "repeat a word", "one", 2, 4
    TryPlay "repeat Null", Null, 2, 4
    TryPlay "repeat Empty", Empty, 2, 4
    TryPlay "repeat True", True, 2, 4
    TryPlay "start -1", 1, -1, 4
    TryPlay "start -2", 1, -2, 4
    TryPlay "start 8", 1, 8, -1
    TryPlay "start 70000", 1, 70000, -1
    TryPlay "start 65537", 1, 65537, 4
    TryPlay "start Empty", 1, Empty, 4
    TryPlay "start Null", 1, Null, 4
    TryPlay "end -1", 1, 5, -1
    TryPlay "end -2", 1, 5, -2
    TryPlay "end 8", 1, 5, 8
    TryPlay "end 100", 1, 5, 100
    TryPlay "end 70000", 1, 5, 70000
    TryPlay "end 65536", 1, 5, 65536
    TryPlay "end 65535", 1, 5, 65535
    TryPlay "end Empty", 1, 5, Empty
    TryPlay "end Null", 1, 5, Null
    TryPlay "end before start", 1, 5, 2
    TryPlay "end a word", 1, 5, "two"
End Sub

Private Sub Stops()
    Dim E As String
    On Error Resume Next
    NewClip
    An.object.Stop
    E = Ev
    Rec "Stop without a clip", E & Shown
    An.object.Close
    E = Ev
    Rec "Close without a clip", E & Shown
    An.object.Open ClipFile("rle.avi")
    Ev
    An.object.Stop
    E = Ev
    Rec "Stop before Play", E & Watch
    An.object.Play
    WaitFor "3"
    An.object.Stop
    E = Ev
    ' A clip that stopped draws its next frame when its window is painted again,
    ' and another window can cause that at any time: paint it now.
    RedrawWindow Screen1, 0, 0, &H105
    Rec "Stop", E & Way
    An.object.Stop
    E = Ev
    Rec "Stop again", E & Way
    An.object.Play 1
    E = Ev
    Rec "Play after Stop", E & Watch
    An.object.Play
    WaitFor "3"
    An.object.Close
    E = Ev
    Rec "Close while playing", E & Shown
    An.object.Close
    E = Ev
    Rec "Close again", E & Shown
    An.object.Play
    E = Ev
    Rec "Play after Close", E & Shown
    An.object.Stop
    E = Ev
    Rec "Stop after Close", E & Shown
    An.object.Open ClipFile("rle.avi")
    E = Ev
    Rec "Open after Close", E & Shown
End Sub

Private Sub Autos()
    Dim E As String
    On Error Resume Next
    NewClip
    Rec "new", An.object.AutoPlay & " " & An.object.Center & " " & An.object.BackStyle & " " & An.object.Enabled
    An.object.AutoPlay = True
    E = Ev
    Rec "AutoPlay without a clip", E & " " & An.object.AutoPlay & Shown
    An.object.Open ClipFile("rle.avi")
    E = Ev
    Rec "Open with AutoPlay", E & Watch(6)
    An.object.AutoPlay = False
    E = Ev
    Rec "AutoPlay False while playing", E & " " & An.object.AutoPlay & Watch(6)
    An.object.AutoPlay = True
    E = Ev
    Rec "AutoPlay True after False", E & Watch(6)
    WaitFor "3"
    An.object.AutoPlay = True
    E = Ev
    Rec "AutoPlay True again", E & Way
    WaitFor "3"
    An.object.Stop
    E = Ev
    Rec "Stop with AutoPlay", E & Way & " " & An.object.AutoPlay
    WaitFor "3"
    An.object.AutoPlay = True
    E = Ev
    Rec "AutoPlay True after Stop", E & Way
    An.object.Close
    Ev
    An.object.AutoPlay = False
    An.object.Open ClipFile("rle.avi")
    E = Ev
    Rec "Open without AutoPlay", E & Shown
    An.object.AutoPlay = True
    E = Ev
    Rec "AutoPlay True with a clip", E & Watch(6)
    An.object.Play 1, 2, 4
    E = Ev
    Rec "Play with AutoPlay", E & Watch(6)
    An.object.AutoPlay = True
    E = Ev
    Rec "AutoPlay True after that", E & Watch(6)
    An.object.AutoPlay = False
    An.object.Play
    WaitFor "3"
    An.object.AutoPlay = False
    E = Ev
    Rec "AutoPlay False again", E & Way
    WaitFor "3"
    An.object.AutoPlay = True
    E = Ev
    Rec "AutoPlay True while playing", E & Way
    An.object.Close
    E = Ev
    Rec "Close with AutoPlay", E & Shown
    An.object.Open ClipFile("one.avi")
    E = Ev
    Rec "one frame with AutoPlay", E & Watch(6)
End Sub

Private Function Size() As String
    Size = An.Width & "x" & An.Height
End Function

Private Sub Looks()
    Dim E As String
    On Error Resume Next
    NewClip
    Rec "size", Size & " " & Place
    An.object.Open ClipFile("rle.avi")
    DoEvents
    Rec "size with a clip", Size & " " & Place
    Rec "field", Pixel(1, 1) & " outside " & Pixel(70, 50)
    An.object.BackColor = vbRed
    E = Ev
    DoEvents
    Rec "BackColor", E & " " & Hex$(An.object.BackColor) & " " & Pixel(1, 1) & " outside " & Pixel(70, 50) & " shows " & Pixel(20, 15)
    An.object.Play 1, 1, 1
    WaitFor "1"
    Rec "a frame after BackColor", Pixel(1, 1) & " shows " & Pixel(20, 15)
    An.object.Open ClipFile("rle.avi")
    DoEvents
    Rec "a clip after BackColor", Pixel(1, 1) & " shows " & Pixel(20, 15)
    An.Move 300, 300, 450, 300
    DoEvents
    Rec "smaller", Size & " " & Place
    An.Move 300, 300, 3000, 1500
    DoEvents
    Rec "larger", Size & " " & Place
    Shown
    Rec "beside the clip", Pixel(1, 1) & " outside " & Pixel(150, 80)
    An.object.Play
    WaitFor "3"
    An.object.Enabled = False
    E = Ev
    Rec "Enabled False", E & Way
    WaitFor "3"
    An.object.Enabled = True
    E = Ev
    Rec "Enabled True", E & Way
    WaitFor "3"
    An.Visible = False
    DoEvents
    An.Visible = True
    DoEvents
    Rec "shown again", Way
    An.object.Center = True
    E = Ev
    Rec "Center", E & " " & An.object.Center
    An.object.BackStyle = 1
    E = Ev
    Rec "BackStyle", E & " " & An.object.BackStyle
    An.object.Close
    DoEvents
    Rec "closed", Pixel(1, 1) & " " & Pixel(20, 15)
End Sub

' Who a real click at that place goes to.
Private Function Under() As String
    Dim P As POINTAPI
    P.X = 10
    P.Y = 5
    ClientToScreen An.object.hWnd, P
    If SendMessageA(An.object.hWnd, &H84, 0, P.Y * 65536 + P.X) = 1 Then
        Under = "the control"
    Else
        Under = "what is behind it"
    End If
End Function

Private Sub Mouse(ByVal Msg As Long, ByVal Keys As Long)
    PostMessageA Screen1, Msg, Keys, 5 * 65536 + 10
    DoEvents
End Sub

Private Sub Mouses()
    On Error Resume Next
    NewClip
    Mouse &H201, 1
    Mouse &H202, 0
    Rec "click without a clip", Took
    Rec "under the mouse", Under
    An.object.Open ClipFile("rle.avi")
    DoEvents
    Rec "under the mouse with a clip", Under
    Mouse &H201, 1
    Mouse &H202, 0
    Rec "click", Took
    Mouse &H201, 1
    Mouse &H202, 0
    Mouse &H203, 1
    Mouse &H202, 0
    Rec "double click", Took
    Mouse &H204, 2
    Mouse &H205, 0
    Rec "right button", Took
    Mouse &H207, 16
    Mouse &H208, 0
    Rec "middle button", Took
    Mouse &H200, 0
    Rec "move", Took
    An.object.Play
    Mouse &H201, 1
    Mouse &H202, 0
    Rec "click while playing", Took
    An.object.Enabled = False
    Mouse &H201, 1
    Mouse &H202, 0
    Rec "click on a disabled one", Took
End Sub

Private Sub An_ObjectEvent(Info As EventInfo)
    Dim S As String
    Dim I As Integer
    On Error Resume Next
    Select Case Info.Name
        Case "MouseDown", "MouseUp", "MouseMove"
            If Info.Name = "MouseMove" Then
                ' Not the pointer of the user, which may rest on the form.
                If mGroup <> "mouse" Or Info.EventParameters(2).Value <> 10 Or Info.EventParameters(3).Value <> 5 Then Exit Sub
            End If
            For I = 0 To 3
                S = S & " " & TypeName(Info.EventParameters(I).Value) & ":" & Info.EventParameters(I).Value
            Next I
    End Select
    mEvents = mEvents & Info.Name & S & ";"
End Sub
