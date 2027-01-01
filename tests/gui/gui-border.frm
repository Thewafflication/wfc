VERSION 5.00
Begin VB.Form frmBorder 
   Caption         =   "border"
   ClientHeight    =   4500
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   10800
   ScaleHeight     =   300
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   720
   StartUpPosition =   3  'Windows Default
   Begin guiborder.EdgeBox Uc 
      Height          =   1200
      Left            =   3000
      TabIndex        =   0
      Top             =   75
      Width           =   2400
   End
   Begin VB.TextBox txtNone 
      BorderStyle     =   0  'None
      Height          =   360
      Left            =   75
      TabIndex        =   1
      Top             =   75
      Width           =   1200
   End
   Begin VB.TextBox txtFixed 
      Height          =   360
      Left            =   1425
      TabIndex        =   2
      Top             =   75
      Width           =   1200
   End
   Begin VB.TextBox txtManyNone 
      BorderStyle     =   0  'None
      Height          =   750
      Left            =   75
      MultiLine       =   -1  'True
      TabIndex        =   3
      Top             =   525
      Width           =   1200
   End
   Begin VB.TextBox txtManyFixed 
      Height          =   750
      Left            =   1425
      MultiLine       =   -1  'True
      TabIndex        =   4
      Top             =   525
      Width           =   1200
   End
   Begin VB.TextBox txtBarsNone 
      BorderStyle     =   0  'None
      Height          =   900
      Left            =   75
      MultiLine       =   -1  'True
      ScrollBars      =   3  'Both
      TabIndex        =   5
      Top             =   1425
      Width           =   1200
   End
   Begin VB.TextBox txtBarsFixed 
      Height          =   900
      Left            =   1425
      MultiLine       =   -1  'True
      ScrollBars      =   3  'Both
      TabIndex        =   6
      Top             =   1425
      Width           =   1200
   End
   Begin VB.PictureBox picNone 
      BorderStyle     =   0  'None
      Height          =   600
      Left            =   3000
      TabIndex        =   7
      Top             =   1425
      Width           =   900
   End
   Begin VB.PictureBox picFixed 
      Height          =   600
      Left            =   4050
      TabIndex        =   8
      Top             =   1425
      Width           =   900
   End
   Begin VB.Frame fraNone 
      BorderStyle     =   0  'None
      Height          =   600
      Left            =   3000
      TabIndex        =   9
      Top             =   2175
      Width           =   900
   End
   Begin VB.Frame fraFixed 
      Height          =   600
      Left            =   4050
      TabIndex        =   10
      Top             =   2175
      Width           =   900
   End
   Begin VB.OLE oleNone 
      BorderStyle     =   0  'None
      Height          =   600
      Left            =   3000
      TabIndex        =   11
      Top             =   2925
      Width           =   900
   End
   Begin VB.OLE oleFixed 
      Height          =   600
      Left            =   4050
      TabIndex        =   12
      Top             =   2925
      Width           =   900
   End
   Begin VB.Label lblNone 
      BackColor       =   &H00C0FFFF&
      Caption         =   "H"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   5850
      TabIndex        =   13
      Top             =   75
      Width           =   900
   End
   Begin VB.Label lblFixed 
      BackColor       =   &H00C0FFFF&
      BorderStyle     =   1
      Caption         =   "H"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   7050
      TabIndex        =   14
      Top             =   75
      Width           =   900
   End
   Begin VB.Label lblEmpty 
      BackColor       =   &H00C0FFFF&
      BorderStyle     =   1
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   8250
      TabIndex        =   15
      Top             =   75
      Width           =   900
   End
   Begin VB.Label lblClear 
      BackColor       =   &H00C0FFFF&
      BackStyle       =   0
      BorderStyle     =   1
      Caption         =   "H"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   9450
      TabIndex        =   16
      Top             =   75
      Width           =   900
   End
   Begin VB.Label lblClearEmpty 
      BackColor       =   &H00C0FFFF&
      BackStyle       =   0
      BorderStyle     =   1
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   5850
      TabIndex        =   17
      Top             =   825
      Width           =   900
   End
   Begin VB.Label lblFlat 
      Appearance      =   0
      BackColor       =   &H00C0FFFF&
      BorderStyle     =   1
      Caption         =   "H"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   7050
      TabIndex        =   18
      Top             =   825
      Width           =   900
   End
   Begin VB.Label lblFlatEmpty 
      Appearance      =   0
      BackColor       =   &H00C0FFFF&
      BorderStyle     =   1
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   8250
      TabIndex        =   19
      Top             =   825
      Width           =   900
   End
   Begin VB.Label lblAuto 
      AutoSize        =   -1
      BackColor       =   &H00C0FFFF&
      BorderStyle     =   1
      Caption         =   "Hello"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   9450
      TabIndex        =   20
      Top             =   825
      Width           =   900
   End
   Begin VB.Image imgNone 
      Height          =   600
      Left            =   5850
      Top             =   1575
      Width           =   900
   End
   Begin VB.Image imgFixed 
      BorderStyle     =   1
      Height          =   600
      Left            =   7050
      Top             =   1575
      Width           =   900
   End
   Begin VB.Image imgFlat 
      Appearance      =   0
      BorderStyle     =   1
      Height          =   600
      Left            =   8250
      Top             =   1575
      Width           =   900
   End
   Begin VB.Image imgPicture 
      BorderStyle     =   1
      Height          =   600
      Left            =   9450
      Top             =   1575
      Width           =   900
   End
   Begin VB.Image imgStretch 
      BorderStyle     =   1
      Height          =   600
      Left            =   5850
      Stretch         =   -1
      Top             =   2325
      Width           =   900
   End
   Begin VB.PictureBox picFlat 
      Appearance      =   0
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   600
      Left            =   7050
      TabIndex        =   21
      Top             =   2325
      Width           =   900
   End
   Begin VB.PictureBox picFlatNone 
      Appearance      =   0
      BackColor       =   &H80000005&
      BorderStyle     =   0
      ForeColor       =   &H80000008&
      Height          =   600
      Left            =   8250
      TabIndex        =   22
      Top             =   2325
      Width           =   900
   End
   Begin VB.TextBox txtFlat 
      Appearance      =   0
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   360
      Left            =   9450
      TabIndex        =   23
      Top             =   2325
      Width           =   900
   End
   Begin VB.TextBox txtFlatNone 
      Appearance      =   0
      BackColor       =   &H80000005&
      BorderStyle     =   0
      ForeColor       =   &H80000008&
      Height          =   360
      Left            =   5850
      TabIndex        =   24
      Top             =   3075
      Width           =   900
   End
   Begin VB.TextBox txtFlatMany 
      Appearance      =   0
      BackColor       =   &H80000005&
      ForeColor       =   &H80000008&
      Height          =   660
      Left            =   7050
      MultiLine       =   -1
      ScrollBars      =   3
      TabIndex        =   25
      Top             =   3075
      Width           =   1050
   End
   Begin VB.OLE oleFlat 
      Appearance      =   0
      Height          =   600
      Left            =   5850
      TabIndex        =   26
      Top             =   3825
      Width           =   900
   End
   Begin VB.PictureBox picSource 
      AutoRedraw      =   -1
      BorderStyle     =   0
      Height          =   240
      Left            =   75
      ScaleMode       =   3
      TabIndex        =   27
      Top             =   3750
      Visible         =   0
      Width           =   300
   End
   Begin VB.PictureBox picHolder 
      BorderStyle     =   0
      Height          =   600
      Left            =   8250
      ScaleMode       =   1
      TabIndex        =   28
      Top             =   3075
      Width           =   2100
      Begin VB.Label lblInner 
         BackColor       =   &H00C0FFFF&
         BorderStyle     =   1
         Caption         =   "H"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
         ForeColor       =   &H000000FF&
         Height          =   450
         Left            =   75
         TabIndex        =   29
         Top             =   75
         Width           =   900
      End
      Begin VB.Image imgInner 
         BorderStyle     =   1
         Height          =   450
         Left            =   1125
         Top             =   75
         Width           =   900
      End
   End
   Begin VB.Frame fraHolder 
      BorderStyle     =   0
      Height          =   675
      Left            =   8250
      TabIndex        =   30
      Top             =   3750
      Width           =   2100
      Begin VB.Label lblFramed 
         BackColor       =   &H00C0FFFF&
         BorderStyle     =   1
         Caption         =   "H"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
         ForeColor       =   &H000000FF&
         Height          =   450
         Left            =   75
         TabIndex        =   31
         Top             =   150
         Width           =   900
      End
      Begin VB.Image imgFramed 
         BorderStyle     =   1
         Height          =   450
         Left            =   1125
         Top             =   150
         Width           =   900
      End
   End
   Begin VB.Label lblFlatAuto 
      Appearance      =   0  'Flat
      AutoSize        =   -1  'True
      BackColor       =   &H00C0FFFF&
      BorderStyle     =   1
      Caption         =   "Hello"
      BeginProperty Font 
         Name            =   "MS Sans Serif"
         Size            =   8.25
         Charset         =   0
         Weight          =   400
         Underline       =   0   'False
         Italic          =   0   'False
         Strikethrough   =   0   'False
      EndProperty
      ForeColor       =   &H000000FF&
      Height          =   600
      Left            =   1200
      TabIndex        =   40
      Top             =   3825
      Width           =   900
   End
   Begin VB.Image imgFlatPicture 
      Appearance      =   0  'Flat
      BorderStyle     =   1
      Height          =   600
      Left            =   2250
      Top             =   3825
      Width           =   900
   End
