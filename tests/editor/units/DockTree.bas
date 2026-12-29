Attribute VB_Name = "DockTreeChecks"
Option Explicit

' The layout tree of the docking library (tools/vb6proj/wfc-ui/WfcDockTree.cls)
' without windows: where panels go and what the settings keep.
Private tree As WfcDockTree

Private Sub Fresh()
    Set tree = New WfcDockTree
    tree.AddPanel "files", "Files", 1500, 1200
    tree.AddPanel "properties", "Properties", 1500, 1200
    tree.AddPanel "watch", "Watches", 1500, 1200
    tree.AddPanel "console", "Console", 1500, 900
    tree.DockSide "files", "left", 2100
    tree.DockSide "watch", "right", 3000
    tree.DockBeside "properties", "watch", "left", 2400
    tree.DockSide "console", "bottom", 1500
    tree.Arrange 0, 0, 15000, 9000
End Sub

Private Sub Show(ByVal what As String)
    Dim i As Long, key As String, x As Long, y As Long, w As Long, h As Long
    tree.CentreBounds x, y, w, h
    Print what; ": centre "; Place(x, y, w, h);
    For i = 0 To tree.Count - 1
        key = tree.KeyAt(i)
        If tree.IsShown(key) Then
            If tree.IsFloating(key) Then
                tree.FloatBounds key, x, y, w, h
                Print "; "; key; " floats "; Place(x, y, w, h);
            Else
                tree.PanelBounds key, x, y, w, h
                Print "; "; key; " "; Place(x, y, w, h);
            End If
        End If
    Next i
    Print
End Sub

Private Function Place(ByVal x As Long, ByVal y As Long, _
                       ByVal w As Long, ByVal h As Long) As String
    Place = CStr(x) & "," & CStr(y) & "," & CStr(w) & "," & CStr(h)
End Function

Private Sub Again(ByVal what As String)
    tree.Arrange 0, 0, 15000, 9000
    Show what
End Sub

Private Sub DropOn(ByVal key As String, ByVal x As Long, ByVal y As Long)
    Dim what As String
    what = tree.DropAt(key, x, y, 300)
    Print "drop "; key; " at"; x; y; ": ["; what; "]";
    If tree.DropW > 0 Then
        Print " "; Place(tree.DropX, tree.DropY, tree.DropW, tree.DropH);
    End If
    Print
End Sub

Private Sub Damaged(ByVal text As String)
    Dim before As String
    before = tree.State
    Print "damaged ["; Left$(text, 40); "]: "; tree.Restore(text); " "; tree.State = before
End Sub

Public Sub Main()
    Dim i As Long, kept As String, x As Long, y As Long, w As Long, h As Long
    Fresh
    Show "default"
    Print tree.State

    ' Splitters: as far as the least sizes go, in one direction and the other.
    Print "splitters"; tree.SplitterTotal
    i = tree.SplitterAt(2130, 100)
    Print "at the edge of files"; i; tree.SplitsAcross(i)
    Print "inside files"; tree.SplitterAt(1000, 100)
    tree.MoveSplitter i, 600
    Show "files wider"
    tree.MoveSplitter i, -9000
    Show "files at its least"
    tree.MoveSplitter i, 20000
    Show "centre at its least"
    Fresh
    tree.CentreBounds x, y, w, h
    i = tree.SplitterAt(100, y + h + 30)
    Print "above the console"; i; tree.SplitsAcross(i)
    tree.MoveSplitter i, -1500
    Show "console higher"

    ' Tabs.
    Fresh
    tree.DockWith "properties", "files"
    Again "properties on files"
    Print "tabs: "; tree.TabsOf("files"); "; front properties "; tree.IsShown("properties")
    tree.Activate "files"
    Again "files in front"
    tree.DockWith "properties", "files", "files"
    Print "tabs: "; tree.TabsOf("files")
    tree.SetOpen "properties", False
    Again "properties closed"
    Print "tabs: "; tree.TabsOf("files"); "; opens again at "; tree.SideOfPanel("properties")
    tree.SetOpen "properties", True
    Print "tabs: "; tree.TabsOf("files"); "; front properties "; tree.IsShown("properties")

    ' Moves.
    Fresh
    tree.DockSide "files", "right", 2100
    Again "files to the right side"
    tree.DockBeside "watch", "files", "below"
    Again "watches below files"
    tree.DockBeside "console", "", "right", 3000
    Again "console right of the centre"
    tree.DockBeside "console", "console", "left"
    Again "console beside itself"
    Print tree.State

    ' Closing, collapsing a side, a panel that is not available.
    Fresh
    tree.SetOpen "console", False
    Again "console closed"
    tree.SetCollapsed "right", True
    Again "right side collapsed"
    Print "has a right side "; tree.HasSide("right"); ", a top one "; tree.HasSide("top")
    tree.SetOpen "watch", True
    Again "watches opened"
    tree.SetAvailable "properties", False
    Again "properties not available"
    Print "open "; tree.IsOpen("properties"); ", shown "; tree.IsShown("properties")

    ' Floating keeps the place.
    Fresh
    tree.Float "watch", 300, 450, 3000, 2400
    Again "watches float"
    kept = tree.State
    Print kept
    tree.DockAgain "watch"
    Again "watches docked again"

    ' Dropping.
    DropOn "console", 100, 3000
    DropOn "console", 14900, 3000
    DropOn "console", 7000, 8900
    DropOn "console", 1000, 1000
    DropOn "console", 1000, 6900
    DropOn "console", 1000, 100
    DropOn "console", 3000, 3000
    DropOn "console", 6000, 3000
    DropOn "console", 6000, 8000
    DropOn "files", 1000, 1000
    DropOn "files", -50, 1000
    tree.Drop "console", "beside files below"
    Again "console dropped below files"
    tree.Drop "files", "with console"
    Again "files dropped on console"
    DropOn "files", 400, 3000
    tree.Drop "files", "beside console left"
    Again "files dropped beside its tabs"

    ' A small window.
    Fresh
    tree.Arrange 0, 0, 9000, 4500
    Show "9000 by 4500"
    tree.Arrange 0, 0, 3000, 2000
    Show "3000 by 2000"
    Again "15000 by 9000 again"

    ' Restoring.
    Fresh
    Print "restored "; tree.Restore(kept); " "; tree.State = kept
    Again "watches float as kept"
    Print tree.Restore("1/r0(g2100(files+*properties+later) m)/properties//")
    tree.SetOpen "watch", True
    Again "an older layout"
    Damaged ""
    Damaged "1/r0(g2100(files) m/files//"
    Damaged "1/r0(g2100(files) g2100(files) m)/files//"
    Damaged "1/r0(g2100(files) g900(watch))/files//"
    Damaged "1/r0(m m)/files//"
    Damaged "1/r0(gx(files) m)/files//"
    Damaged "1/r0(g2100(files) m)x/files//"
    Damaged "1/m/files//files:1:2:3"
    Damaged "2/m/files//"
    Damaged String$(3000, "r") & "/m/files//"
    Damaged "1/" & Replace(String$(500, "x"), "x", "r0(") & "/files//"
End Sub
