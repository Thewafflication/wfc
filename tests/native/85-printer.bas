' REQ-0321: compiled code prints on the Printer and changes it like the
' interpreter (both on the virtual printer).
Option Explicit
Sub Main()
    Dim p As Object
    Dim i As Long
    Dim names As String
    For Each p In Printers
        names = names & p.DeviceName & ";"
    Next p
    Print Printers.Count; names
    For i = 0 To Printers.Count - 1
        Print i; Printers(i).DriverName; " "; Printers(i).Port
    Next i
    Set Printer = Printers(Printers.Count - 1)
    Print Printer.DeviceName; Printer.ScaleWidth; Printer.ScaleHeight
    Printer.FontSize = 12
    Printer.CurrentX = 100
    Printer.Print "Total:"; 42
    Print Printer.CurrentX; Printer.CurrentY
    Printer.Line (0, 0)-Step(500, 250), vbBlue, B
    Printer.Circle (1000, 1000), 300, vbRed
    Print Printer.CurrentX; Printer.CurrentY; Printer.TextWidth("12345")
    Printer.NewPage
    Printer.ScaleMode = vbCentimeters
    Printer.Orientation = vbPRORLandscape
    Print Printer.Page; Printer.Orientation; Printer.ScaleWidth
    On Error Resume Next
    Printer.Duplex = 9
    Print "error"; Err.Number
    On Error GoTo 0
    Printer.EndDoc
    Print Printer.Page
End Sub
