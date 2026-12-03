Attribute VB_Name = "Events"
' The event-order part of control-probe-5 (MP-0010 WP-3): each step of
' RunEvents records the events its statements raised, in order, as one
' line "Events | <step> | order = <events>". Paint is not recorded: when
' Windows paints is not part of the language. A form stays visible while
' the other is hidden, so that the program keeps the foreground.
Option Explicit

Public Trace As String
Public CancelValidate As Boolean
Public CancelUnload As Boolean

Public Sub Ev(ByVal text As String)
    If Len(Trace) > 0 Then Trace = Trace & " "
    Trace = Trace & text
End Sub

Private Sub Done(ByVal name As String)
    Dim label As String
    If Err.Number <> 0 Then
        Ev "err" & Err.Number
        Err.Clear
    End If
    label = "Events | " & name & " | order"
    If Want(label) Then Rec label, Trace
    Err.Clear
    Trace = ""
End Sub

Public Sub RunEvents()
    On Error Resume Next
    Trace = ""
    Load frmEvA
    Done "load"
    frmEvA.Show
    DoEvents
    Done "show"
    frmEvA.Text2.SetFocus
    DoEvents
    Done "setfocus"
    CancelValidate = True
    frmEvA.Text1.SetFocus
    DoEvents
    Ev "active=" & frmEvA.ActiveControl.Name
    Done "validate-cancel"
    CancelValidate = False
    frmEvA.Text1.SetFocus
    DoEvents
    Ev "active=" & frmEvA.ActiveControl.Name
    Done "validate"
    frmEvB.Show
    DoEvents
    Done "second-form"
    frmEvA.Show
    DoEvents
    Done "first-again"
    frmEvA.Hide
    DoEvents
    Done "hide"
    frmEvA.Show
    DoEvents
    Done "show-again"
    Unload frmEvB
    DoEvents
    Done "unload-second"
    CancelUnload = True
    Unload frmEvA
    DoEvents
    Ev "forms=" & Forms.Count
    Done "queryunload-cancel"
    CancelUnload = False
    Unload frmEvA
    DoEvents
    Ev "forms=" & Forms.Count
    Done "unload"
    Set frmEvA = Nothing
    Done "terminate"
    Ev "caption=" & frmEvA.Caption
    Done "implicit-load"
    Unload frmEvA
    Set frmEvA = Nothing
    Done "implicit-unload"
    Set frmEvB = Nothing
    Done "terminate-second"
End Sub
