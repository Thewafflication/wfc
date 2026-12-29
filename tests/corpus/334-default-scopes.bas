Attribute VB_Name = "DefaultScopesMain"
Option Explicit
' Which constants the default values of parameters name: those of the module
' that declares the procedure. The answers are VB6's.
Private Enum Level
    LevelLow = 3
    LevelHigh = 9
End Enum
Private Const Twice = Level.LevelLow * 2
Private Const Start As Long = 99
Private Const Label = "module"

Private Sub Qualified(Optional ByVal n As Level = Level.LevelLow, _
                      Optional ByVal m As Long = -Level.LevelHigh)
    Print n; m; Twice
End Sub

Private Sub Show(Optional ByVal n As Long = Start)
    Print n;
End Sub

Private Sub CallWithOwnConstant()
    Const Start = 5
    Show
    Print Start
End Sub

Private Sub NoObject(Optional ByVal o As Object = Nothing)
    Print o Is Nothing
End Sub

Sub Main()
    Dim h As New DefaultScopesHolder, o As Object, bounds(Level.LevelLow)
    Qualified
    Qualified LevelHigh
    CallWithOwnConstant
    NoObject
    h.Tell
    h.Tell , "given"
    h.TellWithOwnConstant
    Set o = h
    o.Tell
    o.Tell 4
    Print h.Value; UBound(bounds)
End Sub
