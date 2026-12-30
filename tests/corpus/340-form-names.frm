VERSION 5.00
Begin VB.Form Shown
   Caption         =   "cap"
   ClientHeight    =   1800
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Shown"
   ScaleHeight     =   1800
   ScaleWidth      =   3000
   Begin FormNames.Named One
      Height          =   600
      Left            =   1500
      TabIndex        =   3
      Top             =   0
      Width           =   900
   End
   Begin VB.TextBox Box
      Height          =   300
      Left            =   0
      TabIndex        =   0
      Text            =   "boxtext"
      Top             =   0
      Width           =   900
   End
   Begin VB.TextBox List
      Height          =   300
      Left            =   0
      TabIndex        =   1
      Text            =   "listtext"
      Top             =   300
      Width           =   900
   End
   Begin VB.TextBox Arr
      Height          =   300
      Index           =   1
      Left            =   0
      TabIndex        =   2
      Text            =   "arr1"
      Top             =   600
      Width           =   900
   End
End
Attribute VB_Name = "Shown"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public Sub Names()
    Dim i As Long
    Say Caption & " " & Caption()
    Caption = "new"
    Tag = "newtag"
    Say Caption & Me.Caption & Tag & Me.Tag
    Height = 3000
    Say Height * 2 + 1 & " " & Me.Height
    For i = Height - 1 To Height
        Say "for" & i
    Next
    Say (ScaleWidth = Me.ScaleWidth) & " " & (ScaleWidth > 1)
    Say TypeName(Icon) & " " & BorderStyle & " " & MinButton
    Say Point(-9999, 0) & " " & Point(-9999, 0) + 1
    Say Left("abc", 2) & " " & Left$("abc", 1) & " " & Left(Caption, 2)
    Left = 600
    Say Left & " " & Me.Left
    Change Tag
    Say Tag
    Arrange 1
    Say Extender
End Sub

Public Sub Statements()
    Dim f As New StdFont
    Move 1500
    Call Move(1200)
    Say Left
    Move (900)
    Say Left
    Move 300, 600
    Say Left & " " & Top
    Refresh
    Cls
    Call Cls
    If Left = 300 Then Hide Else Cls
    f.Size = 24
    Set Font = f
    Say Font.Size
    Font.Size = 18
    Say Me.Font.Size
    With Font
        Say .Size
    End With
    If Left = 1 Then
        Move 5, 6
        Tag = Caption
    End If
    Say Back()
    Say Back & " " & Tag
End Sub

Public Sub Controls2()
    Say Box & " " & Box.Text & " " & TypeName(Box)
    Box = "z"
    Say Box
    Box.Text = "y"
    With Box
        Say .Text
    End With
    Say List & " " & List.Text
    List = "x"
    Say List
    Say Arr(1).Text & " " & Arr.Count
    Arr(1) = "w"
    Say Arr(1)
    Arr(1).Text = "v"
    Say Arr(1)
End Sub

Public Sub Qualified()
    FormNamesOther.Tag = "a"
    Say FormNamesOther.Tag & " " & Tag
    Say FormNamesOther.Caption & " " & FormNamesOther.Caption(4)
    FormNamesOther.Move 3
    Call FormNamesOther.Move(4)
    Say FormNamesOther.Icon & " " & FormNamesOther.BorderStyle
    Say FormNamesOther.Box
    FormNamesOther.Left = 5
    FormNamesOther.Height = 6
    Say FormNamesOther.Left + FormNamesOther.Height
End Sub
