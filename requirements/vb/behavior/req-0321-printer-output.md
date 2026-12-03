# REQ-0321 — Printer and Printers reach the Windows printers

**Content type:** Project requirement

**Status:** Proposed

**Source:** Installed `VB6.OLB` (`REQ-0049`); VB6 Printer object documentation

## Scope

The `Printer` and `Printers` global objects and `CommonDialog.ShowPrinter`.

## Requirement

- `Printers` lists the printers of the spooler (`EnumPrinters`), with
  `Count`, `Printers(i)` and `For Each`; each has `DeviceName`, `DriverName`
  and `Port`. `Printer` is the default printer (`GetDefaultPrinter`);
  `Set Printer = Printers(i)` changes it for the program (interpreted and
  compiled code).
- `Printer` is a drawing surface like a PictureBox: `Print`, `Line`,
  `Circle`, `PSet`, `PaintPicture`, `CurrentX/Y`, `Font*`, `TextWidth`,
  `TextHeight`, `Scale*` in printer units (the printable area). `Width` and
  `Height` are the paper size in twips and can be set (a user paper size).
  `Orientation`, `Copies`, `PaperSize`, `PaperBin`, `ColorMode`, `Duplex`,
  `PrintQuality` and `Zoom` change the printer's DEVMODE (invalid values:
  error 380); changes made while a page is drawn apply from the next page.
- The first output starts the document (`StartDoc`, `StartPage`);
  `NewPage` ends the page; `EndDoc` ends the job (no blank page after
  `NewPage`); `KillDoc` abandons it; a document left open is printed when
  the program ends. A failed job raises error 482 at `NewPage`/`EndDoc`.
  `PrintForm` prints the form's surface on the current page and starts a
  new one. The job is named after `App.Title`.
- Tests never reach a printer: headless and scripted runs use the virtual
  printer ("WFC Virtual Printer", Letter, 600 dpi), which writes each
  document's text to the debug output as `[Printer]` lines at `EndDoc`.
  Programs shown in real windows (`--gui`, `--text-ui`) use the system
  printers. `WFC_PRINTER=system|virtual` overrides the choice and
  `WFC_PRINTER_OUTPUT=<file>` sends every document to a file
  (`DOCINFO.lpszOutput`, e.g. a PDF with "Microsoft Print to PDF").
  Winelib builds keep the virtual printer.
- `ShowPrinter` (and `Action = 5`) shows the Print dialog with the
  program's printer selected and returns `Copies`, `FromPage`, `ToPage`,
  `Flags`, `Orientation` and `hDC`. With `PrinterDefault` (True by default)
  the chosen printer becomes the program's `Printer` with those copies and
  orientation; unlike VB6, the system's default printer is not changed.
  Headless, `answer printer <name>[,copies[,orientation]]` answers it.

## Verification

**Method:** Test

**References:** `tests/corpus/169-printer`, `187-form-printform`,
`247-printer-surface`, `248-showprinter`, `tests/native/85-printer.bas`, and
`TC-REQ0321-print-to-pdf` (`tests/printing`): a job chosen with
`ShowPrinter` printed through "Microsoft Print to PDF" with
`WFC_PRINTER_OUTPUT`; the PDF must have a portrait and a landscape page and
the picture. It is skipped where that printer is not installed.

## Relationships

- **Derived from:** `REQ-0049`, `REQ-0067`
- **Depends on:** `REQ-0113`
- **Conflicts with:** None known

## Implementation Record

Implemented in `src/ui/printer_device.cpp` (devices), `src/ui/gdi_draw.cpp`
(GDI drawing shared with the Win32 host), `src/interpreter/forms.cpp` and
`lib/wfc-comdlg32` (`ShowPrinter`, its REQ-0005 and REQ-0006). Printers are
opened on first use, so listing `Printers` stays fast. The real Print
dialog was not exercised interactively.
