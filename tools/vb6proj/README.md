# vb6proj

The Windows WFC release packages include `vb6proj.exe` and `vb6projw.exe`.
Both use the `wfcrt.dll` supplied with WFC.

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
vb6proj add <project.vbp> <file>      add a member, a library or a project
vb6proj remove <project.vbp> <file>   remove one (the file stays)
```

`show` takes `.vbp`, `.vbg`, `.vbw`, `.frm`, `.ctl`, `.pag`, `.dob`, `.dsr`,
their binary companions `.frx`, `.ctx`, `.pgx`, `.dox`, `.dsx`, `.res`, and
type libraries (`.tlb`, `.olb`, `.dll`, `.ocx`; MSFT or the older SLTG):
their name, GUID and version, and the line a project gives them. Any other file (`.dca` too) is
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

`--json` with any command answers in JSON: `show` gives what the readers
find (members and references, objects and records, resources, a library's
GUID and version), `check` its problems, an edit what changed or what went
wrong.

```powershell
vb6proj show --json Game.vbp
vb6proj check --json Game.vbp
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

`add` also writes the member's line in the `.vbw` beside the project (as a
window never opened); `remove` takes it out, and warns when `Startup`
still names the form it removed.

`remove` takes a library by its file (`MSCOMCTL.OCX`) or its GUID. It keeps
a control library that a form still uses (`Begin MSComctlLib.ListView`).

Another project (an ActiveX DLL, EXE or control project) is added as a
reference, with its path relative to the project, and removed by its path:

```powershell
vb6proj add Game.vbp ..\Shapes\Shapes.vbp
vb6proj remove Game.vbp ..\Shapes\Shapes.vbp
```

```text
Game.vbp: added Reference=*\A..\Shapes\Shapes.vbp
Game.vbp: removed Reference=*\A..\Shapes\Shapes.vbp
```

## The forms program

`vb6projw.vbp` puts the same commands on one window:

```powershell
wfc build tools\vb6proj\vb6projw.vbp -o vb6projw.exe
.\vb6projw.exe C:\src\game\Game.vbp
```

Type a file in **File**, choose one with **...**, or give it on the
command line, and press **Show**: the report is what `vb6proj show` prints, and the list holds what
can be edited. For a form that is its binary properties: choose one, type or
choose (**...**) a file in **With**, and **Extract**, **Replace** or **Clear** it (Replace with
nothing chosen asks for a property, to add one). A picture shows under the
list. For a project it is its
members, libraries and referred projects: **Add** adds the file in **With**, **Remove** removes
the one chosen (or the one in **With**), and **Check** checks the project.
The line at the bottom says what changed, or what went wrong.

## Source

- `Vb6Files.bas`: the readers and the edits.
- `Vb6Report.bas`: `show` and `check` as lines of text, printed or
  collected.
- `Vb6Proj.bas`: the console program (`vb6proj.vbp`).
- `Vb6ProjForm.frm`: the forms program (`vb6projw.vbp`).

The sources keep VB6's CRLF line endings, so the VB6 IDE opens the project
too. Tests: `tests/vb6proj` (`ctest -L vb6proj`).
