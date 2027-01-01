VERSION 5.00
Begin VB.Form frmHost 
   BorderStyle     =   0  'None
   Caption         =   "Host"
   ClientHeight    =   4000
   ClientLeft      =   -60000
   ClientTop       =   0
   ClientWidth     =   6000
   StartUpPosition =   0  'Manual
   Begin VB.Timer tmrDone 
      Enabled         =   0   'False
      Interval        =   100
      Left            =   5000
      Top             =   3000
   End
End
Attribute VB_Name = "frmHost"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
' Shows two controls of Gadgets.ocx, which it knows by their ProgID only, and
' writes what they do to the file Host.txt.
Private WithEvents First As VBControlExtender
Attribute First.VB_VarHelpID = -1
Private WithEvents Second As VBControlExtender
Attribute Second.VB_VarHelpID = -1

Private Sub Note(ByVal text As String)
    Dim file As Integer
    file = FreeFile
    Open App.Path & "\Host.txt" For Append As #file
    Print #file, text
    Close #file
End Sub

Private Sub Form_Load()
    Set First = Controls.Add("Gadgets.Meter", "ctlFirst")
    First.Move 150, 150, 3000, 1500
    First.Visible = True
    Set Second = Controls.Add("Gadgets.Meter", "ctlSecond")
    Second.Move 150, 1800, 1800, 900
    Second.Visible = True
    First.object.Level = 12
    Second.object.Title = "two"
    Second.object.Shape = 1
    Note "Level " & First.object.Level & ", " & Second.object.Level
    Note "Title " & First.object.Title & ", " & Second.object.Title
    Note "Shape " & First.object.Shape & ", " & Second.object.Shape
    Dim meter As Object
    Set meter = First.object
    On Error Resume Next
    meter.Level = -1
    Note "Error " & Err.Number
    On Error GoTo 0
    First.object.Start
End Sub

Private Sub First_ObjectEvent(Info As EventInfo)
    Note "First " & Info.Name & Values(Info)
    If Info.Name = "Beaten" Then
        If Info.EventParameters(0).Value = 3 Then tmrDone.Enabled = True
    End If
End Sub

Private Sub Second_ObjectEvent(Info As EventInfo)
    Note "Second " & Info.Name & Values(Info)
End Sub

Private Function Values(Info As EventInfo) As String
    Dim item As EventParameter
    For Each item In Info.EventParameters
        Values = Values & " " & item.Name & "=" & item.Value
    Next
End Function

Private Sub tmrDone_Timer()
    tmrDone.Enabled = False
    First.Width = 3600
    DoEvents
    Note First.object.Describe
    Note Second.object.Describe
    Set First = Nothing
    Controls.Remove "ctlFirst"
    Note "Removed"
    Second.object.Level = 3
    Unload Me
End Sub
