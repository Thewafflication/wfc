# ADR-0014: vb6proj, a Project-File Tool Written in VB6

**Content type:** Architecture decision record

**Status:** Accepted by the owner (2026-12-02); slice 1 (read-only, every
format), slice 2 (editing binary records and project members) and slice 3
(libraries, adding and clearing binary properties) and the forms front
end done

**Date:** 2026-12-02

## Context

The owner asked for a tool for working with the files of a VB6 project,
especially the binary ones. A VB6 project is a set of text files that name
each other (`.vbp`, `.vbg`, `.vbw`, the design part of `.frm`, `.ctl`,
`.pag`, `.dob`, `.dsr`), binary companions the text files point into
(`.frx`, `.ctx`, `.pgx`, `.dox`, `.dsx`, `.dca`) and Win32 resource files
(`.res`). WFC already reads several of them in C++ to run projects:
`src/project.cpp` (`.vbp`), `src/ui/frm_parser.cpp` (`.frm` and `.frx`
records) and `src/interpreter/resources.cpp` (`.res`).

## Decision Drivers

- The owner wants the tool written in VB6 and built by wfc. It is a program
  that wfc itself must run well.
- Scriptable from a console and testable as text, and later usable as a
  forms program too.
- Read and check first; edit later, once the record layouts are proven on
  real files.

## Decision

1. **Written in VB6, in `tools/wfc-editor`.** `Vb6Files.bas` reads the formats
   and returns their parts as user-defined types (`KeyEntry`, `FormObject`,
   `BinaryReference`, `BinaryRecord`, `ResourceEntry`). `Vb6Proj.bas` is the
   console front end. A forms front end comes later and reuses
   `Vb6Files.bas` unchanged. The C++ readers stay the reference for the
   formats. The VB6 code doesn't call them.
2. **A console program first** (owner's choice: both front ends, console
   first): `vb6proj show <file>`, `vb6proj hex <file> [offset [length]]`,
   `vb6proj check <project.vbp>`. A file alone means `show`.
3. **Slice 1 is read-only and covers every format** (owner's choice).
4. **A binary record is found from the references.** A companion has no
   index of its own: each property the text file stores there names an
   offset (`Picture = "Form1.frx":0042`, `Caption = $"Form1.frx":0000`).
   vb6proj sorts the referenced offsets; a record ends where the next one
   starts, or at the end of the file. Every record is a 32-bit length and
   that many bytes. A picture's bytes are `lt` 00 00, the image length and
   the image (bitmap, icon, cursor, GIF, JPEG, PNG, metafile). A `$` string is
   the text itself. A `List` is a 16-bit count and each item as a 16-bit
   length and its text. An `ItemData` is a 16-bit count and 32-bit values.
   The picture and string layouts were checked on the vb6games forms. The
   list layout is the one wfc's corpus uses (172); no VB6-written list record
   was available to confirm it.
5. **wfc gains `Command$`.** It returned "" everywhere. Now
   `wfc <project> -- <arguments>` passes everything after `--` to the
   program, quoting arguments that hold spaces. A built program returns its
   own command line after the program name, as VB6 does.
6. **wfc honours `Access Read`.** `Open ... For Binary Access Read`
   opened the file for writing too, so read-only files (Program Files)
   failed with error 70. It now opens them read-only; a missing file is
   error 53.
7. **Slice 2 edits by splicing bytes** (owner: start slice 2). A file is read
   whole as a String, one character per byte (`Get` of a String in Binary
   mode), and only the bytes an edit concerns change; the result is written
   beside the file and then takes its place. `replace` writes the new record
   in the old one's place, moves the records after it, and rewrites only the
   offset digits of their references in the form file (in VB6's form: upper
   case, at least four digits). The contents a record holds are exchanged as
   files in the form `extract` writes them, so extract then replace gives the
   same bytes back.
8. **A library's line is read from the library** (slice 3; the owner: keep
   working). `add` and `remove` take type libraries as well as members. The
   GUID, version, name and description come from the library's MSFT header,
   which vb6proj finds by its signature (`MSFT` 02 00 01 00) in the file:
   at the start of a `.tlb`, inside the `TYPELIB` resource of a `.dll`,
   `.ocx` or `.olb`, without reading the PE resource directory. The version
   is written as VB6 writes it, major.minor in hex, and the locale as 0. An
   `.ocx` becomes `Object={GUID}#ver#0; FILE.OCX`; any other library
   `Reference=*\G{GUID}#ver#0#path#Description`, with the path relative to
   the project's folder when it is inside it. Checked against every
   `Reference=` and `Object=` line in the repository whose library is on
   this machine (stdole2, MSCOMCTL, MSCOMCT2, comdlg32, mswinsck, msxml6,
   ieframe): the same lines.
