VERSION 5.00
Begin VB.Form FClicks 
   Caption         =   "Clicks"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   6000
   Begin VB.Timer Finish 
      Interval        =   200
      Left            =   0
      Top             =   0
   End
   Begin VB.Image Moved 
      Height          =   600
      Left            =   120
      Top             =   120
      Width           =   600
   End
   Begin VB.Image Hidden 
      Height          =   600
      Left            =   3000
      Top             =   120
      Width           =   600
   End
End
Attribute VB_Name = "FClicks"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' REQ-0125: an Image takes clicks where the program has moved it to, and none
' once it is hidden.
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private mClicks As String

Private Sub ClickAt(ByVal X As Single, ByVal Y As Single)
    Dim At As Long
    At = CLng(X / Screen.TwipsPerPixelX) + CLng(Y / Screen.TwipsPerPixelY) * 65536
    SendMessage hWnd, &H201, 1, At
    SendMessage hWnd, &H202, 0, At
End Sub

Private Sub Form_Activate()
    Moved.Move 1500, 300, 450
    Hidden.Visible = False
    Finish.Enabled = True
    ClickAt 200, 300
    ClickAt 1600, 400
    ClickAt 3100, 300
End Sub

Private Sub Form_Load()
    Finish.Enabled = False
End Sub

Private Sub Form_Click()
    mClicks = mClicks & " form"
End Sub

Private Sub Moved_Click()
    mClicks = mClicks & " moved"
End Sub

Private Sub Hidden_Click()
    mClicks = mClicks & " hidden"
End Sub

Private Sub Finish_Timer()
    Finish.Enabled = False
    Debug.Print "clicks:" & mClicks
    Unload Me
End Sub
