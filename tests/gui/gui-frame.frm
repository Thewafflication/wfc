VERSION 5.00
Begin VB.Form frmFrame 
   Caption         =   "frame"
   ClientHeight    =   3600
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   6750
   ScaleHeight     =   240
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   450
   StartUpPosition =   3  'Windows Default
   Begin VB.Frame fraNone 
      BorderStyle     =   0
      Caption         =   "None"
      Height          =   900
      Left            =   150
      TabIndex        =   0
      Top             =   150
      Width           =   1500
   End
   Begin VB.Frame fraEmpty 
      BorderStyle     =   0
      Caption         =   ""
      Height          =   900
      Left            =   1800
      TabIndex        =   1
      Top             =   150
      Width           =   1500
   End
   Begin VB.Frame fraFixed 
      Caption         =   ""
      Height          =   900
      Left            =   3450
      TabIndex        =   2
      Top             =   150
      Width           =   1500
   End
   Begin VB.Frame fraColor 
      BackColor       =   &H00C0FFFF&
      BorderStyle     =   0
      Caption         =   ""
      Height          =   900
      Left            =   5100
      TabIndex        =   3
      Top             =   150
      Width           =   1500
   End
   Begin VB.Frame fraHold 
      Caption         =   ""
      Height          =   1200
      Left            =   150
      TabIndex        =   8
      Top             =   1200
      Width           =   3000
      Begin VB.Label lblIn 
         BackColor       =   &H00C0FFFF&
         Caption         =   "a"
         Height          =   300
         Left            =   150
         TabIndex        =   4
         Top             =   150
         Width           =   900
      End
      Begin VB.Image imgIn 
         BorderStyle     =   1
         Height          =   300
         Left            =   150
         Top             =   525
         Width           =   900
      End
      Begin VB.CommandButton cmdIn 
         Caption         =   "b"
         Height          =   300
         Left            =   1200
         TabIndex        =   5
         Top             =   150
         Width           =   600
      End
      Begin VB.Line linIn 
         X1              =   150
         X2              =   1200
         Y1              =   900
         Y2              =   900
      End
      Begin VB.Frame fraDeep 
         BorderStyle     =   0
         Caption         =   ""
         Height          =   900
         Left            =   1950
         TabIndex        =   7
         Top             =   75
         Width           =   900
         Begin VB.Label lblDeep 
            Caption         =   "c"
            Height          =   300
            Left            =   75
            TabIndex        =   6
            Top             =   150
            Width           =   600
         End
      End
   End
   Begin VB.PictureBox picHold 
      BorderStyle     =   0
      Height          =   1200
      Left            =   3300
      ScaleMode       =   3
      TabIndex        =   12
      Top             =   1200
      Width           =   3000
      Begin VB.Frame fraPic 
         BorderStyle     =   0
         Caption         =   ""
         Height          =   900
         Left            =   75
         TabIndex        =   10
         Top             =   75
         Width           =   1200
         Begin VB.Label lblPic 
            Caption         =   "d"
            Height          =   300
            Left            =   75
            TabIndex        =   9
            Top             =   150
            Width           =   600
         End
      End
      Begin VB.Label lblOn 
         Caption         =   "e"
         Height          =   300
         Left            =   1500
         TabIndex        =   11
         Top             =   150
         Width           =   600
      End
   End
   Begin VB.Label lblOut 
      Caption         =   "f"
      Height          =   300
      Left            =   150
      TabIndex        =   13
      Top             =   2550
      Width           =   900
   End
   Begin VB.Image imgOut 
      BorderStyle     =   1
      Height          =   300
      Left            =   1200
      Top             =   2550
      Width           =   900
   End
   Begin VB.CommandButton cmdOut 
      Caption         =   "g"
      Height          =   300
      Left            =   2250
      TabIndex        =   14
      Top             =   2550
      Width           =   900
   End
   Begin VB.TextBox txtOut 
      Height          =   300
      Left            =   3300
      TabIndex        =   15
      Top             =   2550
      Width           =   900
   End
   Begin VB.CheckBox chkOut 
      Caption         =   "h"
      Height          =   300
      Left            =   4350
      TabIndex        =   16
      Top             =   2550
      Width           =   900
   End
   Begin VB.ListBox lstOut 
      Height          =   450
      Left            =   5400
      TabIndex        =   17
      Top             =   2550
      Width           =   900
   End
   Begin VB.PictureBox picTwips 
      Height          =   300
      Left            =   150
      TabIndex        =   18
      Top             =   3150
      Width           =   900
   End
