VERSION 5.00
Begin VB.Form Places
   Caption         =   "Places"
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   9000
   LinkTopic       =   "Places"
   ScaleHeight     =   6000
   ScaleWidth      =   9000
   Begin VB.PictureBox box
      Height          =   2000
      Index           =   0
      Left            =   0
      ScaleHeight     =   1940
      ScaleWidth      =   2940
      TabIndex        =   0
      Top             =   0
      Width           =   3000
      Begin VB.TextBox inner
         Height          =   300
         Left            =   100
         TabIndex        =   1
         Top             =   100
         Width           =   900
      End
   End
   Begin VB.PictureBox pix
      Height          =   2000
      Left            =   4000
      ScaleHeight     =   129
      ScaleMode       =   3  'Pixel
      ScaleWidth      =   196
      TabIndex        =   2
      Top             =   0
      Width           =   3000
   End
   Begin VB.Frame fra
      Caption         =   "fra"
      Height          =   1500
      Left            =   0
      TabIndex        =   3
      Top             =   3000
      Width           =   3000
      Begin VB.Label lab
         Caption         =   "lab"
         Height          =   300
         Left            =   150
         TabIndex        =   4
         Top             =   300
         Width           =   600
      End
   End
   Begin VB.CommandButton cmd
      Caption         =   "cmd"
      Height          =   450
      Left            =   600
      TabIndex        =   5
      Top             =   5000
      Width           =   1200
   End
   Begin VB.TextBox arr
      Height          =   300
      Index           =   0
      Left            =   300
      TabIndex        =   6
      Top             =   4600
      Width           =   900
   End
End
Attribute VB_Name = "Places"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Set control.Container moves a control to another holder. It keeps its place
' and size, told in the units of the new one. The answers are those of VB6.

Private Sub Where(ByVal what As String, ByVal c As Object)
    Dim h As String
    h = c.Container.Name
    On Error Resume Next
    h = h & "(" & c.Container.Index & ")"
    On Error GoTo 0
    Say what & ": " & h & " " & c.Left & "," & c.Top & "," & c.Width & "," & c.Height
End Sub

Private Sub Try(ByVal what As String, ByVal c As Object, ByVal holder As Object)
    On Error Resume Next
    Set c.Container = holder
    Say what & ": error " & Err.Number & " " & Err.Description
    On Error GoTo 0
    Where "  now", c
End Sub

Public Sub Check()
    Where "inner", inner
    Load box(1)
    box(1).Move 0, 2000
    Try "inner to box(1)", inner, box(1)
    Load arr(1)
    Try "arr(1) to box(1)", arr(1), box(1)
    Where "arr(0)", arr(0)
    Load arr(2)
    Where "arr(2)", arr(2)
    Try "cmd to pix", cmd, pix
    Try "cmd to fra", cmd, fra
    Try "lab to pix", lab, pix
    Try "cmd to form", cmd, Me
    Try "cmd to a text box", cmd, inner
    Try "cmd to nothing", cmd, Nothing
    Try "fra to pix", fra, pix
    Try "pix to fra inside it", pix, fra
    Try "pix to itself", pix, pix
End Sub
