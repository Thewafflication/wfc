VERSION 5.00
Begin VB.UserControl Meter
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   1200
   ScaleWidth      =   2400
   Begin VB.Label Label1
      Caption         =   "meter"
      Height          =   300
      Left            =   0
      Top             =   0
      Width           =   900
   End
End
Attribute VB_Name = "Meter"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mLevel As Long
Private mNote As String
Private mHeld As AmbientProperties
Public Property Get Level() As Long
    Level = mLevel
End Property
Public Property Let Level(ByVal v As Long)
    mLevel = v
    PropertyChanged "Level"
End Property
Public Property Get Memo() As String
    Memo = mNote
End Property
Public Property Let Memo(ByVal v As String)
    mNote = v
End Property
Public Sub Hold()
    Set mHeld = Ambient
End Sub
Public Function Held() As String
    Held = Hex$(mHeld.BackColor) & " " & mHeld.Font.Size
End Function
Private Sub Note(ByVal s As String)
    Dim n As String
    On Error Resume Next
    n = Ambient.DisplayName
    If Err.Number <> 0 Then n = "err" & Err.Number
    Ev n & " " & s
End Sub
Private Sub UserControl_Initialize()
    Ev "Initialize"
End Sub
Private Sub UserControl_InitProperties()
    mLevel = 7
    Note "InitProperties " & Ambient.UserMode & " " & Extender.Name
End Sub
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mLevel = PropBag.ReadProperty("Level", 3)
    Note "ReadProperties " & mLevel & " " & Ambient.UserMode
End Sub
Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    Note "WriteProperties"
    PropBag.WriteProperty "Level", mLevel, 3
End Sub
Private Sub UserControl_Resize()
    Note "Resize"
End Sub
Private Sub UserControl_Show()
    Note "Show"
End Sub
Private Sub UserControl_Hide()
    Note "Hide"
End Sub
Private Sub UserControl_AmbientChanged(PropertyName As String)
    Dim s As String
    Select Case PropertyName
        Case "BackColor": s = Hex$(Ambient.BackColor)
        Case "ForeColor": s = Hex$(Ambient.ForeColor)
        Case "Font": s = Ambient.Font.Name & " " & Ambient.Font.Size & _
            " " & Ambient.Font.Bold
        Case "ScaleUnits": s = Ambient.ScaleUnits
    End Select
    Note "AmbientChanged " & PropertyName & " " & s
End Sub
Private Sub UserControl_Terminate()
    Note "Terminate"
End Sub
