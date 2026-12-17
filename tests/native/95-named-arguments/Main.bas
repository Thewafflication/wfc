Attribute VB_Name = "MainMod"
Option Explicit
' Named arguments in calls that find the member at run time, and CallByName
' with arguments by reference. The expected output is that of Visual Basic 6
' (there Say writes to a file).
Public Sub Say(ByVal Text As String)
    Print Text
End Sub
Public Sub Main()
    Dim o As Object, t As Thing, i As IFace, n As Long, v As Variant
    Set t = New Thing
    Set o = t
    Say o.Add("y", Qty:=3)
    Say o.Add("y", Qty:=4, Price:=3)
    Say o.Add(Qty:=4, Name:="z")
    Say o.Add("y", , Qty:=3)
    Say o.Add("y", , 3)
    n = 1: v = "v"
    o.Bump V:=v, N:=n
    Say n & v
    Say o.Cell(Col:=2, Row:=1)
    o.Cell(Col:=2, Row:=1) = "q"
    Say o.Cell(3, 4)
    o.Cell(5, Col:=6) = "r"
    Say o.Cell(3, 4)
    ' The names of an interface are its own, not those of the class.
    Set i = t
    Say i.Mix(Second:=2, First:=1) & i.Mix(First:=3)
    i.Spot(Y:=2, X:=1) = "s"
    Say i.Spot(Y:=4, X:=3)
    ' CallByName.
    Say CallByName(o, "Add", vbMethod, "y", , 3)
    CallByName o, "Bump", vbMethod, n, v
    Say n & v
    CallByName t, "Bump", vbMethod, (n), (v)
    Say n & v
    CallByName t, "Cell", vbLet, 1, 2, "w"
    Say CallByName(t, "cell", vbGet, 3, 4)
    Failures o
    Rules o
    Places o
    Dim d As Object, f As Object
    Set d = CreateObject("Scripting.Dictionary")
    d.Add Item:="it", Key:="k"
    Say d.Item(Key:="k")
    Set f = CreateObject("Scripting.FileSystemObject")
    Say f.BuildPath(Name:="b", Path:="a") & f.FileExists(FileSpec:="no.file")
End Sub
Private Sub Failures(ByVal o As Object)
    On Error Resume Next
    Say o.Add("y", Nope:=4)
    Say Err.Number & " " & Err.Description
    Err.Clear
    Say o.Add("y", Name:="z")
    Say Err.Number & " " & Err.Description
    Err.Clear
    Say o.Add(Qty:=4)
    Say Err.Number & " " & Err.Description
    Err.Clear
    Say o.Nope(Qty:=4)
    Say Err.Number & " " & Err.Description
    Err.Clear
    o.Cell(1, Nope:=2) = "q"
    Say Err.Number & " " & Err.Description
    Err.Clear
    CallByName Nothing, "Add", vbMethod
    Say Err.Number & " " & Err.Description
End Sub
' The call type has to fit the member, a required argument may not be left
' out, and of the error of a member CallByName keeps the number.
Private Sub Rules(ByVal o As Object)
    Dim R As Variant, K As Variant
    On Error Resume Next
    For Each K In Array(vbMethod, vbGet, 3, vbLet, vbSet, 0, 16)
        R = CallByName(o, "Add", K, "y"): Told "Add " & K, R
        R = CallByName(o, "Text", K, "y"): Told "Text " & K, R
        R = CallByName(o, "Level", K): Told "Level " & K, R
    Next
    CallByName o, "Text", vbLet: Told "no value", ""
    R = o.Add(): Told "none", R
    R = o.Add(, 3): Told "omitted", R
    R = o.Add(, Qty:=3): Told "omitted, named", R
    R = CallByName(o, "Add", vbMethod): Told "by name", R
    R = CallByName(o, "Add", vbMethod, "a", 1, 2, 3): Told "too many", R
    R = CallByName(o, "Hidden", vbMethod): Told "private", R
    R = CallByName(o, "Inside", vbMethod): Told "friend", R
    R = CallByName(o, "Count", vbMethod, 1, 2, 3): Told "ParamArray", R
    o.Fail 1000: Told "plain", ""
    CallByName o, "Fail", vbMethod, 1000: Told "1000", ""
    CallByName o, "Fail", vbMethod, 9: Told "9", ""
    CallByName o, "Fail", vbMethod, vbObjectError + 9: Told "Automation", ""
    CallByName o, "Text", vbLet, Null: Told "Null", ""
    o.Text = o: Told "object", ""
    ' The classes of the runtime.
    Dim d As Object
    Set d = CreateObject("Scripting.Dictionary")
    CallByName d, "Add", vbMethod, "k", 1: Told "Add", d.Count
    CallByName d, "Add", vbMethod, "k", 2: Told "Add again", d.Count
    CallByName d, "Add", vbMethod: Told "Add nothing", ""
    R = CallByName(d, "Count", vbMethod): Told "Count", R
    CallByName d, "Count", vbLet, 1: Told "Count =", ""
    CallByName d, "Item", vbLet, "k", 5: Told "Item", d("k")
    R = CallByName(d, "Item", vbGet, "k"): Told "Item", R
End Sub
Private Sub Told(ByVal What As String, ByVal R As Variant)
    If Err.Number <> 0 Then R = Err.Number & " " & Err.Description
    Say What & ": " & R
    Err.Clear
End Sub
' What comes back: an object that is Nothing, and a Variant of another type.
Private Sub Places(ByVal o As Object)
    Dim R As Object, v As Variant, n As Long, a(2) As Variant, k As Long
    On Error Resume Next
    Set R = CallByName(o, "Other", vbGet): Told "Other", R Is Nothing
    Set R = CallByName(o, "Made", vbMethod): Told "Made", R Is Nothing
    CallByName o, "Other", vbLet, 5: Told "Other =", ""
    CallByName o, "Other", vbSet, 5: Told "Set Other", ""
    CallByName o, "Other", vbSet, o: Told "Set Other", o.Other Is o
    v = 5: o.Store v, "x": Told "Variant", v
    v = 5: CallByName o, "Store", vbMethod, v, o: Told "Variant", TypeName(v)
    n = 5: o.Store n, "6": Told "Long", n
    n = 5: o.Store n, "x": Told "Long", n
    k = 1: a(1) = 5: o.Store a(k), "y": Told "element", a(1)
    Set o.Other = Nothing
End Sub