End
Attribute VB_Name = "frmBorder"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Public Sub Report()
    TextEdge "txtNone", txtNone.hWnd, txtNone.BorderStyle
    TextEdge "txtFixed", txtFixed.hWnd, txtFixed.BorderStyle
    TextEdge "txtManyNone", txtManyNone.hWnd, txtManyNone.BorderStyle
    TextEdge "txtManyFixed", txtManyFixed.hWnd, txtManyFixed.BorderStyle
    TextEdge "txtBarsNone", txtBarsNone.hWnd, txtBarsNone.BorderStyle
    TextEdge "txtBarsFixed", txtBarsFixed.hWnd, txtBarsFixed.BorderStyle
    Edge "picNone", picNone.hWnd, picNone.BorderStyle
    Edge "picFixed", picFixed.hWnd, picFixed.BorderStyle
    Edge "fraNone", fraNone.hWnd, fraNone.BorderStyle
    Edge "fraFixed", fraFixed.hWnd, fraFixed.BorderStyle
    Seen "oleNone", hWnd, 200, 215, oleNone.BorderStyle
    Seen "oleFixed", hWnd, 270, 215, oleFixed.BorderStyle
    Uc.Report
    TextEdge "txtFlat", txtFlat.hWnd, txtFlat.BorderStyle
    TextEdge "txtFlatNone", txtFlatNone.hWnd, txtFlatNone.BorderStyle
    TextEdge "txtFlatMany", txtFlatMany.hWnd, txtFlatMany.BorderStyle
    Edge "picFlat", picFlat.hWnd, picFlat.BorderStyle
    Note "    scale " & picFlat.ScaleWidth & "x" & picFlat.ScaleHeight
    Edge "picFlatNone", picFlatNone.hWnd, picFlatNone.BorderStyle
    Look hWnd, 720, 300
    Around "txtFlat", txtFlat, 0, 0
    Around "picFlat", picFlat, 0, 0
    Around "oleFlat", oleFlat, 0, 0
    Dim item As Variant
    For Each item In Array(lblNone, lblFixed, lblEmpty, lblClear, lblClearEmpty, lblFlat, lblFlatEmpty, lblAuto, lblFlatAuto)
        Around item.Name, item, 0, 0
        Ink item, 0, 0
    Next
    For Each item In Array(imgNone, imgFixed, imgFlat, imgPicture, imgStretch, imgFlatPicture)
        Around item.Name, item, 0, 0
    Next
    Around "lblInner", lblInner, 550, 205
    Ink lblInner, 550, 205
    Around "imgInner", imgInner, 550, 205
    Sides "lblFramed", 555, 260, 60, 30, lblFramed.BorderStyle
    FindRed 555, 260
    Sides "imgFramed", 625, 260, 60, 30, imgFramed.BorderStyle
