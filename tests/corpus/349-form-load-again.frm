VERSION 5.00
Object = "{831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0"; "MSCOMCTL.OCX"
Begin VB.Form A
   Caption         =   "A"
   Begin VB.ListBox L
      Height = 900
      Width = 900
   End
   Begin VB.ComboBox C
      Width = 900
      Text = "as designed"
   End
   Begin MSComctlLib.ListView V
      Height = 900
      Width = 900
   End
   Begin MSComctlLib.TreeView T
      Height = 900
      Width = 900
   End
   Begin MSComctlLib.TabStrip S
      Height = 900
      Width = 900
   End
End
Attribute VB_Name = "A"