9. **Adding and clearing binary properties** (slice 3). `replace` on a
   property with no record appends one to the binary companion (made when
   the form has none) and points the property at it: the property's own
   line when the form file holds its value, or a new line before the
   object's first child block or its `End`, with `=` in the column of the
   object's other properties. VB6 reads a form's properties in any order.
   The record's kind comes from the property's name. `clear` cuts a record
   out and moves the later ones back; a string becomes `""`, other
   properties lose their line.
10. **The forms front end shares the console's report** (the owner's choice
    of both front ends). `show` and `check` moved from `Vb6Proj.bas` to
    `Vb6Report.bas`, which writes each line through `Emit`: printed for the
    console, collected as text for the window. `vb6projw.vbp` is one form
    (`Vb6ProjForm.frm`) over `Vb6Files.bas` and `Vb6Report.bas`; its edits
    call the same functions as the console's.

## Consequences

- wfc compiles vb6proj to machine code. Slice 1 ran interpreted: the
  compiler could not `Get` into an array ("this variable cannot be read from
  a file here"), so wfc fell back to the interpreter. Since 2026-12-02 it
  reads a whole array (corpus 250), and `wfc tools/wfc-editor/vb6proj.vbp`
  runs native code.
- vb6proj keeps the bytes of the file it reads in one module-level array
  (`ByteAt`, `WordAt`, `DWordAt`). In slice 1 wfc's interpreter copied an
  array passed ByRef on every call (8 ms per call for a 34 KB `Byte` array
  in the 0.8.31 release, 3-5 ms in 0.9.0); native code never did, but
  vb6proj ran interpreted. Since 2026-12-02 the interpreter lends the
  array to the parameter (0.01 ms per call, corpus 254).
- `wfc <project>` runs a project in the project's folder, so arguments
  given to `wfc tools/wfc-editor/vb6proj.vbp -- ...` must be full paths. A
  built `vb6proj.exe` takes relative paths.

## What Is Built

Slice 1 (2026-12-02):

| File | `show` gives |
| --- | --- |
| `.vbp` | name, type, startup, members (kind, name, file), references and controls, other settings by section |
| `.vbg` | startup project, projects |
| `.vbw` | each member's code and designer window: position, closed, maximized, minimized |
| `.frm` `.ctl` `.pag` `.dob` `.dsr` | the object tree (with control-array indexes), every property kept in a companion, then each companion's records: offset, kind, length, what it holds |
| `.frx` `.ctx` `.pgx` `.dox` `.dsx` | the same, through the text file beside it (a `.dsx` record as bytes: its layout is not known) |
| `.res` | every resource: type, name, language, size, what it holds (bitmap and icon sizes, PNG icons, RIFF, MIDI); the strings of string tables with their ids |
| `.dca` and anything else | size and the first 64 bytes |

`check` reads every member of a project and reports a missing member or
companion, a record that is past the end or overlaps the next one, leading
bytes no property owns, and a `.res` that stops early. Run on the vb6games
projects it found one real problem (`connect4/PConnect4.vbp` names
`..\Win_Dialogs\Classes\ColorDialog.cls`, which does not exist).

Tests: `tools/wfc-editor/tests/vb6proj/cases/<name>.args` run through wfc
(`TC-ADR0014-vb6proj-<name>`) against fixtures that cover every record kind
and a damaged form, project and resource file
(`tools/wfc-editor/tests/vb6proj/fixtures`). `TC-ADR0014-vb6proj-built` builds vb6proj and
runs the program on its own. `TC-MP0010-cli-command-*` test `Command$`.
Corpus case 249 tests `Access Read`.

Slice 2 (2026-12-02):

| Command | Does |
| --- | --- |
| `extract <form> <Object.Property> <file>` | writes what the record holds: a picture's image file, a text, a list's items or ItemData's values one per line (CR LF), another record's bytes |
| `replace <form> <Object.Property> <file>` | sets the record from such a file; moves the later records and their offsets in the form file |
| `add <project.vbp> <file>` | adds a member after the members of its kind (`Module` and `Class` take the module's `VB_Name`); a `.res` becomes the project's resource file |
| `remove <project.vbp> <file>` | removes the member's line; the file itself stays |

`<form>` may be the form-like file or its binary companion; a control in an
array is named with its index (`Option1(1).Picture`). A member path that is
not absolute is taken relative to the project's folder. Edits refuse a
record whose layout is not known (`.dsx`) or that `check` finds damaged,
and an ItemData line that is not a number, before writing anything.

Round trips: extract then replace of every binary property of every
vb6games form (401 properties) leaves each `.frm` and `.frx` byte for byte the
same; so do the `.steps` tests below, and add then remove for `.vbp`.

Tests (slice 2): `tools/wfc-editor/tests/vb6proj/cases/<name>.steps` edit a copy of the
fixtures, run each command, and check with `same <file>` that a file is
byte for byte the fixture again.

Slice 3 (2026-12-02):

| Command | Does |
| --- | --- |
| `show <library>` | a `.tlb`, `.olb`, `.dll` or `.ocx`: its type library's name, description, GUID, version and locale, and its `Reference=` or `Object=` line |
| `add <project.vbp> <library>` | adds `Object=` (`.ocx`) or `Reference=` after the lines of its kind; refuses a GUID the project has already |
| `remove <project.vbp> <library or {GUID}>` | removes the line; keeps a control library whose controls a form-like member still has |
| `replace` on a property with no record | adds the record and the property's line |
| `clear <form> <Object.Property>` | takes the record out, moves the later ones back |

Round trips: on every vb6games form with a `.frx` (19 forms), adding a
`DragIcon` (or `MouseIcon`) to the form and clearing it gives the `.frm` and
`.frx` back byte for byte; clearing the first binary property leaves every
other property's contents the same and `show` reports no problem.

Tests (slice 3): `show-tlb`, `show-ocx`, `show-nolib` (fixture libraries
in the MSFT layout, alone and after a PE header), `library-edit` and
`property-edit` (`.steps`).

Forms front end (2026-12-02): `vb6projw.vbp`. A file and Show (or the
file on the command line) fill a read-only report and a list of what can be
edited; Extract, Replace and Clear act on a form's binary property, Add,
Remove and Check on a project. Test: `tools/wfc-editor/tests/vb6proj/cases/forms-program.ui`
drives the window through a wfc UI script on a copy of the fixtures
(extract and replace give `Form1.frx` back byte for byte; add then remove
gives `Sample.vbp` back).

Later (2026-12-02):

- `remove` also takes the member's line out of the `.vbw` beside the
  project, and says so when `Startup` still names the form it removed
  (vb6proj does not guess the new startup object). `check` reports a
  `Startup` that names no form of the project.
- `add` puts the first member of a kind where VB6 does: after the lines of
  the kinds before it (Type, references, controls, forms, modules,
  classes, ...), so removing a member and adding it again gives the same
  `.vbp` (`member-remove.steps`).
- The forms program shows a picture property's image under the list.

Later still (2026-12-03):

- `add` writes the new member's line in the `.vbw` beside the project, as
  VB6 writes a window never opened (`Form1 = 0, 0, 0, 0, C, 0, 0, 0, 0,
  C`; a module or class has the code window only), so adding a member and
  removing it gives the `.vbw` back byte for byte (`project-edit.steps`).
- `--json`, with any command: `show` and a file alone give a document
  built from the readers (a project's members, references and settings; a
  form's objects, binary properties and each companion's records; a
  `.res`'s resources with their strings; a library's identity), `check`
  gives `{"file", "problems": [...]}`, and an edit `{"changed": ...}` or
  `{"error": ...}`. Text is ASCII, other bytes as `\u` escapes (taken as
  Latin-1). Every fixture and every vb6games form, project, `.res` and
  `.vbw` gives a document Python's `json` module reads.
- The forms program opens files through the Common Dialog
  (`comdlg32.ocx`, WFC's `lib/wfc-comdlg32`): "..." beside File and
  beside With. A UI script answers it with `answer open <path>` or
  `answer open cancel`.
- SLTG type libraries, the older format (`stdole32.tlb`): the library
  block is found by its magic (CC 51) and read only when its strings and
  platform read sensibly; it gives the description, locale, version and
  GUID. Checked on both `stdole32.tlb` files of Windows
  (`{00020430-0000-0000-C000-000000000046}` 1.0, "OLE Automation"). `show`
  says which format a library is.

Last (2026-12-03):

- An SLTG library's name: the library block gives the name's offset in the
  name table; the table is found as Wine finds it (past the 0x40 bytes
  after the block, one entry per type, then the distance from the block to
  the table, which starts 0x218 bytes on). Both `stdole32.tlb` files give
  "stdole"; `Old.tlb` has a table and a name at a non-zero offset.
- References to other projects: `add <project.vbp> <other.vbp>` writes
  `Reference=*\A<path>`, the path relative to the project's folder with
  `..\` where needed (another drive keeps the full path), after the other
  references. It refuses the project itself, a project already referred
  to (by where it is, however the path is written) and a project that is
  not ActiveX (`Type=OleDll`, `OleExe` or `Control`), as VB6 does.
  `remove` takes it by its path; `show` lists it as `project`; `check`
  reports a referred project that is missing. The forms program lists it
  by its path. Test: `project-reference.steps`, and `forms-program.ui`.

## Coverage

| File | Read (`show`, `--json`) | Checked (`check`) | Edited |
| --- | --- | --- | --- |
| `.vbp` | members, references (libraries, controls, projects), settings | missing members, companions and referred projects; `Startup` | members, libraries, project references (`add`, `remove`) |
| `.vbg` | startup project, projects | - | - |
| `.vbw` | each window | - | a member's line, with `add` and `remove` |
| `.frm` `.ctl` `.pag` `.dob` `.dsr` | objects, binary properties, records | records past the end, overlapping or unowned | binary properties (`extract`, `replace`, add, `clear`) |
| `.frx` `.ctx` `.pgx` `.dox` | records: pictures, text, lists, ItemData, other bytes | as above | as above |
| `.dsx` | records as bytes | as above | refused (layout unknown) |
| `.res` | resources, bitmap and icon sizes, string tables | a file that stops early | - |
| `.tlb` `.olb` `.dll` `.ocx` | MSFT and SLTG: name, description, GUID, version, locale, the project line | - | added to and removed from a project |
| `.dca`, others | size and first bytes | - | - |

Both front ends (`vb6proj.vbp` console, `vb6projw.vbp` forms) call the same
readers and edits.

## Left

- `.dca` (designer cache) and the contents of `.dsx` records are shown as
  bytes only; their layouts are not documented.
- `.res` files are read, not edited (no command adds or replaces a
  resource).
- `.vbg` files are read, not edited (adding a project to a group).
- An SLTG library's types (only its identity is read), and the types of an
  MSFT library.
- A list record written by VB6 itself, to confirm the `List` layout.
- The wfc gaps vb6proj found are fixed: `Get` into an array in compiled
  code, an array argument copied on every call, `StrConv(...,
  vbFromUnicode)`, `Input$` in Binary mode, and wfc's `.frm` reader taking
  `$"Form1.frx":0000`; and those the forms program found:
  `vbMinimized` and `vbMaximized`, and a UI script's `get` reading an
  indexed property such as `list(7)`.

## References

- [ADR-0005](adr-0005-ui-platform.md): forms and the `.frx` reader
- [`tools/wfc-editor/vb6proj.md`](https://github.com/Thewafflication/wfc-editor/blob/master/vb6proj.md): usage
