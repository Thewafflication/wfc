VERSION 5.00
Begin VB.MDIForm mdiMain
   BackColor       =   &H8000000C&
   Caption         =   "running"
   ClientHeight    =   4000
   ClientLeft      =   3000
   ClientTop       =   3000
   ClientWidth     =   7000
   LinkTopic       =   "mdiMain"
   Begin VB.Menu mnuMain
      Caption         =   "&Main"
      Begin VB.Menu mnuNew
         Caption         =   "&New"
      End
   End
End
Attribute VB_Name = "mdiMain"
Attribute VB_GlobalNameSpace = False
Attribute VB_Creatable = False
Attribute VB_PredeclaredId = True
Attribute VB_Exposed = False
Option Explicit

Private Sub MDIForm_Load()
    frmChild.Show
End Sub
Private Sub mnuMain_Click()
    Trace = Trace & "Main;"
    mnuNew.Caption = "New!"
End Sub
Private Sub mnuNew_Click()
    Trace = Trace & "New;"
End Sub
