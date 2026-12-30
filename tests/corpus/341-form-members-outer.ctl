VERSION 5.00
Begin VB.UserControl Outer
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   900
   ScaleWidth      =   1800
   Begin FormMembers.Sized Nested
      Height          =   450
      Left            =   0
      TabIndex        =   0
      Top             =   0
      Width           =   900
   End
End
Attribute VB_Name = "Outer"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Private Sub UserControl_InitProperties()
    Say "outer new " & Width & "x" & Height
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    Say "outer read " & Width & "x" & Height
End Sub

Public Property Get Mark() As String
    Mark = "shared by outer"
End Property

Public Sub Test()
    Say "outer " & Count & " " & Parent.Name
    Nested.InControl
    Nested.Log = True
    Nested.Change 600, 300
    Say Nested.Width & "x" & Nested.Height
    Nested.Log = False
End Sub
