VERSION 5.00
Begin VB.UserControl Sized
   ClientHeight    =   600
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1500
   ScaleHeight     =   600
   ScaleWidth      =   1500
   Begin VB.TextBox Text
      Height          =   300
      Left            =   0
      TabIndex        =   0
      Text            =   "inner"
      Top             =   0
      Width           =   600
   End
   Begin VB.Label Note
      Caption         =   "note"
      Height          =   300
      Left            =   0
      TabIndex        =   1
      Top             =   300
      Width           =   600
   End
End
Attribute VB_Name = "Sized"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Log As Boolean
Public Again As Boolean

Private Sub UserControl_Initialize()
    On Error Resume Next
    Dim p As Object
    Say "init " & Count & " " & Width & "x" & Height
    Set p = Parent
    Check "init parent"
    Say "init " & TypeName(p)
    Size 1200, 450
    Check "init size"
    Say "init " & Width & "x" & Height
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    On Error Resume Next
    Say "read " & TypeName(Parent) & " " & Width & "x" & Height
End Sub

Private Sub UserControl_Resize()
    On Error Resume Next
    If Log Or Trace Then
        Say "resize " & Width & "x" & Height & " " & ScaleWidth & "x" & _
            ScaleHeight
        Say "extender " & Extender.Width & "x" & Extender.Height
        Check "resize"
    End If
    If Again Then
        Again = False
        Size 450, 450
        Say "again " & Width & "x" & Height
    End If
End Sub

Private Sub UserControl_InitProperties()
    Say "new " & Parent.Name & " " & Width & "x" & Height
End Sub

Private Sub UserControl_Terminate()
    On Error Resume Next
    If Trace Then
        Say "end " & Count
        Say "end " & TypeName(Parent)
        Check "end parent"
        Size 300, 300
        Check "end size"
        Say "end " & Width & "x" & Height
    End If
End Sub

Public Sub Widths()
    On Error Resume Next
    Width = -300
    Check "width"
    Say Width & " " & Extender.Width
    Extender.Width = -300
    Check "extender width"
    Say Width & " " & Extender.Width
    Width = 1057
    Say Width & " " & Extender.Width
    Extender.Width = 1207
    Say Width & " " & Extender.Width
    Width = 5
    Say Width & " " & Extender.Width
    Width = 0
    Say Width & " " & Extender.Width
    Extender.Width = 0
    Say Width & " " & Extender.Width
    Extender.Width = 5
    Say Width & " " & Extender.Width
    Extender.Width = 15
    Say Width & " " & Extender.Width
    Extender.Width = 20
    Say Width & " " & Extender.Width
    Extender.Width = 40
    Say Width & " " & Extender.Width
    Size 22.5, 37.5
    Say Width & " " & Height
    Size 7.5, 7.4
    Say Width & " " & Height
    Size "x", 5
    Check "text"
    Size 900, 600
    Extender.Height = 1207
    Say Height & " " & Extender.Height
    Size 900, 1200
    Say Height & " " & Extender.Height
    Size 900, 600
End Sub

Public Sub Counts()
    Say "uc " & Count & " " & UserControl.Count & " " & Controls.Count
End Sub

Public Sub Change(ByVal w As Single, ByVal h As Single)
    On Error Resume Next
    Size w, h
    Check "size"
    Say "size " & w & "x" & h & ": " & Width & "x" & Height & " " & _
        ScaleWidth & "x" & ScaleHeight & " " & Extender.Width & "x" & _
        Extender.Height
End Sub

Public Sub Forms()
    UserControl.Size 900, 600
    Say Width & "x" & Height
    Call Size(1050, 750)
    Say Width & "x" & Height
    Size Height:=300, Width:=600
    Say Width & "x" & Height
    With UserControl
        .Size "750", 450.4
        Say .Width & "x" & .Height
    End With
    ScaleMode = vbPixels
    Size 1500, 900
    Say Width & "x" & Height & " " & ScaleWidth & "x" & ScaleHeight
    ScaleMode = vbTwips
    Width = 1200
    Height = 600
    Say Width & "x" & Height
End Sub

' On another UserControl.
Public Sub InControl()
    Say TypeName(Parent) & " " & (Parent Is Extender.Parent) & " " & Parent.Mark
End Sub

Public Sub ParentNames()
    On Error Resume Next
    Say Extender.Name & ": " & TypeName(Parent) & " " & _
        TypeName(UserControl.Parent) & " " & TypeName(Extender.Parent) & _
        " " & TypeName(Extender.Container)
    Say "name " & Parent.Name
    Check "name"
    Say "parent " & Extender.Parent.Name
    Check "parent"
    Say "container " & Extender.Container.Name
    Check "container"
    Say (Parent Is Extender.Parent) & " " & Text.Parent.Name
    Check "is"
    Say TypeName(Text.Parent) & " " & TypeName(Text.Container)
    Check "text"
    Say Text.Parent Is UserControl.Parent
    Check "parents"
    Say Parent.Caption & " " & Parent.Count
    Check "caption"
    Parent.Caption = "set"
    Check "put"
    Say Parent.Mark
    Check "shared"
End Sub
