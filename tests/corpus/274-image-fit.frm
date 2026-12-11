VERSION 5.00
Begin VB.Form Form1
   ClientHeight    =   3600
   ClientWidth     =   6000
   ScaleHeight     =   3600
   ScaleWidth      =   6000
   Begin VB.Image A
      Height          =   707
      Left            =   103
      Top             =   104
      Width           =   1501
   End
   Begin VB.Image B
      BorderStyle     =   1
      Height          =   707
      Left            =   103
      Top             =   104
      Width           =   1501
   End
   Begin VB.Image C
      Stretch         =   -1
      Height          =   707
      Left            =   103
      Top             =   104
      Width           =   1501
   End
End
Attribute VB_Name = "Form1"
Attribute VB_PredeclaredId = True
Option Explicit
' An Image without Stretch takes the size of its picture (VB6 trace).
Private Sub Form_Load()
    On Error Resume Next
    Set A.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "A set " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    Set A.Picture = LoadPicture(App.Path & "\274-image-fit-a.bmp")
    Ev "A set small " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    A.Width = 900: A.Height = 800
    Ev "A size " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    Set A.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "A set again " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    A.Stretch = True
    Ev "A stretch " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    A.Width = 900: A.Height = 800
    Ev "A size " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    Set A.Picture = LoadPicture(App.Path & "\274-image-fit-a.bmp")
    Ev "A set stretched " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    A.Stretch = False
    Ev "A unstretch " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    Set A.Picture = Nothing
    Ev "A nothing " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    A.BorderStyle = 1 - A.BorderStyle
    Ev "A border " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    Set A.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "A set " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    A.BorderStyle = 1 - A.BorderStyle
    Ev "A border back " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    Set A.Picture = LoadPicture()
    Ev "A empty " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    A.Tag = "x"
    Ev "A appearance " & A.Left & "," & A.Top & " " & A.Width & "x" & A.Height
    Set B.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "B set " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    Set B.Picture = LoadPicture(App.Path & "\274-image-fit-a.bmp")
    Ev "B set small " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    B.Width = 900: B.Height = 800
    Ev "B size " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    Set B.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "B set again " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    B.Stretch = True
    Ev "B stretch " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    B.Width = 900: B.Height = 800
    Ev "B size " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    Set B.Picture = LoadPicture(App.Path & "\274-image-fit-a.bmp")
    Ev "B set stretched " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    B.Stretch = False
    Ev "B unstretch " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    Set B.Picture = Nothing
    Ev "B nothing " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    B.BorderStyle = 1 - B.BorderStyle
    Ev "B border " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    Set B.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "B set " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    B.BorderStyle = 1 - B.BorderStyle
    Ev "B border back " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    Set B.Picture = LoadPicture()
    Ev "B empty " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    B.Tag = "x"
    Ev "B appearance " & B.Left & "," & B.Top & " " & B.Width & "x" & B.Height
    Set C.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "C set " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    Set C.Picture = LoadPicture(App.Path & "\274-image-fit-a.bmp")
    Ev "C set small " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    C.Width = 900: C.Height = 800
    Ev "C size " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    Set C.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "C set again " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    C.Stretch = True
    Ev "C stretch " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    C.Width = 900: C.Height = 800
    Ev "C size " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    Set C.Picture = LoadPicture(App.Path & "\274-image-fit-a.bmp")
    Ev "C set stretched " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    C.Stretch = False
    Ev "C unstretch " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    Set C.Picture = Nothing
    Ev "C nothing " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    C.BorderStyle = 1 - C.BorderStyle
    Ev "C border " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    Set C.Picture = LoadPicture(App.Path & "\274-image-fit-b.bmp")
    Ev "C set " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    C.BorderStyle = 1 - C.BorderStyle
    Ev "C border back " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    Set C.Picture = LoadPicture()
    Ev "C empty " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    C.Tag = "x"
    Ev "C appearance " & C.Left & "," & C.Top & " " & C.Width & "x" & C.Height
    Unload Me
End Sub
