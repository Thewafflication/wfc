VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Mnemonic"
   Begin VB.Label Label1
      Caption         =   "&Name"
      TabIndex        =   0
   End
   Begin VB.TextBox Text1
      TabIndex        =   1
   End
   Begin VB.Label Label2
      Caption         =   "&Other"
      UseMnemonic     =   0   'False
      TabIndex        =   2
   End
   Begin VB.TextBox Text2
      TabIndex        =   3
   End
   Begin VB.TextBox Text3
      TabIndex        =   4
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' A Label's access key moves the focus to the next control in tab order;
' with UseMnemonic False the ampersand is text and the key does nothing
' (REQ-0117).
Private Sub Form_Load()
    Print "start "; Label2.UseMnemonic
End Sub
Private Sub Text1_GotFocus(): Print "got1": End Sub
Private Sub Text2_GotFocus(): Print "got2": End Sub
Private Sub Text3_GotFocus(): Print "got3": End Sub
