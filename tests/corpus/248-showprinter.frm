VERSION 5.00
Object = "{F9043C88-F6F2-101A-A3C9-08002B2F49FB}#1.2#0"; "COMDLG32.OCX"
Begin VB.Form Form1
   Caption         =   "ShowPrinter"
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
' REQ-0321: ShowPrinter returns a printer the program prints on; the
' scripted answer stands for the user (tests never reach a real printer).
Option Explicit
Private Sub Command1_Click()
    Print "default"; Dialog1.PrinterDefault; Printer.Copies; Printer.Orientation
    Dialog1.CancelError = True
    On Error Resume Next
    Dialog1.ShowPrinter
    Print "chosen"; Err.Number; Dialog1.Copies; Dialog1.Orientation
    Print "printer "; Printer.DeviceName; Printer.Copies; Printer.Orientation
    Printer.Print "on the chosen printer"
    Printer.EndDoc
    Dialog1.ShowPrinter
    Print "cancelled"; Err.Number
    Err.Clear
    Dialog1.PrinterDefault = False
    Dialog1.Action = 5
    Print "unknown "; Err.Number; Printer.DeviceName; Printer.Copies
End Sub
