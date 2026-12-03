VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "comdlg32.ocx"
Begin VB.Form Form1
   Caption         =   "CommonDialog members"
   ClientHeight    =   1000
   ClientWidth     =   2000
   Begin MSComDlg.CommonDialog CD
      Left            =   0
      Top             =   0
      _ExtentX        =   847
      _ExtentY        =   847
      _Version        =   393216
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
' MP-0010 WP-2: CommonDialog members the type library lists but the control
' refuses, measured with VB6 (wfc-comdlg32 REQ-0002).
Option Explicit

Private Sub Form_Load()
    On Error Resume Next
    CD.FileName = "C:\dir\name.txt"
    Debug.Print "FileTitle get "; CD.FileTitle; Err.Number: Err.Clear
    CD.FileTitle = "x.txt"
    Debug.Print "FileTitle let"; Err.Number; " "; Err.Description; " now "; CD.FileTitle: Err.Clear
    CD.hDC = 5
    Debug.Print "hDC let"; Err.Number; " "; Err.Description: Err.Clear
    Dim a As Variant
    a = CD.Action
    Debug.Print "Action get"; Err.Number; " "; Err.Description; " "; a: Err.Clear
    CD.Action = 0
    Debug.Print "Action let 0"; Err.Number; " "; Err.Description: Err.Clear
    Debug.Print "Color "; TypeName(CD.Color); " Orientation "; TypeName(CD.Orientation); _
        " MaxFileSize "; TypeName(CD.MaxFileSize); " FontSize "; TypeName(CD.FontSize); Err.Number: Err.Clear
    Dim o As Object
    Set o = CD.Object
    o.FileTitle = "y.txt"
    Debug.Print "late FileTitle let"; Err.Number; " "; Err.Description; " now "; o.FileTitle: Err.Clear
    Unload Me
End Sub
