VERSION 5.00
Begin VB.Form Form1 
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4500
   Begin VB.TextBox T 
      Height          =   300
      Left            =   100
      TabIndex        =   0
      Top             =   100
      Width           =   900
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Dim limit As Boolean
Dim done As Boolean
Private Sub D(ByVal t As String)
    Ev t & " " & Width & " " & Height & " | " & ScaleWidth & " " & ScaleHeight & " | " & WindowState & " sm" & ScaleMode & IIf(Err.Number, " err " & Err.Number & " " & Err.Description, "")
    Err.Clear
End Sub
Private Sub Form_Resize()
    D "  resize"
    If limit And WindowState = 0 And Width < 4000 Then Width = 4000: D "  limited"
End Sub
Private Sub Form_Load()
    D "load"
    Width = 5000: D "load width"
    Width = 5000: D "same"
    Move 300, 400: D "load move": Ev Left & " " & Top
End Sub
Private Sub Form_Activate()
    If done Then Exit Sub
    done = True
    D "activate": Ev Left & " " & Top
    On Error Resume Next
    WindowState = 1: D "min"
    Width = 3000: D "width min"
    Left = 10: D "left min"
    WindowState = 0: D "normal"
    WindowState = 2: D "max"
    Height = 3000: D "height max"
    Top = 10: D "top max"
    Move 1, 1, 3000, 3000: D "move max"
    WindowState = 1: D "max to min"
    WindowState = 0: D "min to normal"
    limit = True
    Width = 2000: D "limit"
    limit = False
    Width = 10: D "tiny"
    Width = 5240: Height = 3585: D "back"
    ScaleMode = 3: Width = 3240: D "pixels"
    ScaleMode = 1
    Scale (0, 0)-(100, 50): D "scale"
    Width = 5240: D "scale wide": Ev T.Left & " " & T.Width
    Height = 5000: D "scale high"
    ScaleMode = 1: D "twips": Ev T.Left & " " & T.Width
    Visible = False: D "hidden"
    Width = 4000: D "hidden width"
    Visible = True: D "shown"
    Unload Me
End Sub
