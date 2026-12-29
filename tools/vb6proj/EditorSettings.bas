Attribute VB_Name = "EditorSettings"
Option Explicit

Private Declare Function GetPrivateProfileString Lib "kernel32" _
    Alias "GetPrivateProfileStringA" ( _
    ByVal section As String, ByVal key As String, ByVal fallback As String, _
    ByVal result As String, ByVal size As Long, ByVal path As String) As Long
Private Declare Function WritePrivateProfileString Lib "kernel32" _
    Alias "WritePrivateProfileStringA" ( _
    ByVal section As String, ByVal key As String, ByVal value As String, _
    ByVal path As String) As Long

' What the editor remembers between sessions is in one file of the user's
' profile. WFC_EDITOR_SETTINGS names another file (the tests use their own).
Private Function SettingsPath() As String
    Dim folder As String
    SettingsPath = Environ$("WFC_EDITOR_SETTINGS")
    If Len(SettingsPath) > 0 Then Exit Function
    folder = Environ$("APPDATA")
    If Len(folder) = 0 Then Exit Function
    SettingsPath = folder & "\WFC\wfceditor.ini"
End Function

Public Function EditorSetting(ByVal section As String, ByVal key As String, _
                              ByVal fallback As String) As String
    Dim path As String, text As String, n As Long
    EditorSetting = fallback
    path = SettingsPath()
    If Len(path) = 0 Then Exit Function
    text = Space$(4096)
    n = GetPrivateProfileString(section, key, fallback, text, Len(text), path)
    EditorSetting = Left$(text, n)
End Function

Public Function EditorNumber(ByVal section As String, ByVal key As String, _
                             ByVal fallback As Long) As Long
    Dim text As String
    EditorNumber = fallback
    text = EditorSetting(section, key, "")
    If IsNumeric(text) Then
        If Abs(CDbl(text)) < 1000000 Then EditorNumber = CLng(text)
    End If
End Function

' A setting that cannot be written is only forgotten.
Public Sub KeepEditorSetting(ByVal section As String, ByVal key As String, _
                             ByVal value As String)
    Dim path As String
    path = SettingsPath()
    If Len(path) = 0 Then Exit Sub
    On Error Resume Next
    If Len(Environ$("WFC_EDITOR_SETTINGS")) = 0 Then MkDir FolderOf(path)
    Err.Clear
    Call WritePrivateProfileString(section, key, value, path)
End Sub
