VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Popup"
   ClientHeight    =   2880
   ClientWidth     =   5760
   Begin VB.Menu mnuPop
      Caption         =   "Pop"
      Visible         =   0   'False
      Begin VB.Menu mnuCopy
         Caption         =   "&Copy"
         Shortcut        =   ^C
      End
      Begin VB.Menu mnuLine
         Caption         =   "-"
      End
      Begin VB.Menu mnuMore
         Caption         =   "&More"
         Begin VB.Menu mnuInner
            Caption         =   "&Inner"
         End
      End
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' PopupMenu with scripted answers: the menu's Click, then that of the chosen
' item, both before the method returns, as measured with VB6. Without an
' answer nobody chooses. Error 428: the menu has no items.
Private Sub Form_Click()
    PopupMenu mnuPop
    Print "after Copy"
    Me.PopupMenu mnuPop, vbPopupMenuRightButton, 100, 100, mnuCopy
    Print "after Inner"
    PopupMenu mnuPop
    Print "after none"
    On Error Resume Next
    PopupMenu mnuCopy
    Print Err.Number; Err.Description
    Err.Clear
    PopupMenu mnuPop, DefaultMenu:=mnuMore
    Print Err.Number; Err.Description
    Err.Clear
    PopupMenu Nothing
    Print Err.Number; Err.Description
End Sub
Private Sub mnuPop_Click()
    Print "Pop"
End Sub
Private Sub mnuCopy_Click()
    Print "Copy"
    PopupMenu mnuMore
End Sub
Private Sub mnuMore_Click()
    Print "More"
End Sub
Private Sub mnuInner_Click()
    Print "Inner"
End Sub
