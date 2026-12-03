VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "COMDLG32.OCX"
Begin VB.Form Form1
   Caption         =   "Print to PDF"
   ClientHeight    =   3000
   ClientWidth     =   4000
   Begin VB.CommandButton Command1
      Caption         =   "Print"
      Height          =   400
      Left            =   100
      Top             =   100
      Width           =   900
   End
   Begin MSComDlg.CommonDialog Dialog1
      Left            =   3000
      Top             =   120
   End
End
Attribute VB_Name = "Form1"
' REQ-0321: a real print job. ShowPrinter (answered by the script) chooses
' "Microsoft Print to PDF"; run_print_pdf.cmake sets WFC_PRINTER=system and
' WFC_PRINTER_OUTPUT, so the document is written to a PDF file. Nothing is
' printed when that printer is missing: the test is skipped.
Option Explicit
Private Const kPdf As String = "Microsoft Print to PDF"
Private Sub Command1_Click()
    Dim p As Object
    Dim found As Boolean
    For Each p In Printers
        If p.DeviceName = kPdf Then found = True
    Next p
    If Not found Then
        Print "SKIP: no " & kPdf
        Exit Sub
    End If
    Dialog1.CancelError = True
    Dialog1.ShowPrinter
    If Printer.DeviceName <> kPdf Then
        Print "FAIL: ShowPrinter chose " & Printer.DeviceName
        Exit Sub
    End If
    Printer.FontName = "Arial"
    Printer.FontSize = 20
    Printer.CurrentX = 1440
    Printer.CurrentY = 1440
    Printer.Print "WFC prints through ShowPrinter"
    Printer.DrawWidth = 4
    Printer.Line (1440, 2880)-Step(4320, 1440), vbRed, B
    Printer.Circle (8000, 3600), 720, vbBlue
    Printer.PaintPicture LoadPicture(App.Path & "\gradient.bmp"), _
        1440, 5040, 2880, 1440
    Printer.NewPage
    Printer.Orientation = vbPRORLandscape
    Printer.Print "Page"; Printer.Page; "in landscape"
    Printer.EndDoc
    Print "printed "; Dialog1.Copies; Dialog1.Orientation; Printer.Orientation
End Sub
