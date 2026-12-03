VERSION 5.00
Begin VB.MDIForm MDIForm1
   Caption         =   "MDI"
End
Attribute VB_Name = "MDIForm1"
Option Explicit
Private Sub MDIForm_Load(): Ev "M.Load": End Sub
Private Sub MDIForm_Activate()
    Ev "M.Activate"
    If Started Then Exit Sub
    Started = True
    Done "start"
    Load Child1
    DoEvents
    Done "load-child1"
    Child1.Show
    DoEvents
    Done "show-child1"
    Child2.Show
    DoEvents
    Done "show-child2"
    Child1.SetFocus
    DoEvents
    Done "focus-child1"
    Unload Child1
    DoEvents
    Done "unload-child1"
    Unload Child2
    DoEvents
    Done "unload-child2"
    Unload Me
End Sub
Private Sub MDIForm_Deactivate(): Ev "M.Deactivate": End Sub
