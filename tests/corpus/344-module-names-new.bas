Attribute VB_Name = "QNew"
Option Explicit
Public Type HasFont
    N As Long
End Type
Public Qx As New StdFont
Private Qy As New StdFont
Public Qc As New Collection

Private Sub Change(f As StdFont)
    f.Bold = Not f.Bold
End Sub
Private Sub ChangeV(ByVal f As StdFont)
    f.Italic = True
End Sub
Private Sub Swap(f As StdFont)
    Set f = New StdFont
    f.Size = 24
End Sub
Private Sub ChangeO(f As Object)
    f.Size = 12
End Sub
Private Sub Any1(f As Variant)
    Say "any " & TypeName(f)
End Sub
Private Function Give() As StdFont
    Set Give = Qy
End Function

Public Sub TestNew()
    Dim Lf As New StdFont, o As Object, h As QHold
    Qx.Bold = True
    Say "new " & Qx.Bold & " " & Qx.Size & " " & TypeName(Qx)
    Set Qx = Nothing
    Say "again " & Qx.Bold & " " & (Qx Is Nothing)
    Set Qx = Nothing
    Change Qx
    Say "byref " & Qx.Bold
    Set Qx = Nothing
    ChangeV Qx
    Say "byval " & Qx.Italic
    Set Qx = Nothing
    ChangeO Qx
    Say "object " & Qx.Size
    Set Qx = Nothing
    Swap Qx
    Say "swap " & Qx.Size
    Set Qx = Nothing
    Any1 Qx
    Set Qx = Nothing
    With Qx
        .Underline = True
        Say "with " & .Underline
    End With
    Set Qx = Nothing
    Set o = Qx
    Say "set " & TypeName(o) & " " & (o Is Qx)
    Say "give " & TypeName(Give()) & " " & (Give() Is Qy)
    Set Lf = Nothing
    Lf.Bold = True
    Say "local " & Lf.Bold & " " & (Lf Is Nothing)
    Set Lf = Nothing
    Say "local2 " & Lf.Bold & " " & TypeName(Lf)
    Qc.Add 1
    Set Qc = Nothing
    Say "coll " & Qc.Count
    Set h = New QHold
    h.Fnt.Bold = True
    Say "field " & h.Fnt.Bold
    h.Inside
    Set Qx = Qy
    Qx.Size = 18
    Say "same " & Qy.Size
End Sub
