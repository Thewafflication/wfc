' REQ-0321: the Printer is a drawing surface on the virtual printer (tests
' never reach a real one). Geometry, scale modes, the current position,
' pages, job settings and the Printers collection.
Option Explicit
Sub Main()
    Dim p As Object
    Print TypeName(Printer); " "; TypeName(Printers); Printers.Count
    For Each p In Printers
        Print "each "; p.DeviceName; " "; p.DriverName; " "; p.Port
    Next p
    Print Printer.Width; Printer.Height; Printer.ScaleWidth; Printer.ScaleHeight
    Print Printer.TwipsPerPixelX; Printer.TwipsPerPixelY; Printer.hDC
    Printer.ScaleMode = vbInches
    Print "inches"; Printer.ScaleWidth; Printer.ScaleHeight
    Printer.ScaleMode = vbPixels
    Print "pixels"; Printer.ScaleWidth; Printer.ScaleHeight
    Printer.Scale (0, 0)-(100, 200)
    Print "user"; Printer.ScaleMode; Printer.ScaleWidth; Printer.ScaleHeight
    Printer.ScaleMode = vbTwips
    Printer.FontSize = 10
    Print "text"; Printer.TextWidth("abcd"); Printer.TextHeight("x")
    Printer.CurrentX = 720
    Printer.CurrentY = 1440
    Printer.Print "Hello";
    Print "after;"; Printer.CurrentX; Printer.CurrentY
    Printer.Print " world"
    Print "after line"; Printer.CurrentX; Printer.CurrentY
    Printer.Line (0, 0)-(1000, 1000), vbRed, BF
    Printer.Circle (2000, 2000), 500
    Printer.PSet (10, 10)
    Print "line"; Printer.CurrentX; Printer.CurrentY
    Printer.NewPage
    Print "page"; Printer.Page; Printer.CurrentX; Printer.CurrentY
    Printer.Print "second page"
    Printer.Orientation = vbPRORLandscape
    Print "landscape"; Printer.Orientation; Printer.Width; Printer.Height
    Printer.Orientation = vbPRORPortrait
    Printer.PaperSize = vbPRPSA4
    Print "A4"; Printer.PaperSize; Printer.Width; Printer.Height
    Printer.Width = 7200
    Print "custom"; Printer.PaperSize; Printer.Width; Printer.Height
    Printer.Copies = 3
    Printer.Zoom = 50
    Printer.ColorMode = vbPRCMColor
    Printer.Duplex = vbPRDPVertical
    Printer.PrintQuality = vbPRPQDraft
    Print "job"; Printer.Copies; Printer.Zoom; Printer.ColorMode; _
        Printer.Duplex; Printer.PrintQuality; Printer.PaperBin
    On Error Resume Next
    Printer.Orientation = 3
    Print "bad orientation"; Err.Number; Err.Description
    Err.Clear
    Printer.Copies = 0
    Print "bad copies"; Err.Number
    Err.Clear
    Printer.Page = 4
    Print "page is read-only"; Err.Number
    Err.Clear
    On Error GoTo 0
    Printer.Font.Bold = True
    Print "font"; Printer.FontBold; Printer.Font.Name; Printer.FontCount
    Printer.EndDoc
    Print "ended"; Printer.Page
    Printer.Print "killed"
    Printer.KillDoc
    Printer.EndDoc
    Set Printer = Printers(0)
    Print "set "; Printer.DeviceName; Printer.FontBold
End Sub
