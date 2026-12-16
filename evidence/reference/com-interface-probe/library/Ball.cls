VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Ball"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements IShape
Public Function Hello() As String
    Hello = "ball"
End Function
Private Function IShape_Area(ByVal w As Double) As Double
    IShape_Area = w * 3
End Function
Private Property Get IShape_Sides() As Long
End Property
Private Property Let IShape_Sides(ByVal v As Long)
End Property
