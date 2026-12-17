Attribute VB_Name = "Main289"
Option Explicit
' A public field of an object is a property to the code that reaches it
' through the object: a ByRef parameter gets a copy, and what the procedure
' leaves there does not come back. Variables, array elements and the fields of
' records go by reference. The expected output is that of the program built
' with Visual Basic 6 (with Say writing to a file).
Private Declare Sub CopyLong Lib "kernel32" Alias "RtlMoveMemory" _
    (Target As Any, Source As Any, ByVal Size As Long)

Private mOwner As Owner

Public Sub Say(ByVal S As String)
    Print S
End Sub

Public Function IsThere(ByVal O As Object) As String
    If O Is Nothing Then IsThere = "nothing" Else IsThere = TypeName(O)
End Function

Public Sub AddTo(S As String)
    S = S & "+"
End Sub

Public Sub More(N As Long)
    N = N + 1
End Sub

Public Sub AnyTo(V As Variant)
    V = V & "!"
End Sub

Public Sub Make(O As Owner)
    Set O = New Owner
End Sub

Public Sub Drop(O As Owner)
    Set O = Nothing
End Sub

Public Sub MakeObject(O As Object)
    Set O = New Collection
End Sub

Private Sub AnyMore(V As Variant)
    V = V + 1
End Sub

Private Sub Whole(R As Rec)
    R.X = R.X + 1
End Sub

Private Sub SetAny(V As Variant)
    Set V = New Collection
End Sub

Private Sub Types1(I As Integer, D As Double, B As Boolean, W As Date)
    I = I + 1
    D = D + 0.5
    B = Not B
    W = W + 1
End Sub

Private Function Twice(S As String) As String
    S = S & S
    Twice = S
End Function

Private Sub Opt(Optional N As Long = 3, Optional S As String)
    N = N + 1
    S = S & "o"
End Sub

' What the procedure writes is not in the field meanwhile either.
Private Sub Meanwhile(S As String)
    S = S & "+"
    Say "  meanwhile " & S & " " & mOwner.Log
    mOwner.Log = "new"
    Say "  meanwhile " & S & " " & mOwner.Log
End Sub

