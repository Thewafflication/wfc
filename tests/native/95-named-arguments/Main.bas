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
