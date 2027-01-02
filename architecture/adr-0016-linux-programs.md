# ADR-0016: Native Linux Programs

**Content type:** Architecture decision record

**Status:** Accepted for the runtime, the compiler and console programs (the
owner asked for native Linux executables, 2026-12-31) and for windows drawn
by WFC itself (the owner chose it over GTK and Qt, 2026-12-31)

**Date:** 2026-12-31

## Context

The owner asked that WFC compile VB6 projects "to native linux executables,
not just a windows executable from linux", perhaps as an AppImage. Until now
WFC on Linux was a Winelib build: a Linux shared object linked against Wine's
Windows libraries, which needs an installed Wine to start and draws its
windows through it.

A program made by `wfc build` is a copy of the runtime of its architecture
with the compiled program appended (ADR-0008, decision 5). No linker is
involved, so a Linux program needs a Linux runtime, not a new object format.

What was found in the code and measured on 2026-12-31:

- Only `src/ui/win32_host.cpp`, the COM client, the ActiveX parts, `Declare`,
  printing and the debugger of machine code are Windows code, and they were
  already conditional. The interpreter, the compiler, the form model, the
  headless host and the text host are standard C++.
- The x64 back end emits the Windows x64 calling convention. A System V
  runtime passes arguments in other registers and has no shadow space.
- The ARM64 back end emits AAPCS64, which Windows and Linux share for the
  functions the entry table has (no variadic ones). It leaves `x18` alone.
- Generated code reaches the system only through the entry table: no import,
  no thread-local access, no exception that passes through it.

## Decision Drivers

- "Native": it runs without Wine, on a machine that has never seen Wine.
- One compiler and one set of generated code: no second behavior to test.
- Building for Linux from Windows, and from Linux, without a toolchain on the
  user's machine (ADR-0007).
- What cannot work is refused or reported, never silently ignored.
- Builds for Windows do not change.

## Considered Options

**A. An ELF program: a Linux build of the runtime, no Wine.**

**B. Today's Winelib program with Wine inside an AppImage.**

| | A: ELF | B: Winelib and Wine |
| --- | --- | --- |
| Needs on the machine | glibc | nothing but the AppImage |
| Size of a small program | that of `wfc`: 11 MB on x64 | that and a Wine |
| Console and text programs | yes | yes, slower to start |
| Forms | needs a Linux `UiHost` | the Win32 host, as it is |
| `Declare` to Windows DLLs | no | the ones Wine has |
| COM, OCX files | no | only 64-bit ones made for WFC's ABI |
| Is it native | yes | no: a Windows environment in a file |

## Decision

Take option A. Option B may be offered later as a bridge for programs that
need the Win32 API; it would be labelled as containing Wine.

1. **The runtime** is `wfc` built by GCC or Clang with the ordinary CMake
   files and no toolchain file. `libstdc++` and `libgcc` are linked
   statically; glibc is the only thing a console program needs.
2. **The image is the same on every system.** On x64 Linux the services keep
   their System V functions, and the entry table points at a small `ms_abi`
   entry for each, which the compiler generates from the function's type
   (`src/compiler/native_call.hpp`). The runtime calls generated functions
   through `ms_abi` pointers. On ARM64, and on Windows, nothing is in between.
   The image is mapped with `mmap` and `mprotect`; there is no unwind
   registration, since no exception crosses generated code (the debugger makes
   its own, ADR-0013).
3. **A target is a system and an architecture.** `--target linux-x64` and
   `--target linux-arm64`, and `WfcTarget=linux-x64` in a project, beside
   `x86`, `x64` and `arm64`, which stay Windows. `host` is the system and
   architecture of the running wfc. The runtime of a target lies in a folder
   of its name (`linux-x64/wfc`), found the way the others are; its ELF header
   says the architecture, and a marker in the file its WFC version.
