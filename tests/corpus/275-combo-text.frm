VERSION 5.00
Begin VB.Form Form1
   ClientHeight    =   3000
   ClientWidth     =   3000
   Begin VB.ComboBox Cbo
      Style           =   0
      Height          =   900
      Top             =   0
      Width           =   1500
   End
   Begin VB.ComboBox Si
      Style           =   1
      Height          =   900
      Top             =   900
      Width           =   1500
   End
   Begin VB.ComboBox Dl
      Style           =   2
      Height          =   900
      Top             =   2000
      Width           =   1500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_PredeclaredId = True
Option Explicit
' ListIndex, Text and the selection of a ComboBox (VB6 trace).
Private Sub Cbo_Change()
    Ev "  change " & Cbo.Text & " " & Cbo.ListIndex
End Sub
Private Sub Cbo_Click()
    Ev "  click " & Cbo.Text & " " & Cbo.ListIndex
End Sub
Private Sub Si_Change()
    Ev "  change " & Si.Text & " " & Si.ListIndex
End Sub
Private Sub Si_Click()
    Ev "  click " & Si.Text & " " & Si.ListIndex
End Sub
Private Sub Dl_Change()
    Ev "  change " & Dl.Text & " " & Dl.ListIndex
End Sub
Private Sub Dl_Click()
    Ev "  click " & Dl.Text & " " & Dl.ListIndex
End Sub
Private Sub T(c As ComboBox)
    On Error Resume Next
    c.AddItem "first": c.AddItem "second": c.AddItem "First": c.AddItem "third"
    Ev "c.AddItem 'first': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = 1
    Ev "c.ListIndex = 1: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = 1
    Ev "c.ListIndex = 1: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Text = "second"
    Ev "c.Text = 'second': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Text = "FIRST"
    Ev "c.Text = 'FIRST': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Text = "nothing"
    Ev "c.Text = 'nothing': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Text = "sec"
    Ev "c.Text = 'sec': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Text = ""
    Ev "c.Text = '': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = 2
    Ev "c.ListIndex = 2: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = -1
    Ev "c.ListIndex = -1: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = 3
    Ev "c.ListIndex = 3: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.RemoveItem 3
    Ev "c.RemoveItem 3: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = 2
    Ev "c.ListIndex = 2: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.RemoveItem 0
    Ev "c.RemoveItem 0: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.List(1) = "new"
    Ev "c.List(1) = 'new': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = 0
    Ev "c.ListIndex = 0: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.List(0) = "other"
    Ev "c.List(0) = 'other': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.AddItem "zero", 0
    Ev "c.AddItem 'zero', 0: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Clear
    Ev "c.Clear: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Text = "x"
    Ev "c.Text = 'x': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.Clear
    Ev "c.Clear: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.AddItem "y"
    Ev "c.AddItem 'y': " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = 5
    Ev "c.ListIndex = 5: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
    c.ListIndex = -2
    Ev "c.ListIndex = -2: " & c.ListIndex & " [" & c.Text & "] " & c.ListCount & " err " & Err.Number & " " & Err.Description: Err.Clear
End Sub
Private Sub Sh(c As ComboBox, n As String)
    Ev n & ": " & c.SelStart & " " & c.SelLength & " [" & c.SelText & "] [" & c.Text & "] " & c.ListIndex
End Sub
Private Sub Sel(c As ComboBox)
    On Error Resume Next
    Sh c, "new"
    c.Text = "combo words": Sh c, "text"
    c.SelStart = 0: c.SelLength = 5: Sh c, "select"
    c.SelText = "Xy": Sh c, "replace"
    c.SelStart = 3: c.SelLength = 99: Sh c, "long"
    c.SelStart = 99: Sh c, "far"
    c.SelStart = 2: Sh c, "start only"
    c.SelText = "": Sh c, "insert nothing"
    c.SelText = "ab": Sh c, "insert"
    c.SelLength = -1: Ev "err " & Err.Number: Err.Clear
    c.AddItem "first": c.AddItem "second"
    c.ListIndex = 1: Sh c, "pick"
    c.SelStart = 1: c.SelLength = 2: c.SelText = "": Sh c, "cut"
    c.Text = "first": Sh c, "match"
    c.Text = "": Sh c, "empty"
End Sub
Private Sub Form_Load()
    Ev "# dropdown": T Cbo
    Ev "# simple": T Si
    Ev "# list": T Dl
    Ev "# selection": Sel Cbo: Sel Si
    Unload Me
End Sub
