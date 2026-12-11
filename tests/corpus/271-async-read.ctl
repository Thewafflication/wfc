VERSION 5.00
Begin VB.UserControl Reader
   ClientHeight    =   900
   ClientLeft      =   0
   ClientTop       =   0
   ClientWidth     =   1800
   ScaleHeight     =   900
   ScaleWidth      =   1800
End
Attribute VB_Name = "Reader"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Private mFolder As String
Private Function Short(ByVal text As String) As String
    Short = Replace(Replace(text, Replace(mFolder, "\", "/"), "<temp>"), _
        mFolder, "<temp>")
End Function
Private Sub Report(ByVal what As String, p As AsyncProperty)
    Ev "  " & what & " [" & p.PropertyName & "] type " & p.AsyncType & _
        " code " & p.StatusCode & " " & p.BytesRead & "/" & p.BytesMax & _
        " " & Short(p.Status) & " target " & Short(p.Target)
End Sub
Public Sub Go(ByVal folder As String, ByVal target As String, _
    ByVal kind As Long, Optional ByVal prop As String)
    mFolder = folder
    On Error Resume Next
    If Len(prop) > 0 Then
        AsyncRead target, kind, prop
    Else
        AsyncRead target, kind
    End If
    If Err.Number <> 0 Then Ev "  error " & Err.Number & " " & Err.Description
    Ev "  returned"
End Sub
Public Sub Cancel(ByVal prop As String)
    On Error Resume Next
    CancelAsyncRead prop
    Ev "  cancel " & Err.Number
End Sub
Private Sub UserControl_AsyncReadProgress(AsyncProp As AsyncProperty)
    Report "progress", AsyncProp
End Sub
Private Sub UserControl_AsyncReadComplete(AsyncProp As AsyncProperty)
    Dim b() As Byte, s As String, f As Integer, i As Long
    On Error Resume Next
    Report "complete", AsyncProp
    Select Case AsyncProp.AsyncType
        Case vbAsyncTypeByteArray
            b = AsyncProp.Value
            For i = LBound(b) To UBound(b)
                s = s & Chr$(b(i))
            Next
            Ev "  bytes " & LBound(b) & ".." & UBound(b) & " " & s
        Case vbAsyncTypeFile
            f = FreeFile
            Open AsyncProp.Value For Input As #f
            Line Input #f, s
            Close #f
            Ev "  file " & TypeName(AsyncProp.Value) & " " & s & " " & _
                (LCase$(AsyncProp.Value) = LCase$(mFolder & "\wfc271.txt"))
        Case vbAsyncTypePicture
            Ev "  picture " & TypeName(AsyncProp.Value)
            If Err.Number <> 0 Then Ev "  value error " & Err.Number
    End Select
End Sub