4. **File names** in a program are VB6's: a backslash separates folders, and
   case does not matter. On Linux the runtime turns `\` into `/` and, when no
   file has exactly the given name, takes the one that differs in case only.
   `App.Path` and `CurDir` return Linux paths.
5. **What Linux does not have** is reported: `wfc build` refuses a project
   with an ActiveX control WFC has no implementation of, and an ActiveX DLL
   project; it warns of each `Declare` to a DLL whose routine WFC does not
   provide itself, and the call raises error 53 (File not found), as in VB6.
   `CreateObject` of a class WFC does not have raises error 429.
6. **Text programs** use a terminal implementation of the text screen's
   console (`brun71::Console`) with ANSI sequences and `poll`, no curses.
7. **Windowed programs** need a `UiHost` for Linux: a separate decision with
   its own section below.
8. **An AppImage** is an optional wrapping of the ELF program (`--appimage`).
   WFC writes its SquashFS picture itself, stored and not compressed, so that
   Windows needs no tool for it. Only the AppImage runtime comes from outside:
   the official release pinned in `src/appimage.cpp`, which the user puts
   beside the Linux `wfc`. A console program gains little from an AppImage: it
   is one file already.

## Windowed programs

Status: accepted. The owner chose "WFC draws them" on 2026-12-31. The host is
`src/drawn`; `wfc build` refuses a form with a control it does not draw yet.

`UiHost` (ADR-0005) asks for more than a widget set gives. Controls lie at
exact twip positions, also on top of each other. A program draws on forms and
picture boxes at any time and reads single pixels back. Frames, focus
rectangles, `TabIndex`, access keys, cancelled keys and the order of events
are VB6's. There are modal forms, MDI forms, control arrays with hundreds of
members, and snapshots of common controls that the host only paints.

| | GTK | Qt | SDL | Drawn by WFC on X11 |
| --- | --- | --- | --- | --- |
| Controls | its own look and least sizes | its own look, styles | none | WFC draws them |
| Exact VB6 layout | works against it | possible with own styles | yes | yes |
| License | LGPL | LGPL, GPL or commercial | zlib | WFC's own |
| Carried in an AppImage | the toolkit and its data | the toolkit and plugins | one library | nothing |
| Wayland | yes | yes | yes | through XWayland |
| Look of the desktop, input methods, screen readers | yes | yes | partly | must be written |

**Decision: WFC draws the controls itself** on a picture in memory, in
the look of the classic Windows controls, and a thin layer shows the picture.
That layer is X11, loaded with `dlopen` when a program shows its first form:
a console program never needs it, the build needs no headers, and x64 and
ARM64 are the same code. Every common desktop runs X11 programs, those with
Wayland through XWayland. SDL or Wayland itself can take the layer's place
later, since nothing else knows about it. The painting is the same without a
display, so tests can compare pictures.

What it costs: the text box, menus, message boxes and file dialogs have to be
written, as the text-mode host (ADR-0012) did for its own; input methods and
screen readers come late or not at all; programs look like Windows 95 to 2000
and not like the user's desktop. GTK or Qt would be the choice if the look of
the desktop mattered more than the layout of the form.

The host has the intrinsic controls, the common controls except Animation, MDI
forms, menus, message and input boxes, the file, color and font dialogs,
pictures (BMP, GIF, JPEG, icons), the drawing methods and drags inside a
program. It reads TrueType fonts itself. It does not yet have printing,
Animation, renaming an item of a tree or list by typing, metafiles, or drags to
and from other programs. The common controls keep no state in the host: after
each action of the user the model sends its snapshot again
(`UiHost::echoes_common`), which the controls of Windows do not need.

## Consequences

- The corpus of the interpreter and the native comparison tests run on Linux,
  as they do on Windows; the list of skipped cases, with reasons, is part of
  the build.
- `long` has 64 bits on Linux x64 and ARM64. Code that stores a VB `Long` in a
  C++ `long` must not rely on it wrapping or on its size.
- Memory that is writable and executable is needed, as on Windows. A system
  whose policy forbids it (some hardened SELinux setups) cannot run compiled
  programs; the runtime says so.
- Both debuggers work on Linux: that of the interpreter and that of machine
  code (`wfc debug --native`; ADR-0013, native step 8).

## References

- [ADR-0005: UI platform abstraction](adr-0005-ui-platform.md)
- [ADR-0007: packaging](adr-0007-native-packaging-and-vbrun.md)
- [ADR-0008: native compilation pipeline](adr-0008-native-compilation-pipeline.md)
- [ADR-0012: text-mode forms](adr-0012-text-mode-forms.md)
