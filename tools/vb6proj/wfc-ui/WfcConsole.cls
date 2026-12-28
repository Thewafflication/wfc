VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "WfcConsole"
Option Explicit

Private view As Object
Private buffer As String
Private Const Limit As Long = 30000

Public Sub Attach(ByVal textBox As Object)
    Set view = textBox
    view.Locked = True
    view.Text = buffer
End Sub

Public Sub WriteLine(ByVal text As String)
    Append text & vbCrLf
End Sub

Public Sub Append(ByVal text As String)
    Dim removed As Long, lineEnd As Long, start As Long
    Dim length As Long, tail As Boolean
    If Not view Is Nothing Then
        start = view.SelStart
        length = view.SelLength
        ' (A caret set before the window exists is back at 0 in it.)
        tail = start >= Len(buffer) Or (start = 0 And length = 0)
    End If
    buffer = buffer & text
    If Len(buffer) > Limit Then
        removed = Len(buffer) - Limit
        lineEnd = InStr(removed, buffer, vbLf)
        If lineEnd > 0 And lineEnd < removed + 256 Then removed = lineEnd
        buffer = Mid$(buffer, removed + 1)
    End If
    If view Is Nothing Then Exit Sub
    view.Text = buffer
    If tail Then
        view.SelStart = Len(buffer)
    ElseIf start < removed Then
        view.SelStart = 0
    Else
        view.SelStart = start - removed
        view.SelLength = length
    End If
End Sub

Public Sub Clear()
    buffer = ""
    If Not view Is Nothing Then view.Text = ""
End Sub