End Sub

Private Sub Form_Load()
    picSource.Line (0, 0)-(19, 15), vbGreen, BF
    Set imgPicture.Picture = picSource.Image
    Set imgStretch.Picture = picSource.Image
    Set imgFlatPicture.Picture = picSource.Image
End Sub

' What lies on the edges of a control without a window.
Private Sub Around(ByVal label As String, ByVal item As Object, ByVal x As Long, ByVal y As Long)
    Sides label, x + Pixels(item, item.Left), y + Pixels(item, item.Top), Pixels(item, item.Width), Pixels(item, item.Height), item.BorderStyle
End Sub

' Where the first red of a label is, from its corner.
Private Sub Ink(ByVal item As Object, ByVal x As Long, ByVal y As Long)
    FindRed x + Pixels(item, item.Left), y + Pixels(item, item.Top)
End Sub

' On the form the scale is pixels, in the picture box twips.
Private Function Pixels(ByVal item As Object, ByVal value As Single) As Long
    If item.Container Is Me Then Pixels = CLng(value) Else Pixels = CLng(value / 15)
End Function

Public Sub Change(ByVal none As Integer, ByVal fixed As Integer)
    On Error Resume Next
    txtNone.BorderStyle = none
    If Err.Number <> 0 Then Note "  txtNone error " & Err.Number: Err.Clear
    txtFixed.BorderStyle = fixed
    If Err.Number <> 0 Then Note "  txtFixed error " & Err.Number: Err.Clear
    txtManyNone.BorderStyle = none
    If Err.Number <> 0 Then Note "  txtManyNone error " & Err.Number: Err.Clear
    txtManyFixed.BorderStyle = fixed
    If Err.Number <> 0 Then Note "  txtManyFixed error " & Err.Number: Err.Clear
    txtBarsNone.BorderStyle = none
    If Err.Number <> 0 Then Note "  txtBarsNone error " & Err.Number: Err.Clear
    txtBarsFixed.BorderStyle = fixed
    If Err.Number <> 0 Then Note "  txtBarsFixed error " & Err.Number: Err.Clear
    picNone.BorderStyle = none
    If Err.Number <> 0 Then Note "  picNone error " & Err.Number: Err.Clear
    picFixed.BorderStyle = fixed
    If Err.Number <> 0 Then Note "  picFixed error " & Err.Number: Err.Clear
    fraNone.BorderStyle = none
    If Err.Number <> 0 Then Note "  fraNone error " & Err.Number: Err.Clear
    fraFixed.BorderStyle = fixed
    If Err.Number <> 0 Then Note "  fraFixed error " & Err.Number: Err.Clear
    oleNone.BorderStyle = none
    If Err.Number <> 0 Then Note "  oleNone error " & Err.Number: Err.Clear
    oleFixed.BorderStyle = fixed
    If Err.Number <> 0 Then Note "  oleFixed error " & Err.Number: Err.Clear
    Uc.Change none, fixed
    Dim item As Variant
    For Each item In Array(txtFlatNone, picFlatNone, lblNone, imgNone)
        item.BorderStyle = none
        If Err.Number <> 0 Then Note "  " & item.Name & " error " & Err.Number: Err.Clear
    Next
    For Each item In Array(txtFlat, txtFlatMany, picFlat, oleFlat, lblFixed, lblEmpty, lblClear, lblClearEmpty, lblFlat, lblFlatEmpty, lblAuto, lblFlatAuto, imgFixed, imgFlat, imgPicture, imgStretch, imgFlatPicture, lblInner, imgInner, lblFramed, imgFramed)
        item.BorderStyle = fixed
        If Err.Number <> 0 Then Note "  " & item.Name & " error " & Err.Number: Err.Clear
    Next
