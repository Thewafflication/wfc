Attribute VB_Name = "M"
Option Explicit

' The constants of the type libraries: a Long, named with or without the
' library and the enumeration, behind every name of the program itself.

Private Const vbCross = "mine"
Private Enum Own
    ownOne = 1
    vbHot = 77
End Enum
Dim vbPatCopy As String

Private Function vbServer() As String
    vbServer = "function"
End Function

Private Sub T(ByVal title As String, v As Variant)
    Print title & " " & TypeName(v) & " " & v
End Sub

Private Sub Opt(Optional ByVal a As AlignmentConstants = vbCenter, _
    Optional b As VBRUN.ScaleModeConstants = ScaleModeConstants.vbHimetric)
    T "a", a
    T "b", b
End Sub

Sub Main()
    Const local1 = vbSrcCopy
    Dim e As AlignConstants, o As Own
    Dim vbCold As String
    vbPatCopy = "module"
    vbCold = "local"
    T "yes", vbYes
    T "red", vbRed
    T "srccopy", vbSrcCopy
    T "center", vbCenter
    T "const", local1
    T "face", vbButtonFace
    T "cancel", vbCancel
    T "drag cancel", DragConstants.vbCancel
    T "msg cancel", VbMsgBoxResult.vbCancel
    T "enddrag", vbEndDrag
    T "cross", vbCross
    T "hot", vbHot
    T "lib hot", OldLinkModeConstants.vbHot
    T "server", vbServer
    T "patcopy", vbPatCopy
    T "cold", vbCold
    T "product", vbHimetric * 5000
    T "product2", vbYesNo * 10000
    T "checked", Checked
    T "ole", OLE_TRISTATE.Gray
    T "stdole", stdole.OLE_TRISTATE.Gray
    T "vbrun", VBRUN.vbBSDot
    T "vbrun2", VBRUN.BorderStyleConstants.vbBSDot
    T "vba", VBA.VbMsgBoxResult.vbNo
    T "color", Color
    T "own", o
    T "divide", vbHimetric / 3
    T "not", Not vbBSDot
    T "keya", vbKeyA
    T "cr", vbObjectError
    e = vbAlignTop
    T "e", e
    Opt
    Select Case 2
    Case vbCenter: Print "case"
    End Select
End Sub
