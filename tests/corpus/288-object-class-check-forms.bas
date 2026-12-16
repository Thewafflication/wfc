Attribute VB_Name = "Forms288"
Option Explicit
' Forms, their predeclared instances and controls.
Public Type Pair
    F As Form1
End Type

Private Sub TakeForm(ByVal F As Form1)
    Say "  in TakeForm " & F.Mark
End Sub
Private Sub RefForm(F As Form1)
    Say "  in RefForm " & F.Mark
End Sub
Private Sub OptForm(Optional ByVal F As Form1, Optional G As Form1)
    Say "  in OptForm " & CStr(F Is Nothing) & CStr(G Is Nothing)
End Sub
Public Sub FromForm(ByVal F As Form1, G As Form1)
    Say "  from form " & F.Mark & CStr(F Is G) & CStr(F Is Form1)
End Sub
Private Sub ChangeForm(F As Form1, ByVal O As Object)
    Set F = O
End Sub
Private Sub AnyObject(O As Object, ByVal New1 As Object)
    If Not New1 Is Nothing Then Set O = New1
    Say "  any " & N(O)
End Sub
Private Sub AnyForm(ByVal F As Form)
    Say "  in AnyForm " & F.Name
End Sub
Private Function Firsts() As First()
    Dim r(1 To 2) As First
    Set r(1) = gFirst
    Firsts = r
End Function
Public Sub Forms1()
    Dim f As Form1, g As Form2, o As Object, v As Variant, a As First, t As TextBox, x As Form
    Dim hold(1 To 2) As Form1, rec As Pair, fs() As First, ss() As Second, l As Label
    On Error Resume Next
    Set gFirst = New First: gFirst.Tag = 7
    Form1.Mark = 1: Form2.Mark = 2
    Set f = Form1: R "form", f
    Set o = Form2: Set f = o: R "form2 in object", f
    Set v = Form2: Set f = v: R "form2 in variant", f
    Set f = Form2: R "form2 itself", f
    Set f = Nothing: Set o = Form1: Set f = o: R "form1 in object", f
    Say CStr(f.Mark) & CStr(f Is Form1)
    Set v = New Form1: v.Mark = 5: Set f = v: R "new form1", f
    Say CStr(f.Mark) & CStr(f Is Form1)
    Set x = Form1: Set f = x: R "as form", f
    Set x = Form2: Set f = x: R "as form wrong", f
    TakeForm Form1: R "takeform", Nothing
    TakeForm Form2: R "takeform wrong", Nothing
    TakeForm o: R "takeform object", Nothing
    Set o = Form2: TakeForm o: R "takeform object wrong", Nothing
    RefForm o: R "refform object wrong", Nothing
    RefForm f: R "refform", Nothing
    Set x = Form1: RefForm x: R "refform as form", Nothing
    AnyForm f: R "anyform", Nothing
    Call OptForm: R "left out", Nothing
    OptForm Form1, f: R "optional forms", Nothing
    Form1.Pass: R "me", Nothing
    Form1.PassOther: R "me to another", Nothing
    Set x = Form1: ChangeForm x, f: R "form changed", x
    Say CStr(x Is f)
    ChangeForm f, Form2: R "form changed wrong", f
    Set o = Form1: ChangeForm o, Nothing: R "form to nothing", o
    Dim z As New Form2: z.Mark = 9: Set f = z: R "as new", f
    Set hold(1) = Form1: Set hold(1) = z: R "array of forms", hold(1)
    Set rec.F = Form1: Set rec.F = z: R "form in record", rec.F
    Dim own As New Owner, col As New Collection
    Set own.Shown = Form1: Set own.Shown = z: R "form in class", own.Shown
    RefForm own.Shown: R "field of a form", Nothing
    AnyObject f, z: R "form to Object wrong", f
    AnyObject rec.F, z: R "record form to Object wrong", rec.F
    Set own.Open1 = gFirst: ByRef1 own.Open1: R "class field", Nothing
    Set own.Open1 = gFirst: ByRefFace own.Open1: R "class field to face", own.Open1
    col.Add gFirst: col.Add z
    AnyObject col(1), Nothing: R "item to Object", Nothing
    AnyObject col.Item(2), gFirst: R "item to Object changed", col(2)
    Set o = col: AnyObject o.Item(1), Nothing: R "late item to Object", Nothing
    ByRef1 col.Item(1): R "item to class", Nothing
    ByRef1 o.Item(2): R "late item to class", Nothing
    AnyObject own.Item, gFirst: R "property to Object", own.Item
    AnyObject Form1.Text1, Nothing: R "control to Object", Nothing
    Set a = gFirst: Set a = Form1: R "form to class", a
    Set v = Form1.Text1: Set a = v: R "control to class", a
    Set f = v: R "control to form", f
    Set t = v: R "control to its type", t
    Set v = gFirst: Set f = v: R "class to form", f
    v = Firsts(): Err.Clear: fs = v: R "array", fs(1)
    ss = v: R "array wrong", Nothing
    Unload Form1: Unload Form2: Unload f
End Sub
