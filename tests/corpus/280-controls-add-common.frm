VERSION 5.00
Begin VB.Form Form1 
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4500
   LinkTopic       =   "Form1"
   ScaleHeight     =   3000
   ScaleWidth      =   4500
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

' Controls.Add with the ProgIDs of the original common controls.

Private Sub Add(ByVal p As String, ByVal n As String)
    Dim o As Object
    On Error Resume Next
    Licenses.Add p
    Err.Clear
    Set o = Controls.Add(p, n)
    If Err.Number Then
        Ev p & " error " & Err.Number
        Exit Sub
    End If
    Ev p & " " & TypeName(o.object) & " " & o.Name & " " & o.Width _
        & " " & o.Height & " " & o.Visible
End Sub

Private Sub Form_Load()
    Dim t As Object
    Add "MSComctlLib.TabStrip.2", "a"
    Add "MSComctlLib.SBarCtrl.2", "c"
    Add "MSComctlLib.ProgCtrl.2", "d"
    Add "MSComctlLib.TreeCtrl.2", "e"
    Add "MSComctlLib.ListViewCtrl.2", "f"
    Add "MSComctlLib.Slider.2", "g"
    Add "MSComctlLib.ImageComboCtl.2", "h"
    Add "MSComctlLib.TreeCtrl", "i"
    Add "MSComctlLib.TreeView", "j"
    Add "MSComctlLib.TreeView.2", "k"
    Set t = Controls("e")
    t.Visible = True
    t.Move 100, 200, 1500, 1000
    Ev t.Left & " " & t.Width & " " & t.object.Nodes.Count
    t.object.Nodes.Add , , "k", "Root"
    Ev t.object.Nodes(1).Text & " " & Controls.Count
    Ev Controls("a").object.Tabs.Count & " " & Controls("c").object.Panels.Count
    Controls.Remove "e"
    Ev "left " & Controls.Count
    Unload Me
End Sub
