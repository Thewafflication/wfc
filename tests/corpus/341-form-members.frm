VERSION 5.00
Begin VB.Form Host
   Caption         =   "cap"
   ClientHeight    =   3600
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Host"
   ScaleHeight     =   3600
   ScaleWidth      =   6000
   Begin VB.Frame Box
      Caption         =   "Box"
      Height          =   1500
      Left            =   0
      TabIndex        =   0
      Top             =   0
      Width           =   3000
      Begin FormMembers.Sized Inside
         Height          =   600
         Left            =   150
         TabIndex        =   1
         Top             =   300
         Width           =   900
      End
   End
   Begin VB.PictureBox Pic
      Height          =   1500
      Left            =   3000
      ScaleHeight     =   1440
      ScaleWidth      =   2940
      TabIndex        =   2
      Top             =   0
      Width           =   3000
      Begin FormMembers.Outer Deep
         Height          =   900
         Left            =   0
         TabIndex        =   3
         Top             =   0
         Width           =   1800
      End
   End
   Begin FormMembers.Sized One
      Height          =   600
      Left            =   0
      TabIndex        =   4
      Top             =   1800
      Width           =   900
   End
   Begin VB.TextBox Arr
      Height          =   300
      Index           =   1
      Left            =   3000
      TabIndex        =   5
      Text            =   "arr1"
      Top             =   1800
      Width           =   900
   End
   Begin VB.TextBox Arr
      Height          =   300
      Index           =   4
      Left            =   3000
      TabIndex        =   6
      Text            =   "arr4"
      Top             =   2100
      Width           =   900
   End
   Begin VB.Timer Clock
      Enabled         =   0   'False
      Left            =   5000
      Top             =   3000
   End
   Begin VB.Menu mnuTop
      Caption         =   "Top"
      Begin VB.Menu mnuItem
         Caption         =   "Item"
      End
   End
End
Attribute VB_Name = "Host"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public Property Get Mark() As String
    Mark = "shared by host"
End Property

Public Sub Counts()
    Dim i As Long
    Say Count & " " & Me.Count & " " & Controls.Count & " " & TypeName(Count)
    Say Arr.Count & " " & Count() & " " & Count * 2 + 1
    For i = Count - 1 To Count
        Say "for " & i
    Next
    With Me
        Say .Count & " " & (.Count = .Controls.Count)
    End With
    Say Arr(1).Parent.Name & " " & Inside.Parent.Name & " " & Inside.Container.Name
    One.Counts
End Sub

Public Sub Changes()
    Load Arr(5)
    Say "loaded " & Count & " " & Controls.Count
    Unload Arr(5)
    Say "unloaded " & Count
    Controls.Add "VB.Label", "Added"
    Say "added " & Count & " " & Controls.Count
    Controls.Remove "Added"
    Say "removed " & Count
    Trace = True
    Controls.Add "FormMembers.Sized", "Made"
    Say "made " & Count & " " & Controls("Made").Width
    Controls.Remove "Made"
    Trace = False
End Sub

Public Sub Sizes()
    One.Log = True
    One.Change 900, 600
    One.Change 1200, 600
    One.Change 1200, 600
    One.Change 1207, 608
    One.Change 1200, 600
    One.Change 0, 0
    One.Change 900, 600
    One.Change -300, 300
    One.Change 900, 600
    One.Change 10, 20
    One.Forms
    One.Again = True
    One.Change 1500, 900
    Say One.Width & "x" & One.Height
    One.Again = True
    One.Move 0, 1800, 1500, 900
    Say One.Width & "x" & One.Height
    One.Move 0, 1800, 900, 600
    ScaleMode = vbPixels
    One.Change 1500, 900
    Say One.Width & "x" & One.Height
    ScaleMode = vbTwips
    One.Widths
    One.Log = False
    Inside.Log = True
    Inside.Change 1500, 900
    Say Inside.Width & "x" & Inside.Height & " " & Inside.Left & "," & Inside.Top
    Inside.Log = False
End Sub

Public Sub Parents()
    One.ParentNames
    Say Caption
    Caption = "cap"
    Inside.ParentNames
    Deep.Test
End Sub

Public Sub ShownSizes()
    One.Log = True
    One.Change 1050, 750
    One.Change 1050, 750
    One.Change 0, 300
    One.Change 1057, 758
    One.Visible = False
    One.Change 600, 450
    One.Log = False
End Sub
