VERSION 5.00
Begin VB.UserControl Gauge
   ClientHeight    =   600
   ClientWidth     =   1800
   ScaleHeight     =   600
   ScaleWidth      =   1800
   ToolboxBitmap   =   "Gauge.ctx":0000
   Begin VB.Image imgNeedle
      Height          =   255
      Left            =   0
      Picture         =   "Gauge.ctx":0312
      Top             =   0
      Width           =   255
   End
End
Attribute VB_Name = "Gauge"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
