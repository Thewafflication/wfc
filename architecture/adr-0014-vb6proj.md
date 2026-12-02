# ADR-0014: vb6proj, a Project-File Tool Written in VB6

**Content type:** Architecture decision record

**Status:** Accepted by the owner (2026-12-02); slice 1 (read-only, every
format) done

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

1. **Written in VB6, in `tools/vb6proj`.** `Vb6Files.bas` reads the formats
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

## Consequences

- wfc runs vb6proj interpreted. The compiler can't `Get` into an array yet
  (`lower.cpp`: "this variable cannot be read from a file here"), so wfc
  falls back to the interpreter by itself, and `wfc build` carries the
  project for the interpreter.
- vb6proj keeps the bytes of the file it reads in one module-level array
  (`ByteAt`, `WordAt`, `DWordAt`), never passing them as an argument. wfc
  copies an array argument on every call: 8 ms per call for a 34 KB
  `Byte` array in the 0.8.31 release.
- `wfc <project>` runs a project in the project's folder, so arguments
  given to `wfc tools/vb6proj/vb6proj.vbp -- ...` must be full paths. A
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

Tests: `tests/vb6proj/cases/<name>.args` run through wfc
(`TC-ADR0014-vb6proj-<name>`) against fixtures that cover every record kind
and a damaged form, project and resource file
(`tests/vb6proj/fixtures`). `TC-ADR0014-vb6proj-built` builds vb6proj and
runs the program on its own. `TC-MP0010-cli-command-*` test `Command$`.
Corpus case 249 tests `Access Read`.

## Left

- Editing (slice 2): extract a record to a file, replace a record and move
  the ones after it (rewriting the offsets in the text file), add and remove
  `.vbp` members and references, with byte-for-byte round trips of unchanged
  files.
- The forms front end.
- `.dca` (designer cache) and the contents of `.dsx` records are shown as
  bytes only; their layouts are not documented.
- `--json` output, if scripts need it.
- A list record written by VB6 itself, to confirm the `List` layout.
- wfc gaps vb6proj found: `Get` into an array in compiled code; an array
  argument copied on every call; `Input$` in Binary mode (error 54 where VB6
  reads); `StrConv(..., vbFromUnicode)`; and wfc's own `.frm` reader
  (`frm_parser.cpp`) does not take the `$"Form1.frx":0000` form, so a long
  caption kept in the `.frx` is not loaded.

## References

- [ADR-0005](adr-0005-ui-platform.md): forms and the `.frx` reader
- [`tools/vb6proj/README.md`](../tools/vb6proj/README.md): usage
