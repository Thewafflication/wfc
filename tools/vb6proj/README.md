# vb6proj

**Content type:** Tool guide

vb6proj looks inside the files of a Visual Basic 6 project, including the
binary ones. It is written in VB6 and built with wfc (ADR-0014).

```text
vb6proj show <file>                   what the file holds
vb6proj hex <file> [offset [length]]  its bytes (offset and length in hex)
vb6proj check <project.vbp>           check every member and binary record
```

`show` takes `.vbp`, `.vbg`, `.vbw`, `.frm`, `.ctl`, `.pag`, `.dob`, `.dsr`,
their binary companions `.frx`, `.ctx`, `.pgx`, `.dox`, `.dsx`, and `.res`.
Any other file (`.dca` too) is shown as its size and first bytes. A file
alone means `show`.

## Run it

Build it once:

```powershell
wfc build tools\vb6proj\vb6proj.vbp -o vb6proj.exe
```

```powershell
.\vb6proj.exe show tests\vb6proj\fixtures\Form1.frm
```

Or run it through wfc, with the arguments after `--`. wfc runs a project in
the project's folder, so give full paths:

```powershell
wfc tools\vb6proj\vb6proj.vbp -- check C:\src\game\Game.vbp
```

## Example

```text
Form1.frm: form
objects:
  Form1 (VB.Form)
    Picture1 (VB.PictureBox)
    Frame1 (VB.Frame)
      List1 (VB.ListBox)
      Option1(0) (VB.OptionButton)
      Option1(1) (VB.OptionButton)
    Label1 (VB.Label)
    Image1 (VB.Image)
binary properties:
  Form1.Icon -> Form1.frx:0000
  ...
Form1.frx: 1424 bytes, 6 records
  0000  picture     1162  icon, 1 image(s), first 16x16, 1150 bytes
  048A  picture       82  bitmap 2x2, 24 bits, 70 bytes
  04DC  picture       55  GIF image 1x1, 43 bytes
  0513  text          57  53 characters "First line\nSecond line, ..."
  054C  list          42  5 items: "Alpha", "Beta", "Gamma", "Delta", ...
  0576  itemdata      26  5 values: 10, 20, 30, -1, 50
```

The columns of a record are its offset (as the `.frm` writes it), its kind,
its length in bytes (with its 4-byte header) and what it holds.

## Source

- `Vb6Files.bas`: the readers. A forms front end will share them.
- `Vb6Proj.bas`: the console program.

The sources keep VB6's CRLF line endings, so the VB6 IDE opens the project
too. Tests: `tests/vb6proj` (`ctest -L vb6proj`).
