VERSION 1.0 CLASS
BEGIN
  MultiUse = -1
END
Attribute VB_Name = "DefaultHolder"
Option Explicit
Public Enum HolderKind
    hkPlain = 12
    hkOther
End Enum

Public Sub Tell(Optional ByVal n As Long = TopLimit, Optional ByVal k As HolderKind = hkOther, Optional ByVal s As Shade = shDark)
    Print n; k; s
End Sub
