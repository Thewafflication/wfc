VERSION 5.00
Begin VB.Form Form1
   ClientHeight    =   3000
   ClientWidth     =   3000
   Begin VB.TextBox Txt
      Text            =   "in the box"
      Width           =   1500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_PredeclaredId = True
Option Explicit
' What an object gives to a Variant without Set, and what Set takes (VB6
' trace).
Private Type REC
    V As Variant
End Type
Private Ob As Object
Private Function Kind(v As Variant) As String
    ' VB6 may have changed the target when the assignment fails.
    If Err.Number <> 0 Then
        Kind = "error " & Err.Number
    Else
        Kind = TypeName(v)
    End If
End Function
Private Function FO() As Variant
    Set FO = Ob
End Function
Private Function FL() As Variant
    FL = Ob
End Function
Private Sub Par(ByVal v As Variant)
    Dim w As Variant
    Ev "  byval " & TypeName(v)
    w = v
    Ev "  byval let " & TypeName(w)
End Sub
Private Sub Opt(Optional v As Variant)
    Dim w As Variant
    w = v
    Ev "  opt let " & TypeName(w) & " err " & Err.Number: Err.Clear
End Sub
Private Sub All(ByVal n As String)
    On Error Resume Next
    Dim v As Variant, w As Variant, a(1) As Variant, r As REC, d As Object, c As Collection
    Dim b As Variant
    Ev "# " & n
    Set d = CreateObject("Scripting.Dictionary")
    Set w = Ob
    v = 1: v = Ob: Ev "object: " & Kind(v) & " " & Err.Description: Err.Clear
    v = 1: v = w: Ev "variant: " & Kind(v): Err.Clear
    a(0) = 1: a(0) = w: Ev "element: " & Kind(a(0)): Err.Clear
    r.V = 1: r.V = w: Ev "field: " & Kind(r.V): Err.Clear
    Set a(1) = Ob
    v = 1: v = a(1): Ev "from element: " & Kind(v): Err.Clear
    v = 1: v = FO(): Ev "function: " & Kind(v): Err.Clear
    Set v = FL(): Ev "set from let: " & Kind(v): Err.Clear
    v = 1: v = FL(): Ev "let function: " & Kind(v): Err.Clear
    Set d("k") = Ob
    v = 1: v = d("k"): Ev "dictionary: " & Kind(v): Err.Clear
    Set c = New Collection
    c.Add Ob
    v = 1: v = c(1): Ev "collection: " & Kind(v): Err.Clear
    b = Array(Ob, w): Ev "array: " & TypeName(b(0)) & " " & TypeName(b(1))
    v = 1: v = IIf(True, w, 1): Ev "iif: " & Kind(v): Err.Clear
    Par w
    Par Ob
    Opt w
    For Each b In c
        Ev "each: " & TypeName(b)
        v = 1: v = b: Ev "each let: " & Kind(v): Err.Clear
    Next
    With r
        v = 1
        Set .V = Ob
        v = .V: Ev "with: " & Kind(v): Err.Clear
    End With
End Sub
Private Function V1(ByVal k As Long) As Variant
    Select Case k
    Case 1: V1 = "text"
    Case 2: V1 = 5
    Case 3: V1 = Null
    Case 4: V1 = Array(1)
    Case 5: Set V1 = Nothing
    End Select
End Function
Private Sub Sets()
    Dim v As Variant, w As Variant, o As Object, c As Collection, f As StdFont, k As Long, a(1) As Variant
    On Error Resume Next
    For k = 0 To 5
        w = 1
        w = V1(k): Err.Clear
        v = 1: Set v = w: Ev k & " var=var " & TypeName(v) & " " & Err.Number & " " & Err.Description: Err.Clear
        v = 1: Set v = V1(k): Ev k & " var=func " & TypeName(v) & " " & Err.Number: Err.Clear
        Set o = Me: Set o = w: Ev k & " obj=var " & TypeName(o) & " " & Err.Number: Err.Clear
        Set o = Me: Set o = V1(k): Ev k & " obj=func " & TypeName(o) & " " & Err.Number: Err.Clear
        Set c = New Collection: Set c = w: Ev k & " coll=var " & TypeName(c) & " " & Err.Number: Err.Clear
        Set f = New StdFont: Set f = V1(k): Ev k & " font=func " & TypeName(f) & " " & Err.Number: Err.Clear
        a(0) = 1: Set a(0) = w: Ev k & " elem=var " & TypeName(a(0)) & " " & Err.Number: Err.Clear
    Next
End Sub
Private Sub Form_Load()
    Dim f As New StdFont
    Set Ob = Txt: All "TextBox"
    Set Ob = f: All "Font"
    Set Ob = New Collection: All "Collection"
    Set Ob = Me: All "Form"
    Set Ob = Nothing: All "Nothing"
    Sets
    Unload Me
End Sub
