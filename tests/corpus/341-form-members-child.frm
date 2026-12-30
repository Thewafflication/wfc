VERSION 5.00
Begin VB.Form Child
   Caption         =   "child"
   ClientHeight    =   1500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   3000
   LinkTopic       =   "Child"
   MDIChild        =   -1  'True
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin FormMembers.Sized Only
      Height          =   600
      Left            =   0
      TabIndex        =   0
      Top             =   0
      Width           =   900
   End
   Begin FormMembers.Sized Same
      Height          =   450
      Left            =   0
      TabIndex        =   1
      Top             =   900
      Width           =   1200
   End
End
Attribute VB_Name = "Child"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public Sub Test()
    Say "child " & Count & " " & Controls.Count
    Only.ParentNames
    Only.Change 750, 450
End Sub
