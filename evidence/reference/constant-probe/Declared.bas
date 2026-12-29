Attribute VB_Name = "Declared"
Option Explicit

Private Const C1 As Integer = "7"
Private Const C2 As Long = "7.6"
Private Const C3 As Double = "1.5"
Private Const C4 As Single = "1.5"
Private Const C5 As Currency = "1.23455"
Private Const C6 As Currency = 1.00025
Private Const C7 As Currency = 0.00015
Private Const C8 As Currency = -1.5
Private Const C9 As Currency = 922337203685477.5807@
Private Const C10 As Currency = 1E+14
Private Const C11 As Integer = 2.5
Private Const C12 As Integer = 3.5
Private Const C13 As Long = -0.5
Private Const C14 As Boolean = 0.4
Private Const C15 As Boolean = 2
Private Const C16 As Date = -1.5
Private Const C17 As Date = 36526
Private Const C18 As String = 1.5!
Private Const C19 As String = 0.1
Private Const C20 As String = -3
Private Const C21 As String = True
Private Const C22 As String = 1.50@
Private Const C23 As Boolean = "True"
Private Const C24 As Date = "36526"
Private Const C25@ = 2.5

Public Sub Run()
    Rec "As Integer = '7'", C1
    Rec "As Long = '7.6'", C2
    Rec "As Double = '1.5'", C3
    Rec "As Single = '1.5'", C4
    Rec "As Currency = '1.23455'", C5
    Rec "As Currency = 1.00025", C6
    Rec "As Currency = 0.00015", C7
    Rec "As Currency = -1.5", C8
    Rec "As Currency = 922337203685477.5807@", C9
    Rec "As Currency = 1E+14", C10
    Rec "As Integer = 2.5", C11
    Rec "As Integer = 3.5", C12
    Rec "As Long = -0.5", C13
    Rec "As Boolean = 0.4", C14
    Rec "As Boolean = 2", C15
    Rec "As Date = -1.5", C16
    Rec "As Date = 36526", C17
    Rec "As String = 1.5!", C18
    Rec "As String = 0.1", C19
    Rec "As String = -3", C20
    Rec "As String = True", C21
    Rec "As String = 1.50@", C22
    Rec "As Boolean = 'True'", C23
    Rec "As Date = '36526'", C24
    Rec "@ = 2.5", C25@
End Sub
