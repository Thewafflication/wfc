Attribute VB_Name = "References288"
Option Explicit
' ByRef arguments from variables of another declared class: a copy goes to the
' procedure, and what that leaves goes back into the variable.

Private Sub RefObject(O As Object, ByVal New1 As Object)
    Set O = New1
End Sub
Public Sub References()
    Dim a As First, b As Second, c As Third, f As Face, o As Object, v As Variant, g As First
    On Error Resume Next
    Set gFirst = New First: gFirst.Tag = 7
    Set g = New First: g.Tag = 8
    Set b = New Second: Set c = New Third
    Set o = b: ByRef1 o: R "object var wrong", o
    Set o = gFirst: ByRef1 o: R "object var right", o
    Set o = gFirst: ByRefChange o, g: R "object var changed", o
    Say CStr(o Is g)
    Set o = gFirst: ByRefChange o, b: R "object var changed wrong", o
    Set o = gFirst: ByRefChange o, Nothing: R "object var to nothing", o
    Set o = Nothing: ByRefChange o, g: R "object var from nothing", o
    Set f = gFirst: ByRefChange f, g: R "face var changed", f
    Say CStr(f Is g)
    Set f = c: ByRef1 f: R "face var holding third", f
    Set f = gFirst: ByRefChange f, Nothing: R "face var to nothing", f
    ByRef1 b: R "second var", b
    Set a = gFirst: ByRefFace a: R "first var to face", a
    Set a = gFirst: RefObject a, g: R "first var to Object", a
    Say CStr(a Is g)
    Set a = gFirst: RefObject a, b: R "first var to Object wrong", a
    Set a = gFirst: RefObject a, Nothing: R "first var to Object nothing", a
    Dim h As Holder: Set h.Any1 = b
    ByRef1 h.Any1: R "record object field", Nothing
    Set h.One = gFirst: ByRefChange h.One, g: R "record first field", h.One
    Say CStr(h.One Is g)
    Dim ar(1 To 2) As Object
    Set ar(1) = gFirst: ByRefChange ar(1), g: R "object element", ar(1)
    Say CStr(ar(1) Is g)
    Set ar(1) = b: ByRef1 ar(1): R "object element wrong", ar(1)
End Sub
