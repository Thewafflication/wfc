VERSION 5.00
Begin VB.Form Form1
   BackColor       =   &H00C0FFC0&
   Caption         =   "Host"
   ClientHeight    =   4500
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   6000
   LinkTopic       =   "Form1"
   ScaleHeight     =   4500
   ScaleWidth      =   6000
   Begin VB.PictureBox Box
      Height          =   1500
      Left            =   2500
      ScaleHeight     =   1440
      ScaleWidth      =   2340
      TabIndex        =   0
      Top             =   1200
      Width           =   2400
      Begin Project1.Meter Inner
         Height          =   600
         Left            =   105
         TabIndex        =   1
         Top             =   105
         Width           =   1200
         _ExtentX        =   2117
         _ExtentY        =   1058
         Level           =   11
      End
   End
   Begin Project1.Meter One
      Height          =   600
      Left            =   105
      TabIndex        =   2
      Top             =   105
      Width           =   1200
      _ExtentX        =   2117
      _ExtentY        =   1058
      Level           =   42
   End
   Begin Project1.Meter Hid
      Height          =   600
      Left            =   105
      TabIndex        =   3
      Top             =   1200
      Visible         =   0   'False
      Width           =   1200
      _ExtentX        =   2117
      _ExtentY        =   1058
   End
   Begin Project1.Meter Arr
      Height          =   600
      Index           =   0
      Left            =   2505
      TabIndex        =   4
      Top             =   105
      Width           =   1200
      _ExtentX        =   2117
      _ExtentY        =   1058
      Level           =   5
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Started As Boolean
Private Sub Form_Load()
    Ev "Form_Load " & One.Level & " " & Hid.Level & " " & Arr(0).Level
End Sub
Private Sub Form_Resize()
    Ev "Form_Resize"
End Sub
Private Sub Form_Activate()
    Dim c As Object, f As StdFont
    If Started Then Exit Sub
    Ev "Form_Activate"
    Started = True
    Ev "# width": One.Width = 1500
    Ev "# same width": One.Width = 1500
    Ev "# move": One.Move 120, 120, 1800, 900
    Ev "# left": One.Left = 150
    Ev "# load element"
    Arr(0).Level = 6
    Arr(0).Memo = "lost"
    Load Arr(1)
    Ev Arr(1).Level & " [" & Arr(1).Memo & "] " & Arr(1).Visible
    Ev "# show element": Arr(1).Visible = True: DoEvents
    Ev "# unload element": Unload Arr(1)
    Ev "# add": Set c = Controls.Add("Project1.Meter", "Dyn")
    Ev c.Level & " " & c.Visible & " " & c.Width & " " & c.Height
    Ev "# show added": c.Visible = True: DoEvents
    Ev "# remove": Set c = Nothing: Controls.Remove "Dyn"
    Ev "# add in box"
    Set c = Controls.Add("Project1.Meter", "Deep", Box)
    Ev c.Container.Name
    Ev "# remove": Set c = Nothing: Controls.Remove "Deep"
    One.Hold
    Ev "# BackColor": Me.BackColor = vbRed
    Ev "# BackColor same": Me.BackColor = vbRed
    Ev One.Held
    Ev "# ForeColor": Me.ForeColor = vbBlue
    Ev "# Font.Size": Me.Font.Size = 12
    Ev "# FontBold": Me.FontBold = True
    Ev One.Held
    Set f = New StdFont
    f.Name = "Arial"
    f.Size = 12
    Ev "# Set Font": Set Me.Font = f
    Ev "# ScaleMode": Me.ScaleMode = vbPixels
    Ev "# ScaleMode": Me.ScaleMode = vbInches
    Ev "# ScaleMode": Me.ScaleMode = vbPoints
    Ev "# ScaleMode": Me.ScaleMode = vbCharacters
    Ev "# ScaleMode": Me.ScaleMode = vbMillimeters
    Ev "# ScaleMode": Me.ScaleMode = vbCentimeters
    Ev "# Scale": Me.Scale (0, 0)-(100, 100)
    Ev "# ScaleMode": Me.ScaleMode = vbTwips
    Ev "# ScaleMode same": Me.ScaleMode = vbTwips
    Ev "# ScaleWidth": Me.ScaleWidth = 500
    Ev "# ScaleWidth again": Me.ScaleWidth = 400
    Ev "# ScaleLeft": Me.ScaleLeft = 10
    Ev "# ScaleMode": Me.ScaleMode = vbTwips
    Ev "# Box scale": Box.ScaleMode = vbPixels
    Ev "# Set Font same": Set Me.Font = f
    Ev "# Font.Size same": Me.Font.Size = 12
    Ev "# RightToLeft": Me.RightToLeft = True
    Ev "# Box colour": Box.BackColor = vbGreen
    Ev "# invisible": One.Visible = False
    Ev "# invisible again": One.Visible = False
    Ev "# visible": One.Visible = True: Ev "events": DoEvents
    Ev "# box invisible": Box.Visible = False: DoEvents
    Ev "# box visible": Box.Visible = True: DoEvents
    Ev "# form hide": Me.Hide: DoEvents
    Ev "# form show": Me.Show: DoEvents
    Ev "# hide and show": One.Visible = False: One.Visible = True: DoEvents
    Ev "# show, then hide": Hid.Visible = True: Hid.Visible = False: DoEvents
    Ev "# unload": Unload Me
End Sub
Private Sub Form_Unload(Cancel As Integer)
    Ev "Form_Unload"
End Sub
