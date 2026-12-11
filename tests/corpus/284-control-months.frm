VERSION 5.00
Begin VB.Form Form1 
   ClientHeight    =   6000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   9000
   LinkTopic       =   "Form1"
   ScaleHeight     =   6000
   ScaleWidth      =   9000
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Mv(c As Object, ByVal t As String)
    Ev t & ": " & c.Width & " " & c.Height & " r" & c.object.MonthRows & " c" & c.object.MonthColumns & " " & Err.Number
    Err.Clear
End Sub
Private Sub Form_Load()
    Dim c As Object, o As Object, i As Long
    On Error Resume Next
    Licenses.Add "MSComCtl2.MonthView.2"
    Licenses.Add "MSComCtl2.FlatScrollBar.2"
    Show
    Set c = Controls.Add("MSComCtl2.MonthView.2", "M")
    c.Visible = True
    Set o = c.object
    Mv c, "new"
    o.MonthColumns = 2: Mv c, "2 columns"
    o.MonthRows = 2: Mv c, "2 rows"
    o.MonthColumns = 3: Mv c, "3 columns"
    c.Width = 2000: Mv c, "width"
    o.MonthColumns = 7: Mv c, "7 columns"
    o.MonthRows = 0: Mv c, "0 rows"
    o.MonthRows = 13: Mv c, "13 rows"
    o.MonthColumns = 1: o.MonthRows = 12: Mv c, "12 rows"
    o.MonthRows = 1: o.MonthColumns = 2
    o.ShowToday = False: Mv c, "no today"
    o.ShowWeekNumbers = True: Mv c, "weeks"
    o.BorderStyle = 1: Mv c, "border"
    o.Value = #3/15/2001#
    For i = 76 To 78
        Err.Clear
        Ev i & " " & Int(CDbl(o.VisibleDays(i)))
        Ev "error " & (Err.Number <> 0)
    Next
    Err.Clear
    Controls.Remove "M"
    Set c = Controls.Add("MSComCtl2.FlatScrollBar.2", "F")
    c.Visible = True
    Set o = c.object
    Ev c.Width & " " & c.Height & " " & o.Appearance & " " & o.Arrows & " " & o.Orientation & " " & o.Min & " " & o.Max & " " & o.LargeChange & " " & o.SmallChange & " " & o.Value
    o.Arrows = 1: Ev "arrows " & o.Arrows & " " & Err.Number: Err.Clear
    o.Arrows = 3: Ev "arrows " & o.Arrows & " " & Err.Number: Err.Clear
    o.Appearance = 2: Ev "appearance " & o.Appearance & " " & Err.Number: Err.Clear
    Unload Me
End Sub
