Attribute VB_Name = "StdoleMembers"
' MP-0010 WP-2: the stdole surface in a project that references stdole2.tlb
' (REQ-0095, REQ-0096, REQ-0098). Values measured with VB6: the IFont
' methods, IPicture through a variable `As IPicture` (Render draws on a
' device context of the program, SelectPicture, KeepOriginalFormat refused
' with E_FAIL, SaveAsFile of no stream E_POINTER), the constants with and
' without `stdole.`, and `ByVal 0&` in a call.
Option Explicit

Private Declare Function CreateCompatibleDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function CreateCompatibleBitmap Lib "gdi32" ( _
    ByVal hdc As Long, ByVal nWidth As Long, ByVal nHeight As Long) As Long
Private Declare Function SelectObject Lib "gdi32" ( _
    ByVal hdc As Long, ByVal hObject As Long) As Long
Private Declare Function DeleteDC Lib "gdi32" (ByVal hdc As Long) As Long
Private Declare Function DeleteObject Lib "gdi32" (ByVal hObject As Long) As Long
Private Declare Function GetPixel Lib "gdi32" ( _
    ByVal hdc As Long, ByVal x As Long, ByVal y As Long) As Long
Private Declare Function GetDC Lib "user32" (ByVal hwnd As Long) As Long
Private Declare Function ReleaseDC Lib "user32" ( _
    ByVal hwnd As Long, ByVal hdc As Long) As Long
Private Declare Function GetObjectType Lib "gdi32" (ByVal hgdiobj As Long) As Long
Private Declare Function lstrlen Lib "kernel32" Alias "lstrlenA" ( _
    text As Any) As Long

Private Sub Say(ByVal text As String)
    Print text & " | " & Err.Number
    Err.Clear
End Sub

Sub Main()
    On Error Resume Next
    Print "consts"; Unchecked; Checked; Gray; Monochrome; VgaColor; Color
    Print "qualified"; stdole.Gray; stdole.Default; stdole.VgaColor
    Say "ByVal text " & lstrlen(ByVal "abcd") & " null " & lstrlen(ByVal 0&)

    Dim sf As New StdFont
    sf.Name = "Arial"
    sf.Size = 12
    Dim fi As IFont
    Set fi = sf
    Say "IFont " & TypeName(fi) & " " & fi.Name & " " & fi.Size & " " & fi.Weight
    Dim h As Long
    h = fi.hFont
    Say "hFont nonzero " & (h <> 0)
    fi.SetRatio 1440, 2540
    Say "SetRatio, size " & fi.Size
    Dim fc As IFont
    fi.Clone fc
    Say "Clone " & (fc Is Nothing) & " " & fc.Name
    fi.IsEqual fc
    Say "IsEqual"

    Dim path As String
    path = App.Path & "\162-form-pictures.red.bmp"
    If Len(Dir$(path)) = 0 Then
        path = App.Path & "\..\..\corpus\162-form-pictures.red.bmp"
    End If
    Dim sp As StdPicture
    Set sp = LoadPicture(path)
    Dim p As IPicture
    Set p = sp
    Say "Type " & p.Type & " W " & p.Width & " H " & p.Height & _
        " Attributes " & p.Attributes & " hPal " & p.hPal
    Say "KeepOriginalFormat " & p.KeepOriginalFormat
    p.KeepOriginalFormat = True
    Say "KeepOriginalFormat set " & p.KeepOriginalFormat
    Say "CurDC " & p.CurDC
    Say "Handle is a bitmap " & (GetObjectType(p.Handle) = 7)
    p.PictureChanged
    Say "PictureChanged"

    Dim screenDC As Long, memDC As Long, bmp As Long, oldBmp As Long
    screenDC = GetDC(0)
    memDC = CreateCompatibleDC(screenDC)
    bmp = CreateCompatibleBitmap(screenDC, 32, 32)
    oldBmp = SelectObject(memDC, bmp)
    ReleaseDC 0, screenDC
    Say "pixel before " & Hex$(GetPixel(memDC, 5, 5))
    p.Render memDC, 0, 0, 32, 32, 0, p.Height, p.Width, -p.Height, ByVal 0&
    Say "Render, pixel after " & Hex$(GetPixel(memDC, 5, 5))

    Dim selDC As Long, hOut As Long, oldPic As Long
    selDC = CreateCompatibleDC(0)
    p.SelectPicture selDC, hOut, oldPic
    Say "SelectPicture " & (hOut = 0) & " " & (oldPic <> 0) & " " & (p.CurDC = selDC)
    p.SelectPicture 0, hOut, oldPic
    Say "SelectPicture back " & (hOut = selDC)
    DeleteDC selDC
    h = 7
    p.SaveAsFile ByVal 0&, True, h
    Say "SaveAsFile of no stream, size " & h

    SelectObject memDC, oldBmp
    DeleteObject bmp
    DeleteDC memDC
End Sub
