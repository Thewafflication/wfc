VERSION 5.00
Begin VB.UserControl Meter 
   BackColor       =   &H0000FF00&
   ClientHeight    =   1500
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   3000
   ScaleHeight     =   1500
   ScaleWidth      =   3000
   Begin VB.CommandButton Press 
      Caption         =   "Press"
      Height          =   375
      Left            =   1500
      TabIndex        =   0
      Top             =   150
      Width           =   1200
   End
   Begin VB.TextBox Entry 
      Height          =   375
      Left            =   1500
      TabIndex        =   1
      Top             =   750
      Width           =   1200
   End
   Begin VB.Label Mark 
      BackColor       =   &H00FFFFFF&
      Height          =   300
      Left            =   2760
      Top             =   150
      Width           =   200
   End
   Begin VB.Timer Beat 
      Enabled         =   0   'False
      Interval        =   20
      Left            =   2400
      Top             =   900
   End
End
Attribute VB_Name = "Meter"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Attribute VB_Description = "A meter"
Option Explicit
Public Enum MeterShape
    shapeFlat = 0
    shapeRound = 1
End Enum
Public Event Changed(ByVal Level As Long)
Public Event Pressed()
Public Event Beaten(ByVal Count As Long)
Private mLevel As Long
Private mTitle As String
Private mShape As MeterShape
Private mBeats As Long

Private Sub Note(ByVal text As String)
    Dim file As Integer
    Dim path As String
    path = Environ$("WFC_OCX_LOG")
    If path = "" Then Exit Sub
    file = FreeFile
    Open path For Append As #file
    Print #file, text
    Close #file
End Sub

Private Function Place() As String
    On Error Resume Next
    Dim text As String
    text = "?"
    text = Ambient.DisplayName & " user=" & Ambient.UserMode
    Place = text & " " & ScaleWidth & "x" & ScaleHeight
End Function

Public Property Get Level() As Long
Attribute Level.VB_Description = "How full"
Attribute Level.VB_UserMemId = 0
    Level = mLevel
End Property
Public Property Let Level(ByVal NewLevel As Long)
    If NewLevel < 0 Then Err.Raise 380
    mLevel = NewLevel
    PropertyChanged "Level"
    RaiseEvent Changed(mLevel)
End Property

Public Property Get Title() As String
    Title = mTitle
End Property
Public Property Let Title(ByVal NewTitle As String)
    mTitle = NewTitle
    Mark.BackColor = &HFF0000
    PropertyChanged "Title"
End Property

Public Property Get Shape() As MeterShape
    Shape = mShape
End Property
Public Property Let Shape(ByVal NewShape As MeterShape)
    mShape = NewShape
    PropertyChanged "Shape"
End Property

Public Property Get Tint() As OLE_COLOR
    Tint = UserControl.BackColor
End Property
Public Property Let Tint(ByVal NewTint As OLE_COLOR)
    UserControl.BackColor = NewTint
    PropertyChanged "Tint"
End Property

Public Function Describe() As String
    Describe = mTitle & "=" & mLevel & " on " & Place()
End Function

Public Sub Grow(ByVal NewWidth As Single, ByVal NewHeight As Single)
    UserControl.Size NewWidth, NewHeight
End Sub

Public Sub Start()
    mBeats = 0
    Beat.Enabled = True
End Sub

Public Sub Halt()
    Beat.Enabled = False
End Sub

Private Sub Beat_Timer()
    mBeats = mBeats + 1
    RaiseEvent Beaten(mBeats)
    If mBeats = 3 Then Beat.Enabled = False
End Sub

Private Sub Entry_GotFocus()
    Note "Entry_GotFocus"
End Sub
Private Sub Entry_LostFocus()
    Note "Entry_LostFocus"
End Sub
Private Sub Entry_KeyDown(KeyCode As Integer, Shift As Integer)
    Note "KeyDown " & KeyCode & " " & Shift
End Sub
Private Sub Entry_KeyPress(KeyAscii As Integer)
    Dim was As Integer
    was = KeyAscii
    If KeyAscii = 98 Then KeyAscii = 42
    If KeyAscii = 120 Then KeyAscii = 0
    Note "KeyPress " & was & " " & KeyAscii
End Sub
Private Sub Entry_Change()
    Note "Change " & Entry.Text
End Sub

Private Sub Press_Click()
    Note "Press_Click"
    RaiseEvent Pressed
End Sub

Private Sub UserControl_Initialize()
    Note "Initialize " & Place()
End Sub
Private Sub UserControl_InitProperties()
    mLevel = 7
    mTitle = Ambient.DisplayName
    Note "InitProperties " & Place()
End Sub
Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mLevel = PropBag.ReadProperty("Level", 7)
    mTitle = PropBag.ReadProperty("Title", "")
    mShape = PropBag.ReadProperty("Shape", shapeFlat)
    UserControl.BackColor = PropBag.ReadProperty("Tint", &HFF00&)
    Note "ReadProperties " & mLevel & " " & mTitle & " " & Place()
End Sub
Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    Note "WriteProperties"
    PropBag.WriteProperty "Level", mLevel, 7
    PropBag.WriteProperty "Title", mTitle, ""
    PropBag.WriteProperty "Shape", mShape, shapeFlat
    PropBag.WriteProperty "Tint", UserControl.BackColor, &HFF00&
End Sub
Private Sub UserControl_Resize()
    Note "Resize " & Place()
End Sub
Private Sub UserControl_Show()
    Note "Show " & Place()
End Sub
Private Sub UserControl_Hide()
    Note "Hide"
End Sub
Private Sub UserControl_Paint()
    Line (150, 150)-(1200, 1200), RGB(200, 60, 40), BF
    Note "Paint " & ScaleWidth & "x" & ScaleHeight
End Sub
Private Sub UserControl_AmbientChanged(PropertyName As String)
    Note "AmbientChanged " & PropertyName & " " & Hex$(Ambient.BackColor)
End Sub
Private Sub UserControl_EnterFocus()
    Note "EnterFocus"
End Sub
Private Sub UserControl_ExitFocus()
    Note "ExitFocus"
End Sub
Private Sub UserControl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "MouseDown " & Button & " " & X & " " & Y
End Sub
Private Sub UserControl_Terminate()
    Note "Terminate"
End Sub
