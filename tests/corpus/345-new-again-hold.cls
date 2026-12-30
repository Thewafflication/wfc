VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "NHold"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Fnt As New StdFont
Public It As New NItem
Public Col As New Collection
Private Pf As New StdFont
Private Pit As New NItem
Private Ar(2) As New NItem
Private Dy() As New NItem
Private Fa(1 To 2) As New StdFont
Public Sub Inside()
    Set Fnt = Nothing
    Fnt.Bold = True
    Say "in fnt " & Fnt.Bold
    Set Fnt = Nothing
    Say "in fnt2 " & Fnt.Bold & " " & (Fnt Is Nothing)
    Pf.Italic = True
    Set Pf = Nothing
    Say "in pf " & Pf.Italic
    Pit.N = 4
    Say "in pit " & Pit.Twice
    Set Pit = Nothing
    Say "in pit2 " & Pit.N
    Set It = Nothing
    With It
        .N = 6
        Say "in with " & .N & " " & It.Twice
    End With
    Set Me.It = Nothing
    Say "in me " & Me.It.N
End Sub
Public Sub Arrays()
    Ar(1).N = 3
    Say "ar " & Ar(1).N & " " & Ar(2).N
    Set Ar(1) = Nothing
    Say "ar2 " & Ar(1).N
    ReDim Dy(1 To 2)
    Dy(2).N = 8
    Say "dy " & Dy(2).Twice
    Erase Dy
    Fa(1).Bold = True
    Set Fa(2) = Fa(1)
    Set Fa(1) = Nothing
    Say "fa " & Fa(1).Bold & " " & Fa(2).Bold
End Sub
