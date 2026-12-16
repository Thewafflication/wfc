VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Cart"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = True
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = True
Option Explicit
Implements IShape
Public Id As Long
Private mSides As Long
Public Function Hello() As String
    Hello = "cart" & Id
End Function
Public Function MakeShape() As IShape
    Set MakeShape = Me
End Function
Public Function NewShape() As IShape
    Set NewShape = New Cart
End Function
Public Function AsObj() As Object
    Set AsObj = Me
End Function
Public Function AsVar() As Variant
    Dim s As IShape
    Set s = Me
    Set AsVar = s
End Function
Private Function IShape_Area(ByVal w As Double) As Double
    IShape_Area = w * 2
End Function
Private Property Get IShape_Sides() As Long
    IShape_Sides = mSides
End Property
Private Property Let IShape_Sides(ByVal v As Long)
    mSides = v
End Property
