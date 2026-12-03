VERSION 5.00
Begin VB.Form Form1
   Caption         =   "ZOrder"
   ClientHeight    =   3000
   ClientWidth     =   4000
   Begin VB.Shape Shape1
      BackColor       =   &H000000FF&
      BackStyle       =   1  'Opaque
      Height          =   600
      Left            =   150
      Top             =   1500
      Width           =   1200
   End
   Begin VB.Shape Shape2
      BackColor       =   &H0000FF00&
      BackStyle       =   1  'Opaque
      Height          =   600
      Left            =   750
      Top             =   1800
      Width           =   1200
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' ZOrder of the controls drawn on a form (REQ-0111), as a VB6-compiled
' probe showed: the first in the form file is in front; ZOrder 1 sends a
' control to the back, ZOrder 0 brings it to the front.
Private Function Top() As String
    Refresh
    DoEvents
    Select Case Point(1050, 1950)
    Case vbRed: Top = "red"
    Case vbGreen: Top = "green"
    Case Else: Top = Hex$(Point(1050, 1950))
    End Select
End Function
Private Sub Form_Activate()
    Debug.Print "design "; Top()
    Shape1.ZOrder 1
    Debug.Print "shape1-back "; Top()
    Shape1.ZOrder 0
    Debug.Print "shape1-front "; Top()
    Shape2.ZOrder
    Debug.Print "shape2-front "; Top()
    Unload Me
End Sub
