VERSION 5.00
Begin VB.UserControl Two
   AccessKeys      =   "t"
   DefaultCancel   =   -1  'True
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   900
   ScaleWidth      =   1800
   Begin VB.TextBox TextB
      Height          =   300
      Left            =   100
      TabIndex        =   1
      Top             =   450
      Width           =   1500
   End
   Begin VB.TextBox TextA
      Height          =   300
      Left            =   100
      TabIndex        =   0
      Top             =   100
      Width           =   1500
   End
End
Attribute VB_Name = "Two"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Sub GoB()
    TextB.SetFocus
End Sub
Public Function Act() As String
    Act = "none"
    If Not UserControl.ActiveControl Is Nothing Then
        Act = UserControl.ActiveControl.Name
    End If
End Function
Private Sub TextA_GotFocus()
    Note "A got"
End Sub
Private Sub TextA_LostFocus()
    Note "A lost"
End Sub
Private Sub TextA_Validate(Cancel As Boolean)
    Note "A validate"
End Sub
Private Sub TextB_GotFocus()
    Note "B got"
End Sub
Private Sub TextB_LostFocus()
    Note "B lost"
End Sub
Private Sub Note(ByVal s As String)
    Ev "  " & Ambient.DisplayName & " " & s
End Sub
Private Sub UserControl_AccessKeyPress(KeyAscii As Integer)
    Note "AccessKeyPress " & KeyAscii
End Sub
Private Sub UserControl_AmbientChanged(PropertyName As String)
    Note "AmbientChanged " & PropertyName & " " & Ambient.DisplayAsDefault
End Sub
Private Sub UserControl_EnterFocus()
    Note "EnterFocus"
End Sub
Private Sub UserControl_ExitFocus()
    Note "ExitFocus"
End Sub
Private Sub UserControl_GotFocus()
    Note "GotFocus"
End Sub
Private Sub UserControl_LostFocus()
    Note "LostFocus"
End Sub
