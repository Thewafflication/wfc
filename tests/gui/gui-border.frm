VERSION 5.00
Begin VB.Form frmBorder 
   Caption         =   "border"
   ClientHeight    =   3750
   ClientLeft      =   1500
   ClientTop       =   1500
   ClientWidth     =   5700
   ScaleHeight     =   250
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   380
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
End Sub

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
End Sub

Public Sub Refuse()
    On Error Resume Next
    txtNone.BorderStyle = 2
    Note "  error " & Err.Number & ", still " & txtNone.BorderStyle
End Sub
