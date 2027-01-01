VERSION 5.00
Begin VB.UserControl EdgeBox 
   ClientHeight    =   1200
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   2400
   ScaleHeight     =   80
   ScaleMode       =   3  'Pixel
   ScaleWidth      =   160
   Begin VB.TextBox txtNone 
      BorderStyle     =   0  'None
      Height          =   1050
      Left            =   75
      MultiLine       =   -1  'True
      ScrollBars      =   2  'Vertical
      TabIndex        =   0
      Top             =   75
      Width           =   1050
   End
   Begin VB.TextBox txtFixed 
      Height          =   450
      Left            =   1200
      TabIndex        =   1
      Top             =   75
      Width           =   1050
   End
End
Attribute VB_Name = "EdgeBox"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit

Public Sub Report()
    TextEdge "inner many lines", txtNone.hWnd, txtNone.BorderStyle
    TextEdge "inner one line", txtFixed.hWnd, txtFixed.BorderStyle
End Sub
Public Sub Change(ByVal none As Integer, ByVal fixed As Integer)
    txtNone.BorderStyle = none
    txtFixed.BorderStyle = fixed
End Sub