End Sub

Public Sub Refuse()
    On Error Resume Next
    Dim item As Variant
    For Each item In Array(txtNone, lblNone, imgNone)
        Err.Clear
        item.BorderStyle = 2
        Note "  " & item.Name & " error " & Err.Number & ", still " & item.BorderStyle
    Next
End Sub

' Appearance can be changed at run time too.
Public Sub Flatten(ByVal look As Integer)
    Dim item As Object
    For Each item In Controls
        Select Case item.Name
            Case "txtNone", "txtFixed", "picNone", "picFixed", "oleFixed", "lblFixed", "lblEmpty", "lblAuto", "imgFixed", "imgPicture", "lblInner"
                item.Appearance = look
        End Select
    Next
End Sub

Public Sub ReportFlat()
    TextEdge "txtNone", txtNone.hWnd, txtNone.BorderStyle
    TextEdge "txtFixed", txtFixed.hWnd, txtFixed.BorderStyle
    Edge "picNone", picNone.hWnd, picNone.BorderStyle
    Edge "picFixed", picFixed.hWnd, picFixed.BorderStyle
    Note "    scale " & picFixed.ScaleWidth & "x" & picFixed.ScaleHeight
    Note "    colors " & Hex$(txtFixed.BackColor) & " " & Hex$(picFixed.BackColor) & " " & Hex$(oleFixed.BackColor) & " " & Hex$(lblFixed.BackColor)
    Note "    texts " & Hex$(txtFixed.ForeColor) & " " & Hex$(picFixed.ForeColor) & " " & Hex$(lblFixed.ForeColor)
    Look hWnd, 720, 300
    Around "oleFixed", oleFixed, 0, 0
    Around "lblFixed", lblFixed, 0, 0
    Ink lblFixed, 0, 0
    Around "lblEmpty", lblEmpty, 0, 0
    Around "lblAuto", lblAuto, 0, 0
    Ink lblAuto, 0, 0
    Around "imgFixed", imgFixed, 0, 0
    Around "imgPicture", imgPicture, 0, 0
    Around "lblInner", lblInner, 550, 205
End Sub
