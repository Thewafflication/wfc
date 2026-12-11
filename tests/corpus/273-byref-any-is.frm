VERSION 5.00
Begin VB.Form Form1
   Caption         =   "ByRef"
   ClientHeight    =   1500
   ClientWidth     =   3000
   Begin VB.PictureBox Pic
      Height          =   500
      Width           =   500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Type RECT
    L As Long
    T As Long
    R As Long
    B As Long
End Type
Private Declare Function IsRectEmpty Lib "user32" (r As Any) As Long
Private Declare Function SetRect Lib "user32" (r As Any, ByVal a As Long, ByVal b As Long, ByVal c As Long, ByVal d As Long) As Long
Private Declare Function GetWindowThreadProcessId Lib "user32" (ByVal hwnd As Long, id As Any) As Long
Private Sub IncL(n As Long)
    n = n + 1
End Sub
Private Sub IncR(r As RECT)
    r.L = r.L + 1
End Sub
Private Sub Same(c As Object, f As Form, k As Control)
    Dim v As Variant, o As Object
    Set v = c
    Set o = Me
    Ev (c Is Me) & (o Is Me) & (f Is Me) & (k Is Me) & (v Is Me)
    Ev (c Is o) & (c Is Pic) & (c Is k) & (Me Is c) & (c Is Nothing)
End Sub
Private Sub Form_Load()
    Dim r As RECT, n As Long, a(1) As Long, id As Long
    ' The last ByRef argument before Else.
    If True Then IncL n Else IncL n
    If False Then IncL n Else IncL n
    If True Then IncL a(1) Else IncL a(0)
    If True Then IncR r Else IncR r
    If True Then Call IncL(n) Else IncL n
    Ev n & " " & a(0) & a(1) & " " & r.L
    ' A variable given to As Any passes its address.
    r.L = 0
    Ev IsRectEmpty(r)
    SetRect r, 1, 2, 3, 4
    Ev IsRectEmpty(r) & " " & r.L & r.T & r.R & r.B
    GetWindowThreadProcessId Me.hWnd, id
    Ev id <> -1
    ' Is between a late-bound object and Me.
    Same Pic, Me, Pic
    Same Me, Me, Pic
    Unload Me
End Sub
