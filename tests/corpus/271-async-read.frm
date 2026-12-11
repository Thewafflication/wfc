VERSION 5.00
Begin VB.Form Form1
   ClientHeight    =   3000
   ClientLeft      =   60
   ClientTop       =   345
   ClientWidth     =   4000
   ScaleHeight     =   3000
   ScaleWidth      =   4000
   Begin Project1.Reader One
      Height          =   900
      Left            =   120
      Top             =   240
      Width           =   1500
   End
End
Attribute VB_Name = "Form1"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit
Private Sub Form_Load()
    Dim folder As String, name As String, f As Integer
    folder = Environ$("TEMP")
    name = folder & "\wfc271.txt"
    f = FreeFile
    Open name For Output As #f
    Print #f, "hello async";
    Close #f
    Ev "bytes"
    One.Go folder, name, vbAsyncTypeByteArray, "Data"
    Ev "file"
    One.Go folder, name, vbAsyncTypeFile
    Ev "picture of text"
    One.Go folder, name, vbAsyncTypePicture, "Pic"
    Ev "url"
    One.Go folder, "file:///" & Replace(name, "\", "/"), _
        vbAsyncTypeByteArray, "Url"
    Ev "missing"
    One.Go folder, folder & "\wfc271-missing.txt", vbAsyncTypeByteArray, "None"
    One.Cancel "Data"
    Kill name
    Unload Me
End Sub
