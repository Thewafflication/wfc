Attribute VB_Name = "Repro"
Option Explicit

Private Declare Function GetProcessWindowStation Lib "user32" () As Long
Private Declare Function GetUserObjectInformation Lib "user32" Alias "GetUserObjectInformationA" ( _
    ByVal station As Long, ByVal index As Long, ByVal buffer As String, _
    ByVal capacity As Long, required As Long) As Long

Sub Main()
    Dim station As String, required As Long, text As String
    station = Space$(260)
    If GetUserObjectInformation(GetProcessWindowStation(), 2, station, Len(station), required) = 0 Then
        Err.Raise 5, , "Cannot identify the test window station."
    End If
    If Left$(station, 17) <> "WfcClipboardTest-" And _
       Environ$("RUNNER_ENVIRONMENT") <> "github-hosted" Then
        Err.Raise 5, , "Clipboard test requires an isolated window station."
    End If
    Select Case Command$
    Case "write"
        text = "WFC " & ChrW$(&H3BB) & ChrW$(&HD83D) & ChrW$(&HDE80) & vbCrLf & "text"
        ' Rebuild the UTF-16 units so the expected string uses the same
        ' representation as text imported from Windows.
        text = Mid$(text, 1, Len(text))
        Clipboard.SetText text
        If Clipboard.GetText <> text Then Err.Raise 5, , "WFC write round trip failed."
        If Not Clipboard.GetFormat(vbCFText) Then Err.Raise 5, , "Text format missing."
        If Not Clipboard.GetFormat(13) Then Err.Raise 5, , "Unicode format missing."
    Case "read"
        text = "Win32 " & ChrW$(&H4E2D) & vbCrLf & "text"
        If Clipboard.GetText(13) <> text Then Err.Raise 5, , "Win32 Unicode text was not read."
    Case "ansi"
        If Clipboard.GetText <> "Win32 ANSI" Then Err.Raise 5, , "Win32 ANSI text was not read."
    Case "empty"
        Clipboard.SetText "", 13
        If Not Clipboard.GetFormat(13) Then Err.Raise 5, , "Empty text lost its format."
    Case "clear"
        Clipboard.Clear
        If Clipboard.GetText <> "" Or Clipboard.GetFormat(vbCFText) Or Clipboard.GetFormat(13) Then
            Err.Raise 5, , "Clipboard was not cleared."
        End If
    Case Else
        Err.Raise 5, , "Unknown clipboard test case."
    End Select
End Sub
