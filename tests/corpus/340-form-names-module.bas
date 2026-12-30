Attribute VB_Name = "FormNamesOther"
Option Explicit

' Names that a form has too.
Public Tag As String
Public Height As Long
Public Left As Long
Public Arr(3) As String
Public Const Icon = "module icon"
Public Enum Numbers
    BorderStyle = 77
    MinButton = 78
End Enum
Public Declare Function Refresh Lib "kernel32" _
    Alias "GetTickCount" () As Long

Public Sub Say(ByVal s As String)
    Print s
End Sub

Public Function Caption(Optional ByVal n As Long) As String
    Caption = "module caption" & n
End Function

Public Sub Move(ByVal n As Long)
    Say "module move" & n
End Sub

Public Function Box() As String
    Box = "module box"
End Function

Public Property Get Font() As Object
    Say "module get"
End Property

Public Property Set Font(ByVal o As Object)
    Say "module set"
End Property

Public Function ScaleWidth() As Long
    ScaleWidth = 1
End Function

Public Function Point(ByVal x As Single, ByVal y As Single) As Long
    Point = 77
End Function

Public Sub Hide()
    Say "module hide"
End Sub

Public Sub Cls()
    Say "module cls"
End Sub

Public Sub Change(s As String)
    s = s & "changed"
End Sub

' Names that only a UserControl or an MDIForm has.
Public Sub Arrange(ByVal n As Long)
    Say "module arrange" & n
End Sub

Public Function Extender() As String
    Extender = "module extender"
End Function

' Called from the form: the names here are the ones of the module.
Public Function Back() As String
    Tag = Tag & "+"
    Hide
    Back = Caption & " " & Tag
End Function