End
Attribute VB_Name = "frmFrame"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public Sub Lines()
    Look hWnd, 450, 240
    Around "fraNone", 10, 10
    If fraNone.BorderStyle = 0 Then Along "fraNone caption", 10, 16, 1, 0, 60
    Around "fraEmpty", 120, 10
    Around "fraFixed", 230, 10
    Around "fraColor", 340, 10
End Sub

Private Sub Around(ByVal label As String, ByVal x As Long, ByVal y As Long)
    Along label & " across", x - 2, y + 40, 1, 0, 104
    Along label & " down", x + 80, y - 2, 0, 1, 64
End Sub

Public Sub Change(ByVal none As Integer, ByVal fixed As Integer)
    fraNone.BorderStyle = none
    fraEmpty.BorderStyle = none
    fraColor.BorderStyle = none
    fraFixed.BorderStyle = fixed
End Sub

Private Sub Place(ByVal item As Object)
    Note "  " & item.Name & " " & item.Left & "," & item.Top & " " & item.Width & "x" & item.Height
End Sub

Public Sub Places()
    Dim item As Variant
    For Each item In Array(fraHold, lblIn, imgIn, cmdIn, fraDeep, lblDeep, picHold, fraPic, lblPic, lblOn, lblOut)
        Place item
    Next
    Note "  linIn " & linIn.X1 & "," & linIn.Y1 & " " & linIn.X2 & "," & linIn.Y2
    lblIn.Left = 300
    lblIn.Width = 750
    linIn.X2 = 1350
    Place lblIn
    Note "  linIn " & linIn.X1 & "," & linIn.Y1 & " " & linIn.X2 & "," & linIn.Y2
    lblIn.Move 150, 150, 900, 300
    Place lblIn
    Set lblIn.Container = Me
    Place lblIn
    Set lblIn.Container = fraHold
    Place lblIn
    lblIn.Move 150, 150, 900, 300
    Scale (100, 100)-(200, 200)
    Place lblOut
    Place lblIn
    ScaleMode = 3
End Sub

Public Sub Presses()
    Press "lblIn", hWnd, 30, 95
    Press "imgIn", hWnd, 30, 125
    Press "cmdIn", hWnd, 100, 95
    Press "lblDeep", hWnd, 150, 100
    Press "lblPic", hWnd, 235, 100
    Press "lblOn", hWnd, 330, 95
    Press "lblOut", hWnd, 20, 175
    Press "imgOut", hWnd, 90, 175
    Press "cmdOut", hWnd, 160, 175
    Press "txtOut", hWnd, 230, 178
    Press "chkOut", hWnd, 300, 175
    Press "lstOut", hWnd, 370, 178
    Press "picTwips", hWnd, 22, 222
    Press "fraHold", hWnd, 100, 145
    Press "picHold", hWnd, 400, 150
    Press "form", hWnd, 400, 220
End Sub

Private Sub lblIn_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblIn MouseMove " & X & "," & Y
End Sub

Private Sub lblIn_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblIn MouseDown " & X & "," & Y
End Sub

Private Sub lblIn_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblIn MouseUp " & X & "," & Y
End Sub

Private Sub imgIn_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    imgIn MouseMove " & X & "," & Y
End Sub