Private Sub Fields()
    Dim own As Owner, other As Owner, ob As Object, va As Variant
    Dim many(1 To 2) As Owner, r As Rec, rs(1 To 2) As Rec, s As String
    Set own = New Owner
    own.Log = "a"
    AddTo own.Log
    Say "own.Log: " & own.Log
    Call AddTo(own.Log)
    Say "Call own.Log: " & own.Log
    AddTo (own.Log)
    Say "(own.Log): " & own.Log
    s = Twice(own.Log)
    Say "function: " & s & " " & own.Log
    own.Append own.Log
    Say "method: " & own.Log
    Set ob = own
    ob.Append own.Log
    Say "late method: " & own.Log
    AddTo ob.Log
    Say "Object .Log: " & own.Log
    Set va = own
    AddTo va.Log
    Say "Variant .Log: " & own.Log
    own.L = 1
    More own.L
    Say "own.L: " & own.L
    Say "grow: " & own.Grow(own.L) & " " & own.L
    own.I = 1
    own.D = 1
    own.B = False
    own.W = DateSerial(2000, 1, 1)
    Types1 own.I, own.D, own.B, own.W
    Say "types: " & own.I & " " & own.D & " " & own.B & " " & Year(own.W) & _
        "-" & Month(own.W) & "-" & Day(own.W)
    Opt own.L, own.Log
    Say "optional: " & own.L & " " & own.Log
    Opt S:=own.Log, N:=own.L
    Say "named: " & own.L & " " & own.Log
    With own
        AddTo .Log
        Say "With .Log: " & .Log
        More .L
        Say "With .L: " & .L
        AnyTo .L
        Say "With .L to a Variant: " & .L
        own.Append .Log
        Say "method With .Log: " & .Log
        .Append .Log
        Say ".Append .Log: " & .Log
        .Append S:=.Log
        Opt .L, .Log
        Say "With .L, .Log: " & .L & " " & .Log
        If .L = 1 Then AddTo .Log Else More .L
        Say "If With .Log: " & .Log
        If .L = 1 Then .Log = "then" Else .Log = "else"
        Say "Then .Log: " & .Log
        If .L = 1 Then .Append .Log Else .Append .Log
        Say "Then .Append .Log: " & .Log
        .Log = "a"
    End With
    own.V = 1
    AnyTo own.V
    Say "own.V: " & own.V & " " & TypeName(own.V)
    AnyTo own.L
    Say "own.L to a Variant: " & own.L
    AnyTo own.Log
    Say "own.Log to a Variant: " & own.Log
    SetAny own.V
    Say "own.V set: " & TypeName(own.V)
    own.V = Array(1, 2)
    AnyTo own.V(1)
    Say "own.V(1): " & own.V(1)
    own.Text = "t"
    AddTo own.Text
    Say "own.Text: " & own.Text
    Make own.Nxt
    Say "own.Nxt: " & IsThere(own.Nxt)
    Set own.Nxt = New Owner
    Drop own.Nxt
    Say "own.Nxt dropped: " & IsThere(own.Nxt)
    own.Nxt.Log = "n"
    AddTo own.Nxt.Log
    Say "own.Nxt.Log: " & own.Nxt.Log
    MakeObject own.Nxt
    Say "own.Nxt As Object: " & IsThere(own.Nxt)
    MakeObject own.Obj
    Say "own.Obj: " & IsThere(own.Obj)
    Set many(2) = New Owner
    many(2).Log = "m"
    AddTo many(2).Log
    Say "many(2).Log: " & many(2).Log
    Drop many(2)
    Say "many(2): " & IsThere(many(2))
    Set r.O = New Owner
    r.O.Log = "r"
    AddTo r.O.Log
    Say "r.O.Log: " & r.O.Log
    With r.O
        AddTo .Log
        Say "With r.O .Log: " & .Log
    End With
    Drop r.O
    Say "r.O: " & IsThere(r.O)
    r.X = 1
    More r.X
    r.S = "s"
    AddTo r.S
    r.V = 1
    AnyTo r.V
    Say "r: " & r.X & " " & r.S & " " & r.V
    With r
        More .X
        AddTo .S
        AnyTo .V
    End With
    Say "With r: " & r.X & " " & r.S & " " & r.V
    rs(2).X = 4
    More rs(2).X
    With rs(2)
        More .X
        Make .O
        .O.Log = "x"
        AddTo .O.Log
        Say "With rs(2): " & .X & " " & .O.Log
    End With
    CopyLong own.L, 77&, 4
    Say "Declare own.L: " & own.L
    own.Place = r
    More own.Place.X
    AddTo own.Place.S
    Whole own.Place
    Say "own.Place: " & own.Place.X & " " & own.Place.S
    own.L = 1
    AnyMore own.L
    Say "own.L more: " & own.L
    Set mOwner = own
    own.Log = "a"
    Meanwhile own.Log
    Say "after: " & own.Log
    Set other = New Owner
    own.Inside other
End Sub

Private Sub Modules()
    Dim t As String
    gLong = 1
    More gLong
    More Other289.gLong
    Say "Other289.gLong: " & gLong
    gText = "g"
    AddTo Other289.gText
    Say "Other289.gText: " & gText
    gAny = 1
    AnyTo Other289.gAny
    Say "Other289.gAny: " & gAny
    Make Other289.gOwner
    Say "Other289.gOwner: " & IsThere(gOwner)
    gOwner.Log = "o"
    AddTo Other289.gOwner.Log
    AddTo gOwner.Log
    Say "Other289.gOwner.Log: " & gOwner.Log
    More Other289.gRec.X
    More gRec.X
    Say "Other289.gRec.X: " & gRec.X
    With Other289.gRec
        More .X
    End With
    Say "With Other289.gRec .X: " & gRec.X
    More Other289.gMany(2)
    Say "Other289.gMany(2): " & gMany(2)
    ReDim gTexts(1)
    AddTo Other289.gTexts(1)
    Say "Other289.gTexts(1): " & gTexts(1)
    Set mOwner = New Owner
    Drop Main289.mOwner
    Say "Main289.mOwner: " & IsThere(mOwner)
End Sub

Private Sub Forms1()
    Dim f As Form1
    Form1.Mark = 1
    More Form1.Mark
    Say "Form1.Mark: " & Form1.Mark
    Form1.Word = "w"
    AddTo Form1.Word
    Say "Form1.Word: " & Form1.Word
    Make Form1.Held
    Say "Form1.Held: " & IsThere(Form1.Held)
    Form1.Anything = 1
    AnyTo Form1.Anything
    Say "Form1.Anything: " & Form1.Anything
    With Form1
        More .Mark
        Say "With Form1 .Mark: " & .Mark
    End With
    Set f = New Form1
    f.Mark = 5
    More f.Mark
    Say "f.Mark: " & f.Mark
    Form1.FromInside
    Form1.Listen
    Unload f
    Unload Form1
End Sub

Public Sub Main()
    Fields
    Modules
    Forms1
End Sub
