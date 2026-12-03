# vb6proj

**Content type:** Tool guide

vb6proj looks inside the files of a Visual Basic 6 project, including the
binary ones, and edits them. It is written in VB6 and built with wfc
(ADR-0014).

```text
vb6proj show <file>                   what the file holds
vb6proj hex <file> [offset [length]]  its bytes (offset and length in hex)
vb6proj check <project.vbp>           check every member and binary record
vb6proj extract <form> <Object.Property> <file>
                                      write what a binary property holds
vb6proj replace <form> <Object.Property> <file>
                                      set it (or add it) from a file
vb6proj clear <form> <Object.Property>
                                      take a binary property out
vb6proj add <project.vbp> <file>      add a member or a library
vb6proj remove <project.vbp> <file>   remove one (the file stays)
```

`show` takes `.vbp`, `.vbg`, `.vbw`, `.frm`, `.ctl`, `.pag`, `.dob`, `.dsr`,
their binary companions `.frx`, `.ctx`, `.pgx`, `.dox`, `.dsx`, `.res`, and
type libraries (`.tlb`, `.olb`, `.dll`, `.ocx`): their name, GUID and
version, and the line a project gives them. Any other file (`.dca` too) is
shown as its size and first bytes. A file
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

## Edit

`extract` and `replace` name a property as `show` lists it: `Form1.Icon`,
`Picture1.Picture`, `Option1(1).Picture` for a control array. `<form>` is
the `.frm`, `.ctl`, `.pag` or `.dob`, or its binary companion. The file
holds:

| Record | The file |
| --- | --- |
| picture | the image itself (`.bmp`, `.ico`, `.cur`, `.gif`, `.jpg`, ...) |
| text (`$"..."` property) | the text |
| `List` | one item per line |
| `ItemData` | one number per line |
| anything else | the record's bytes |

```powershell
vb6proj extract Form1.frm Picture1.Picture logo.bmp
vb6proj replace Form1.frm Picture1.Picture new-logo.gif
```

`replace` moves the records after the one it changes and rewrites their
offsets in the form file; nothing else in either file changes, so extract
then replace gives the same bytes back.

A property that has no record yet gets one at the end of the binary file
(made beside the form when there is none) and a line in its object's block,
laid out like the lines around it. vb6proj knows the picture properties
(`Picture`, `Icon`, `MouseIcon`, `DragIcon`, `DownPicture`,
`DisabledPicture`, `MaskPicture`, `Palette`), `List`, `ItemData`, and the
strings `Caption`, `Text`, `Tag`, `ToolTipText`; a string the form file
holds itself moves to the binary file. A picture must be a bitmap, icon,
cursor, GIF, JPEG or metafile (VB6 loads no PNG). A `MouseIcon` shows only
with `MousePointer = 99`.

`clear` takes a record out and moves the records after it back. A picture,
list or ItemData loses its line in the form file; a string becomes `""`.
Adding a property and clearing it gives the same bytes back.

```powershell
vb6proj replace Form1.frm Command1.Picture ok.bmp
vb6proj clear Form1.frm Form1.Icon
```

`add` puts a member after the others of its kind (`Form=`, `Module=Name;
file`, `Class=`, `UserControl=`, `PropertyPage=`, `UserDocument=`,
`Designer=`); a `.res` becomes the project's `ResFile32`. A member path that
is not absolute is relative to the project's folder.

A type library is added the same way: an `.ocx` as `Object=` (its controls
go in the toolbox), a `.tlb`, `.olb` or `.dll` as `Reference=`. vb6proj
reads the GUID, version and description from the library itself:

```powershell
vb6proj add Game.vbp C:\Windows\SysWOW64\MSCOMCTL.OCX
vb6proj add Game.vbp C:\Windows\SysWOW64\scrrun.dll
```

```text
Game.vbp: added Object={831FDD16-0C5C-11D2-A9FC-0000F8754DA1}#2.0#0; MSCOMCTL.OCX
Game.vbp: added Reference=*\G{420B2830-E718-11CF-893D-00A0C9054228}#1.0#0#C:\Windows\SysWOW64\scrrun.dll#Microsoft Scripting Runtime
```

`remove` takes a library by its file (`MSCOMCTL.OCX`) or its GUID. It keeps
a control library that a form still uses (`Begin MSComctlLib.ListView`).

## Source

- `Vb6Files.bas`: the readers. A forms front end will share them.
- `Vb6Proj.bas`: the console program.

The sources keep VB6's CRLF line endings, so the VB6 IDE opens the project
too. Tests: `tests/vb6proj` (`ctest -L vb6proj`).
