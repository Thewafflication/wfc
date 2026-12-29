VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Shortcuts"
   ClientHeight    =   2400
   ClientWidth     =   5760
   Begin VB.Menu mnuFile
      Caption         =   "&File"
      Begin VB.Menu mnuOpen
         Caption         =   "&Open..."
         Shortcut        =   ^O
      End
      Begin VB.Menu mnuRun
         Caption         =   "&Run"
         Shortcut        =   +^{F8}
      End
      Begin VB.Menu mnuSep
         Caption         =   "-"
      End
      Begin VB.Menu mnuMore
         Caption         =   "&More"
         Begin VB.Menu mnuInner
            Caption         =   "&Inner"
         End
      End
      Begin VB.Menu mnuExit
         Caption         =   "E&xit"
      End
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' The text-mode host shows a menu item's Shortcut beside it (Alt+F opens the
' menu; the screen is printed when the keys end).
