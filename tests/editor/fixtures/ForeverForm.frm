VERSION 5.00
Begin VB.Form ForeverForm
   Caption         =   "Forever"
   ClientHeight    =   1200
   ClientLeft      =   60
   ClientTop       =   360
   ClientWidth     =   3000
End
Attribute VB_Name = "ForeverForm"
Option Explicit

' Counts its starts in started.txt and stays open until it is ended.
Private Sub Form_Load()
    Dim f As Integer
    f = FreeFile
    Open App.Path & "\started.txt" For Append As #f
    Print #f, "started"
    Close #f
End Sub
