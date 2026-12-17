VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Owner"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Log As String
Public L As Long
Public I As Integer
Public D As Double
Public B As Boolean
Public W As Date
Public V As Variant
Public Nxt As Owner
Public Obj As Object
Private mText As String
Private mNames(1 To 2) As String
Private mRec As Rec

Public Event Tell(S As String, N As Long)

Public Property Get Text() As String
    Text = mText
End Property
Public Property Let Text(ByVal S As String)
    mText = S
End Property

Friend Property Get Place() As Rec
    Place = mRec
End Property
Friend Property Let Place(R As Rec)
    mRec = R
End Property

Public Sub Append(S As String)
    S = S & "+m"
End Sub

Public Function Grow(N As Long) As Long
    N = N + 1
    Grow = N
End Function

Public Sub Raise1(ByVal Other As Owner)
    RaiseEvent Tell(Other.Log, Other.L)
    Say "event, other's: " & Other.Log & " " & Other.L
    RaiseEvent Tell(Log, L)
    Say "event, own: " & Log & " " & L
    RaiseEvent Tell(Me.Log, Me.L)
    Say "event, Me: " & Log & " " & L
End Sub

' The fields inside the class itself.
Public Sub Inside(ByVal Other As Owner)
    Log = "a"
    AddTo Log
    Say "Log: " & Log
    Log = "a"
    AddTo Me.Log
    Say "Me.Log: " & Log
    Log = "a"
    Append Log
    Say "Append Log: " & Log
    Log = "a"
    Append Me.Log
    Say "Append Me.Log: " & Log
    Log = "a"
    Me.Append Log
    Say "Me.Append Log: " & Log
    Log = "a"
    With Me
        AddTo .Log
    End With
    Say "With Me .Log: " & Log
    Other.Log = "b"
    AddTo Other.Log
    Say "Other.Log: " & Other.Log
    L = 1
    More L
    Say "L: " & L
    L = 1
    More Me.L
    Say "Me.L: " & L
    V = 1
    AnyTo V
    Say "V: " & V
    V = 1
    AnyTo Me.V
    Say "Me.V: " & V
    Set Nxt = Nothing
    Make Nxt
    Say "Nxt: " & IsThere(Nxt)
    Set Nxt = Nothing
    Make Me.Nxt
    Say "Me.Nxt: " & IsThere(Nxt)
    mText = "t"
    AddTo mText
    Say "mText: " & mText
    AddTo Me.Text
    Say "Me.Text: " & mText
    mNames(2) = "n"
    AddTo mNames(2)
    Say "mNames(2): " & mNames(2)
    mRec.X = 5
    More mRec.X
    Say "mRec.X: " & mRec.X
    With mRec
        More .X
    End With
    Say "With mRec .X: " & mRec.X
    Set mRec.O = Other
    Other.L = 7
    More mRec.O.L
    Say "mRec.O.L: " & Other.L
End Sub
