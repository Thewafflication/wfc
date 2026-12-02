VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Frx text"
   Begin VB.Label Label1
      Caption         =   $"253-form-frx-text.frx":0000
      Height          =   495
      Width           =   8175
   End
   Begin VB.TextBox Text1
      Height          =   600
      MultiLine       =   -1  'True
      Text            =   $"253-form-frx-text.frx":0046
      Top             =   600
      Width           =   3000
   End
End
Attribute VB_Name = "Form1"
Option Explicit
Private Sub Form_Load()
    Debug.Print Label1.Caption
    Debug.Print Len(Label1.Caption); AscW(Mid$(Label1.Caption, 51, 1))
    Debug.Print Replace(Text1.Text, vbCrLf, "|")
    Unload Me
End Sub
