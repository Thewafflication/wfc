VERSION 5.00
Begin VB.Form Form1
   Caption         =   "Check list"
   Begin VB.ListBox List1
      Height          =   1500
      Style           =   1  'Checkbox
      Width           =   2500
   End
End
Attribute VB_Name = "Form1"
Option Explicit
' A ListBox with check boxes (REQ-0122), as measured from a VB6-compiled
' probe: it starts with a current item; a changed Selected makes the item
' current and raises ItemCheck, then Click; ListIndex raises only Click;
' Space raises Click, then ItemCheck.
Private Sub Rep(ByVal name As String)
    Dim i As Integer, st As String
    For i = 0 To List1.ListCount - 1
        st = st & IIf(List1.Selected(i), "1", "0")
    Next
    Debug.Print name & " | idx=" & List1.ListIndex & " sel=" & st & _
        " count=" & List1.SelCount
End Sub
Private Sub Form_Load()
    List1.AddItem "zero"
    List1.AddItem "one"
    List1.AddItem "two"
    Rep "start"
    List1.Selected(1) = True
    Rep "code-check-1"
    List1.Selected(1) = True
    Rep "code-check-1-again"
    List1.Selected(1) = False
    Rep "code-uncheck-1"
    List1.ListIndex = 2
    Rep "listindex-2"
End Sub
Private Sub List1_KeyUp(KeyCode As Integer, Shift As Integer)
    Rep "space"
    List1.Clear
    Rep "clear"
End Sub
Private Sub List1_Click()
    Debug.Print "Click(" & List1.ListIndex & ")"
End Sub
Private Sub List1_ItemCheck(Item As Integer)
    Debug.Print "ItemCheck(" & Item & "," & _
        IIf(List1.Selected(Item), "1", "0") & "," & List1.ListIndex & ")"
End Sub
