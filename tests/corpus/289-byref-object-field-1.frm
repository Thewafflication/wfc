VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "Form1"
   ClientHeight    =   3090
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4680
   LinkTopic       =   "Form1"
   ScaleHeight     =   3090
   ScaleWidth      =   4680
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Public Mark As Long
Public Word As String
Public Held As Owner
Public Anything As Variant
Private WithEvents mEars As Owner

Private Sub mEars_Tell(S As String, N As Long)
    S = S & "+"
    N = N + 1
End Sub

Public Sub Listen()
    Dim other As Owner
    Set mEars = New Owner
    Set other = New Owner
    mEars.Log = "e"
    mEars.L = 1
    other.Log = "e"
    other.L = 1
    mEars.Raise1 other
    Set mEars = Nothing
End Sub

Public Sub FromInside()
    Mark = 1
    More Mark
    Say "form, Mark: " & Mark
    Mark = 1
    More Me.Mark
    Say "form, Me.Mark: " & Mark
    Mark = 1
    More Form1.Mark
    Say "form, Form1.Mark: " & Form1.Mark
    Word = "w"
    AddTo Word
    Say "form, Word: " & Word
    Word = "w"
    AddTo Me.Word
    Say "form, Me.Word: " & Word
    Caption = "c"
    AddTo Caption
    Say "form, Caption: " & Caption
End Sub
