VERSION 5.00
Begin VB.Form Form1
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   Begin Project1.Meter One
      Height          =   900
      Left            =   120
      Top             =   240
      Width           =   1500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private WithEvents Ext As VBControlExtender
Private Started As Boolean
Private Mode As Long
Private Sub One_Changed(ByVal NewValue As String, Cancel As Boolean, _
    Count As Long)
    Ev "One_Changed " & NewValue & " " & Cancel & " " & Count
    Count = Count + 1
End Sub
Private Sub Show_Error(ByVal what As String)
    If Err.Number <> 0 Then Ev what & " " & Err.Number & " " & Err.Description
    Err.Clear
End Sub
Private Sub Ext_ObjectEvent(Info As EventInfo)
    Dim p As EventParameter
    Dim i As Long
    On Error Resume Next
    Ev "ObjectEvent " & Info.Name & " " & Info.EventParameters.Count & " " & _
        TypeName(Info) & " " & TypeName(Info.EventParameters)
    For Each p In Info.EventParameters
        Ev "  " & p.Name & " " & TypeName(p.Value) & " " & TypeName(p)
    Next
    If Mode = 0 Then Exit Sub
    If Mode = 2 Then
        Info.EventParameters("Any1").Value = 12
        Show_Error "set Any1"
        Info.EventParameters("half").Value = 8
        Show_Error "set Half"
        Ev "Half " & Info.EventParameters("Half").Value
        Info.EventParameters("Amount").Value = "2.5"
        Show_Error "set Amount"
        Exit Sub
    End If
    For i = -1 To Info.EventParameters.Count
        Ev "item" & i & " " & Info.EventParameters(i).Name
        Show_Error "item" & i
    Next
    Ev "byname " & Info.EventParameters("count").Value
    Show_Error "byname"
    Ev "badname " & Info.EventParameters("zip").Value
    Show_Error "badname"
    Info.EventParameters("Cancel").Value = True
    Show_Error "set Cancel"
    Info.EventParameters("Cancel").Value = "word"
    Show_Error "set word"
    Info.EventParameters("Count").Value = 99
    Show_Error "set Count"
End Sub
Private Sub Ext_GotFocus()
    Ev "Ext_GotFocus"
End Sub
Private Sub Form_Activate()
    If Started Then Exit Sub
    Started = True
    Set Ext = One
    Ev "# one"
    One.Fire
    Ev "# dynamic"
    Set Ext = Controls.Add("Project1.Meter", "Dyn")
    Ext.Visible = True
    Mode = 1
    Ext.object.Fire
    Mode = 2
    Ext.object.FireMixed
    Ev "# off"
    One.Fire
    Set Ext = Nothing
    Unload Me
End Sub
