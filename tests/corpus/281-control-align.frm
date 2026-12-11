VERSION 5.00
Begin VB.Form Form1 
   Caption         =   "A"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4500
   Begin VB.PictureBox R1 
      Align           =   4
      Height          =   1950
      Left            =   3900
      ScaleHeight     =   1890
      ScaleWidth      =   540
      TabIndex        =   0
      Top             =   750
      Width           =   600
   End
   Begin VB.PictureBox N1 
      Align           =   0
      Height          =   600
      Left            =   900
      ScaleHeight     =   540
      ScaleWidth      =   840
      TabIndex        =   0
      Top             =   900
      Width           =   900
   End
   Begin VB.PictureBox T1 
      Align           =   1
      Height          =   300
      Left            =   0
      ScaleHeight     =   240
      ScaleWidth      =   4440
      TabIndex        =   0
      Top             =   0
      Width           =   4500
   End
   Begin VB.PictureBox B1 
      Align           =   2
      Height          =   300
      Left            =   0
      ScaleHeight     =   240
      ScaleWidth      =   4440
      TabIndex        =   0
      Top             =   2700
      Width           =   4500
   End
   Begin VB.PictureBox L1 
      Align           =   3
      Height          =   1950
      Left            =   0
      ScaleHeight     =   1890
      ScaleWidth      =   540
      TabIndex        =   0
      Top             =   750
      Width           =   600
   End
   Begin VB.PictureBox T2 
      Align           =   1
      Height          =   450
      Left            =   0
      ScaleHeight     =   390
      ScaleWidth      =   4440
      TabIndex        =   0
      Top             =   300
      Width           =   4500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub D(ByVal t As String)
    Ev "== " & t & " " & ScaleWidth & " " & ScaleHeight
    P T1: P T2: P B1: P L1: P R1: P N1
End Sub
Private Sub X()
    If Err.Number Then Ev "error " & Err.Number & " " & Err.Description
    Err.Clear
End Sub
Private Sub P(c As PictureBox)
    Ev c.Name & " " & c.Align & " " & c.Left & " " & c.Top & " " & c.Width & " " & c.Height & " " & c.Visible
End Sub
Private Sub Form_Resize()
    D "resize"
End Sub
Private Sub T1_Resize()
    Ev "T1_Resize " & T1.Width & " " & T1.Height
End Sub
Private Sub T2_Resize()
    Ev "T2_Resize " & T2.Width & " " & T2.Height
End Sub
Private Sub B1_Resize()
    Ev "B1_Resize " & B1.Width & " " & B1.Height
End Sub
Private Sub L1_Resize()
    Ev "L1_Resize " & L1.Width & " " & L1.Height
End Sub
Private Sub R1_Resize()
    Ev "R1_Resize " & R1.Width & " " & R1.Height
End Sub
Private Sub Form_Load()
    D "load"
    Ev "-- before show: width": Width = 6000: D "w"
End Sub
Private Sub Form_Activate()
    Static done As Boolean
    If done Then Exit Sub
    done = True
    D "activate"
    On Error Resume Next
    Ev "-- height": Height = 5000
    Ev "-- T1.Height": T1.Height = 600: X: D "t1"
    Ev "-- T1.Width": T1.Width = 100: X: D "t1w"
    Ev "-- T1.Move": T1.Move 300, 900: X: D "t1m"
    Ev "-- L1.Width": L1.Width = 900: X: D "l1"
    Ev "-- T2 hidden": T2.Visible = False: X: D "t2"
    Ev "-- T2 shown": T2.Visible = True: X: D "t2s"
    Ev "-- N1.Align 2": N1.Align = 2: X: D "n1"
    Ev "-- N1.Align 1": N1.Align = vbAlignTop: X: D "n1t"
    Ev "-- N1.Align 3": N1.Align = 3: X: D "n1l"
    Ev "-- N1.Align 0": N1.Align = 0: X: D "n10"
    Ev "-- T1.Top": T1.Top = 2000: X: D "t1t"
    Ev "-- B1.Top": B1.Top = 100: X: D "b1t"
    Ev "-- scale": ScaleMode = 3: X: D "px"
    Ev "-- bad": N1.Align = 5: Ev Err.Number & " " & N1.Align: Err.Clear
    ScaleMode = 1
    Dim o As Object
    Licenses.Add "MSComctlLib.SBarCtrl.2"
    Set o = Controls.Add("MSComctlLib.SBarCtrl.2", "Sb")
    Ev "sb " & o.Align & " " & o.Left & " " & o.Top & " " & o.Width & " " & o.Height
    o.Visible = True: D "sb"
    Ev "sb " & o.Align & " " & o.Left & " " & o.Top & " " & o.Width & " " & o.Height
    Width = 7000
    Ev "sb " & o.Align & " " & o.Left & " " & o.Top & " " & o.Width & " " & o.Height
    Unload Me
End Sub
