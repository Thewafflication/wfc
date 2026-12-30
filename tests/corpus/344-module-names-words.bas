Attribute VB_Name = "QWords"
Option Explicit
Public Sub Cls()
    Say "sub cls"
End Sub
Public Sub Locate(ByVal r As Long, Optional ByVal c As Long = 9)
    Say "sub locate " & r & " " & c
End Sub
Public Sub Color(Optional ByVal f As Variant, Optional ByVal b As Variant)
    Say "sub color " & IsMissing(f) & " " & IsMissing(b)
End Sub
Public Sub Key(ByVal n As Long, ByVal s As String)
    Say "sub key " & n & " " & s
End Sub
Public Function Beepx() As Long
End Function
Public Sub TestWords()
    Cls
    Call Cls
    QWords.Cls
    Locate 1, 2
    Locate 3
    Locate (4), (5)
    Color 1, 2
    Color
    Color , 3
    Color 1
    Key 1, "k"
    If True Then Cls Else Locate 1
    If False Then Cls Else Color 4: Cls
    Words2
    Dim w As QWcls
    Set w = New QWcls
    w.Go
End Sub
