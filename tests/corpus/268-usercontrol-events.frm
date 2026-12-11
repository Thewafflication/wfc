VERSION 5.00
Begin VB.Form Form1
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   Begin Project1.Meter One
      Height          =   900
      Left            =   120
      Top             =   240
      Width           =   1500
   End
   Begin Project1.Meter Arr
      Height          =   900
      Index           =   0
      Left            =   1800
      Top             =   240
      Width           =   1500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private WithEvents Mine As Meter
Private Started As Boolean
Private Sub Form_Load()
    Ev "Form_Load"
    One.Go
End Sub
Private Sub One_Changed(ByVal s As String)
    Ev "  One_Changed " & s
End Sub
Private Sub One_Ask(ByVal s As String, Cancel As Boolean, Count As Long)
    Ev "  One_Ask " & s & " " & Cancel & " " & Count
    Cancel = True
    Count = Count + 1
End Sub
Private Sub Arr_Changed(Index As Integer, ByVal s As String)
    Ev "  Arr_Changed " & Index & " " & s
End Sub
Private Sub Arr_Ask(Index As Integer, ByVal s As String, Cancel As Boolean, _
    Count As Long)
    Ev "  Arr_Ask " & Index & " " & s & " " & Cancel & " " & Count
    Count = Index
End Sub
Private Sub Mine_Changed(ByVal s As String)
    Ev "  Mine_Changed " & s
End Sub
Private Sub Form_Activate()
    If Started Then Exit Sub
    Started = True
    Ev "# load 1"
    Load Arr(1)
    Arr(1).Visible = True
    DoEvents
    Arr(1).Go
    Ev "# unload 1"
    Unload Arr(1)
    Ev "# withevents"
    Set Mine = One
    One.Go
    Set Mine = Nothing
    One.Width = 1800
    Ev "# unload"
    Unload Me
End Sub
