VERSION 5.00
Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0"; "MSCOMCTL.OCX"
Begin VB.Form frmListViewNative
   Caption         =   "running"
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4800
   LinkTopic       =   "frmListViewNative"
   ScaleHeight     =   3000
   ScaleWidth      =   4800
   StartUpPosition =   3  'Windows Default
   Begin MSComctlLib.ListView ListView1
      Height          =   2400
      Left            =   120
      TabIndex        =   0
      Top             =   120
      Width           =   4500
      _ExtentX        =   7938
      _ExtentY        =   4233
      View            =   3
      LabelWrap       =   -1  'True
      HideSelection   =   -1  'True
      _Version        =   393217
      ForeColor       =   -2147483640
      BackColor       =   -2147483643
      BorderStyle     =   1
      Appearance      =   1
      NumItems        =   0
   End
   Begin VB.Timer tmr
      Interval        =   300
      Left            =   4200
      Top             =   2400
   End
End
Attribute VB_Name = "frmListViewNative"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' A program that gives its ListView header dragging and a column order
' through the hWnd keeps both when it adds a row, as in VB6 (the rows are
' put in the window again, which must not reset its extended style).
Private Declare Function SendMessage Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, lParam As Any) As Long
Private Declare Function SendMessageL Lib "user32" Alias "SendMessageA" (ByVal hWnd As Long, ByVal wMsg As Long, ByVal wParam As Long, ByVal lParam As Long) As Long
Private stage As Long

Private Function State() As String
    Dim order(2) As Long
    SendMessage ListView1.hWnd, &H103B, 3, order(0)
    State = "order " & order(0) & order(1) & order(2) & " drag " & ((SendMessageL(ListView1.hWnd, &H1037, 0, 0) And &H10) <> 0)
End Function

Private Sub Form_Load()
    ListView1.ColumnHeaders.Add , , "Offset", 900
    ListView1.ColumnHeaders.Add , , "Description", 1800
    ListView1.ColumnHeaders.Add , , "Value", 900
    With ListView1.ListItems.Add(, , "00")
        .SubItems(1) = "Header"
        .SubItems(2) = "00"
    End With
End Sub

Private Sub tmr_Timer()
    Dim order(2) As Long
    stage = stage + 1
    Select Case stage
    Case 1
        SendMessageL ListView1.hWnd, &H1036, &H10, &H10
        order(0) = 1: order(1) = 0: order(2) = 2
        SendMessage ListView1.hWnd, &H103A, 3, order(0)
    Case 2
        With ListView1.ListItems.Add(, , "01")
            .SubItems(1) = "Manufacturer"
            .SubItems(2) = "4C2D"
        End With
    Case 3
        If State() = "order 102 drag True" Then Finish "ok" Else Finish "after ListItems.Add: " & State()
    End Select
End Sub

' Shows the result in the caption, which the UI script reads; with a
' command line (a VB6 build of the test) also writes it to a file.
Private Sub Finish(ByVal result As String)
    tmr.Enabled = False
    Caption = result
    If Command$ <> "" Then
        Dim f As Integer
        f = FreeFile
        Open App.Path & "\" & Command$ & ".txt" For Output As #f
        Print #f, result
        Close #f
    End If
End Sub
