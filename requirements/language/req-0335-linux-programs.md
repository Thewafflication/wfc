# REQ-0335 — Native Linux programs

**Content type:** Project requirement

**Status:** Partially implemented (no printing, Animation control or Winsock
control)

## Statement

- **Build.** wfc builds and runs on Linux x64 and ARM64 with GCC and CMake,
  without Wine. The program needs glibc only.
- **Target.** `wfc build <project> -o app --target linux-x64|linux-arm64`, or
  `WfcTarget=` in the project, makes an ELF program from Linux and from
  Windows. On Linux it is the default. The program is a copy of that target's
  `wfc` with the project and its machine code (or, with `--interpret`, its
  sources) appended; it runs without wfc or the sources.
- **Language.** The interpreter and the compiled code give the results they
  give on Windows, text comparison and `Format` included.
- **Files.** `\` separates folders as `/` does, and a name that does not exist
  as written stands for the one that differs in case only: in `Open`, `Dir`,
  `Kill`, `Name`, `FileCopy`, `MkDir`, `RmDir`, `ChDir`, `GetAttr`, `FileLen`,
  `LoadPicture`, the file system object, INI files, and in the names a project
  gives its files. `App.Path` and `CurDir` are Linux paths. A drive letter is
  no folder: error 76. `Environ` gives `TEMP`, `TMP`, `USERNAME`,
  `USERPROFILE`, `APPDATA`, `LOCALAPPDATA` and `COMPUTERNAME` from what Linux
  has for them.
- **`Declare`.** WFC has the memory, text, time and rectangle routines of
  kernel32, user32 and winmm itself (`src/interpreter/system_routines.cpp`),
  beside those it emulates everywhere. Any other raises error 53.
- **Terminal.** Text programs and forms with `WfcTextUI=1` use the terminal's
  other screen, its colors, keys and mouse. The terminal is given back at the
  end and when SIGINT, SIGTERM, SIGHUP or SIGQUIT ends the program.
- **Windows.** Forms are windows of the X server (`DISPLAY`; on Wayland through
  XWayland), with controls, menus and dialogs WFC draws itself in the classic
  look. `libX11.so.6` is loaded with the first form; a program without forms
  does not need it. Text uses the TrueType fonts installed, with a near one
  for a Windows font that is not there.
- **AppImage.** `--appimage`, with a Linux target, writes one file: the AppImage
  runtime and a SquashFS picture with the program, a desktop entry (`Title=` of
  the project; in a terminal for a text program) and the project's icon as a
  PNG file. WFC writes the picture itself, also on Windows. The runtime is the
  file `appimage-runtime` beside the target's `wfc`; when it is missing, wfc
  names its official address and SHA-256 and downloads nothing. Another file
  than the tested one gives a warning.
- **Refused by `wfc build`, exit status 3:** forms with a control WFC does not
  draw yet (it is named with file and line; the OLE container and Animation
  are such), ActiveX DLLs, ActiveX controls WFC has none of its own for, the
  Winsock control, `--link dynamic` and `--pdb`.
- **Warned of by `wfc build`:** each `Declare` WFC has no routine for and each
  `CreateObject` of a class it has not (error 429).
- **At run time** forms without a display end with the reason.
- **Debugger.** `wfc debug`, in the terminal, as a DAP server and with
  `--listen`, debugs interpreted and compiled (`--native`) programs on x64 and
  ARM64 as on Windows.

## Verification

`tests/linux`, run by CTest on a Linux build and by the job "Linux (no Wine)":

- `TC-ADR0016-corpus-*`: the corpus; `TC-ADR0016-native-*`: compiled against
  interpreted. `tests/linux/skipped.txt` names the cases Linux cannot pass,
  each with its reason.
- `TC-ADR0016-build`: programs made and run elsewhere, warnings and refusals.
- `TC-ADR0016-appimage` (every system): checksum, icon, desktop entry, picture.
  `TC-ADR0016-build` has `unsquashfs` read an AppImage and runs its program; CI
  runs one with the official runtime as well.
- `TC-ADR0016-terminal-form`: a form on a pseudo-terminal, its keys and mouse,
  and the terminal after a normal end, SIGTERM and Ctrl+C.
- `TC-ADR0016-drawn-host`: the window host on a display in memory: mouse, keys,
  text, lists, menus, dialogs, pictures, drags, the common controls, calendars
  and MDI forms.
- `TC-ADR0016-window`: a form, and an MDI form with common controls, on an X
  server, interpreted and as programs; CI uses Xvfb.
- `TC-ADR0017-remote-*` debug programs on Linux through `wfc debug --listen`,
  interpreted and compiled.
- CI builds `tests/linux/cross` on Windows with the release's wfc for x64 and
  ARM64, compiled and interpreted, and runs the programs on Linux
  ("Linux programs made on Windows"). `TC-MP0010-install` finds the Linux
  runtime installed.
- `TC-ADR0016-terminal-codec` (every system): sequences and keys.
- `TC-ADR0016-debugger-*`, `TC-ADR0016-dap-*`: the debugger; `*-native` with
  compiled programs.

## Trace

[ADR-0016](../../architecture/adr-0016-linux-programs.md)