Private Sub imgIn_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    imgIn MouseDown " & X & "," & Y
End Sub

Private Sub imgIn_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    imgIn MouseUp " & X & "," & Y
End Sub

Private Sub cmdIn_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    cmdIn MouseMove " & X & "," & Y
End Sub

Private Sub cmdIn_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    cmdIn MouseDown " & X & "," & Y
End Sub

Private Sub cmdIn_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    cmdIn MouseUp " & X & "," & Y
End Sub

Private Sub lblDeep_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblDeep MouseMove " & X & "," & Y
End Sub

Private Sub lblDeep_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblDeep MouseDown " & X & "," & Y
End Sub

Private Sub lblDeep_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblDeep MouseUp " & X & "," & Y
End Sub

Private Sub lblPic_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblPic MouseMove " & X & "," & Y
End Sub

Private Sub lblPic_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblPic MouseDown " & X & "," & Y
End Sub

Private Sub lblPic_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblPic MouseUp " & X & "," & Y
End Sub

Private Sub lblOn_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblOn MouseMove " & X & "," & Y
End Sub

Private Sub lblOn_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblOn MouseDown " & X & "," & Y
End Sub

Private Sub lblOn_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblOn MouseUp " & X & "," & Y
End Sub

Private Sub lblOut_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblOut MouseMove " & X & "," & Y
End Sub

Private Sub lblOut_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblOut MouseDown " & X & "," & Y
End Sub

Private Sub lblOut_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lblOut MouseUp " & X & "," & Y
End Sub

Private Sub imgOut_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    imgOut MouseMove " & X & "," & Y
End Sub

Private Sub imgOut_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    imgOut MouseDown " & X & "," & Y
End Sub

Private Sub imgOut_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    imgOut MouseUp " & X & "," & Y
End Sub

Private Sub cmdOut_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    cmdOut MouseMove " & X & "," & Y
End Sub

Private Sub cmdOut_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    cmdOut MouseDown " & X & "," & Y
End Sub

Private Sub cmdOut_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    cmdOut MouseUp " & X & "," & Y
End Sub

Private Sub txtOut_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    txtOut MouseMove " & X & "," & Y
End Sub

Private Sub txtOut_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    txtOut MouseDown " & X & "," & Y
End Sub

Private Sub txtOut_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    txtOut MouseUp " & X & "," & Y
End Sub

Private Sub chkOut_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    chkOut MouseMove " & X & "," & Y
End Sub

Private Sub chkOut_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    chkOut MouseDown " & X & "," & Y
End Sub

Private Sub chkOut_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    chkOut MouseUp " & X & "," & Y
End Sub

Private Sub lstOut_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lstOut MouseMove " & X & "," & Y
End Sub

Private Sub lstOut_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lstOut MouseDown " & X & "," & Y
End Sub

Private Sub lstOut_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    lstOut MouseUp " & X & "," & Y
End Sub

Private Sub picTwips_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    picTwips MouseMove " & X & "," & Y
End Sub

Private Sub picTwips_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    picTwips MouseDown " & X & "," & Y
End Sub

Private Sub picTwips_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    picTwips MouseUp " & X & "," & Y
End Sub

Private Sub fraHold_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    fraHold MouseMove " & X & "," & Y
End Sub

Private Sub fraHold_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    fraHold MouseDown " & X & "," & Y
End Sub

Private Sub fraHold_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    fraHold MouseUp " & X & "," & Y
End Sub

Private Sub picHold_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    picHold MouseMove " & X & "," & Y
End Sub

Private Sub picHold_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    picHold MouseDown " & X & "," & Y
End Sub

Private Sub picHold_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    picHold MouseUp " & X & "," & Y
End Sub

Private Sub Form_MouseMove(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    Form MouseMove " & X & "," & Y
End Sub

Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    Form MouseDown " & X & "," & Y
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Note "    Form MouseUp " & X & "," & Y
End Sub
