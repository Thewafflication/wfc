VERSION 5.00
Begin VB.Form PreviewAudit
   Caption = "Preview audit"
   ClientWidth = 7800
   ClientHeight = 4200
   Begin VB.CommandButton Button1
      Caption = "Button"
      Left = 180
      Top = 180
      Width = 1320
      Height = 400
   End
   Begin VB.Shape Shape1
      Shape = 2
      Left = 150
      Top = 960
      Width = 1560
      Height = 900
   End
   Begin VB.Line Line1
      X1 = 200
      X2 = 1700
      Y1 = 2200
      Y2 = 1600
   End
   Begin VB.Timer Timer1
      Interval = 500
      Left = 180
      Top = 2700
   End
   Begin VB.DirListBox Dir1
      Left = 2050
      Top = 175
      Width = 1550
      Height = 920
   End
   Begin VB.FileListBox File1
      Left = 2050
      Top = 1250
      Width = 1550
      Height = 920
   End
   Begin Vendor.Unknown Widget1
      Left = 3900
      Top = 150
      Width = 2900
      Height = 720
   End
   Begin VB.Image Image1
      Left = 3900
      Top = 1740
      Width = 900
      Height = 900
      Stretch = -1
      Picture = "Form1.frx":048A
   End
   Begin MSComctlLib.ProgressBar ProgressBar1
      Left = 3900
      Top = 1100
      Width = 2900
      Height = 420
      Min = 10
      Max = 110
      Value = 60
   End
End
Attribute VB_Name = "PreviewAudit"
Attribute VB_PredeclaredId = True
Option Explicit
