VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
  Persistable = 0  'NotPersistable
  DataBindingBehavior = 0  'vbNone
  DataSourceBehavior  = 0  'vbNone
  MTSTransactionMode  = 0  'NotAnMTSObject
END
Attribute VB_Name = "Hidden"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = False
Attribute VB_Exposed = False
Option Explicit
Public Value As Long
Public Function Hello(ByVal n As Long) As Long
    Hello = n + 1
End Function
Private Function Secret() As Long
    Secret = 1
End Function
Private Sub Class_Terminate()
    Trace "Hidden.Term"
End Sub
