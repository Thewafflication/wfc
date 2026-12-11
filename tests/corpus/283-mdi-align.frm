VERSION 5.00
Begin VB.MDIForm Form1 
   BackColor       =   &H8000000C&
   Caption         =   "M"
   ClientHeight    =   4500
   ClientLeft      =   165
   ClientTop       =   735
   ClientWidth     =   6000
   LinkTopic       =   "M"
   Begin VB.PictureBox B1 
      Align           =   2  'Align Bottom
      Height          =   300
      Left            =   0
      ScaleHeight     =   240
      ScaleWidth      =   5940
      TabIndex        =   1
      Top             =   4200
      Width           =   6000
   End
   Begin VB.PictureBox T1 
      Align           =   1  'Align Top
      Height          =   450
      Left            =   0
      ScaleHeight     =   390
      ScaleWidth      =   5940
      TabIndex        =   0
      Top             =   0
      Width           =   6000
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
    Ev "T1 " & T1.Left & " " & T1.Top & " " & T1.Width & " " & T1.Height & " " & T1.Visible
    Ev "B1 " & B1.Left & " " & B1.Top & " " & B1.Width & " " & B1.Height & " " & B1.Visible
End Sub
Private Sub MDIForm_Load()
    D "load"
End Sub
Private Sub MDIForm_Resize()
    D "resize"
End Sub
Private Sub T1_Resize()
    Ev "T1_Resize " & T1.Width & " " & T1.Height
End Sub
Private Sub B1_Resize()
    Ev "B1_Resize " & B1.Width & " " & B1.Height
End Sub
Private Sub MDIForm_Activate()
    Static done As Boolean
    If done Then Exit Sub
    done = True
    On Error Resume Next
    D "activate"
    Ev "-- width": Width = 8000: D "w"
    Ev "-- height": Height = 4000: D "h"
    Ev "-- T1.Height": T1.Height = 900: D "t1"
    Ev "-- hide": T1.Visible = False: D "hide"
    Ev "-- show": T1.Visible = True: D "show"
    Ev "-- align": B1.Align = 3: Ev B1.Left & " " & B1.Top & " " & B1.Width & " " & B1.Height
    Ev "-- align0": B1.Align = 0: Ev Err.Number & " " & Err.Description & " " & B1.Align
    Unload Me
End Sub
