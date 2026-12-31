# REQ-0335 — Native Linux programs

**Content type:** Project requirement

**Status:** Partially implemented (no windows, no Winsock control)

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
- **AppImage.** `--appimage`, with a Linux target, writes one file: the AppImage
  runtime and a SquashFS picture with the program, a desktop entry (`Title=` of
  the project; in a terminal for a text program) and the project's icon as a
  PNG file. WFC writes the picture itself, also on Windows. The runtime is the
  file `appimage-runtime` beside the target's `wfc`; when it is missing, wfc
  names its official address and SHA-256 and downloads nothing. Another file
  than the tested one gives a warning.
- **Refused by `wfc build`, exit status 3:** forms in windows, ActiveX DLLs,
  ActiveX controls WFC has none of its own for, the Winsock control,
  `--link dynamic` and `--pdb`.
- **Warned of by `wfc build`:** each `Declare` WFC has no routine for and each
  `CreateObject` of a class it has not (error 429).
- **At run time** `--gui` and `wfc debug --native` end with the reason.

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
- `TC-ADR0016-terminal-codec` (every system): sequences and keys.
- `TC-ADR0016-debugger-*`, `TC-ADR0016-dap-*`: the debugger.

## Trace

[ADR-0016](../../architecture/adr-0016-linux-programs.md)
