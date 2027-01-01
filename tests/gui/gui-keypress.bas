Attribute VB_Name = "modKeys"
Option Explicit
' A KeyAscii changed in KeyPress: the control gets the changed character, and
' none for 0. The same program was compiled with Visual Basic 6.
Private Declare Function PostMessage Lib "user32" Alias "PostMessageA" (ByVal h As Long, ByVal m As Long, ByVal w As Long, ByVal l As Long) As Long
Private Declare Function GetFocus Lib "user32" () As Long
Private Declare Function GetTickCount Lib "kernel32" () As Long

Public Sub Note(ByVal text As String)
    Dim file As Integer, path As String
    path = Environ$("WFC_PROBE_LOG")
    If path = "" Then path = App.Path & "\gui-keypress.txt"
    file = FreeFile
    Open path For Append As #file
    Print #file, text
    Close #file
End Sub

Public Sub Settle()
    Dim finish As Long
    finish = GetTickCount() + 60
    Do While GetTickCount() < finish
        DoEvents
    Loop
End Sub

' Characters for the control that has the focus.
Public Sub Chars(ByVal text As String)
    Dim i As Long
    For i = 1 To Len(text)
        PostMessage GetFocus(), &H102, Asc(Mid$(text, i, 1)), 1
    Next
    Settle
End Sub

' A key: what it types comes from Windows.
Public Sub Key(ByVal code As Long)
    PostMessage GetFocus(), &H100, code, 1
    PostMessage GetFocus(), &H101, code, &HC0000001
    Settle
End Sub

Public Function Codes(ByVal text As String) As String
    Dim i As Long
    For i = 1 To Len(text)
        If Asc(Mid$(text, i, 1)) < 32 Or Asc(Mid$(text, i, 1)) > 126 Then
            Codes = Codes & "<" & Asc(Mid$(text, i, 1)) & ">"
        Else
            Codes = Codes & Mid$(text, i, 1)
        End If
    Next
End Function

Public Sub Main()
    frmKeys.Show
    Settle
    Note "--- a text box"
    frmKeys.txtOne.SetFocus
    Chars "abxc0z"
    Note "text " & Codes(frmKeys.txtOne.Text)
    Note "--- Backspace, allowed and not"
    Chars Chr$(8)
    Note "text " & Codes(frmKeys.txtOne.Text)
    frmKeys.NoBack = True
    Chars Chr$(8)
    Note "text " & Codes(frmKeys.txtOne.Text)
    frmKeys.NoBack = False
    Note "--- over the selection"
    frmKeys.txtOne.SelStart = 0
    frmKeys.txtOne.SelLength = 2
    Chars "x"
    Note "text " & Codes(frmKeys.txtOne.Text) & " sel " & frmKeys.txtOne.SelLength
    Chars "a"
    Note "text " & Codes(frmKeys.txtOne.Text) & " at " & frmKeys.txtOne.SelStart
    Note "--- above 127, changed to and from"
    frmKeys.txtOne.Text = ""
    Chars "eq" & Chr$(233)
    Note "text " & Codes(frmKeys.txtOne.Text)
    Note "--- keys"
    frmKeys.txtOne.Text = "12"
    frmKeys.txtOne.SelStart = 0
    Key &H2E
    Note "text " & Codes(frmKeys.txtOne.Text)
    Key &H35
    Note "text " & Codes(frmKeys.txtOne.Text)
    Note "--- the text set in KeyPress"
    frmKeys.txtOne.Text = ""
    Chars "t"
    Note "text " & Codes(frmKeys.txtOne.Text)
    Note "--- the focus moved in KeyPress"
    Chars "f"
    Note "text " & Codes(frmKeys.txtOne.Text) & " other " & Codes(frmKeys.txtMany.Text)
    Note "--- DoEvents in KeyPress"
    frmKeys.txtOne.Text = ""
    frmKeys.txtOne.SetFocus
    Chars "db"
    Note "text " & Codes(frmKeys.txtOne.Text)
    Note "--- several lines"
    frmKeys.txtMany.Text = ""
    frmKeys.txtMany.SetFocus
    Chars "a" & Chr$(13) & "x"
    Note "text " & Codes(frmKeys.txtMany.Text)
    Note "--- MaxLength, Locked"
    frmKeys.txtOne.Text = "": frmKeys.txtOne.MaxLength = 2
    frmKeys.txtOne.SetFocus
    Chars "aaa"
    Note "text " & Codes(frmKeys.txtOne.Text)
    frmKeys.txtOne.MaxLength = 0: frmKeys.txtOne.Locked = True
    Chars "a"
    Note "text " & Codes(frmKeys.txtOne.Text)
    frmKeys.txtOne.Locked = False
    Note "--- a combo box"
    frmKeys.cboOne.SetFocus
    Chars "axb"
    Note "text " & Codes(frmKeys.cboOne.Text)
    Note "--- a list"
    frmKeys.lstOne.SetFocus
    Chars "a"
    Note "list " & frmKeys.lstOne.ListIndex
    Chars "x"
    Note "list " & frmKeys.lstOne.ListIndex
    Chars "q"
    Note "list " & frmKeys.lstOne.ListIndex
    Note "--- KeyPreview"
    frmKeys.KeyPreview = True
    frmKeys.txtOne.Text = ""
    frmKeys.txtOne.SetFocus
    Chars "apn"
    Note "text " & Codes(frmKeys.txtOne.Text)
    Note "--- a list loses the focus"
    frmKeys.lstOne.SetFocus
    Settle
    frmKeys.cboOne.SetFocus
    Settle
    Note "--- a list clicked twice"
    PostMessage frmKeys.lstOne.hWnd, &H201, 1, &H50005
    PostMessage frmKeys.lstOne.hWnd, &H202, 0, &H50005
    PostMessage frmKeys.lstOne.hWnd, &H203, 1, &H50005
    PostMessage frmKeys.lstOne.hWnd, &H202, 0, &H50005
    Settle
    Note "--- end"
    Unload frmKeys
End Sub
