# WFC — Waughtal Foundation Classes

WFC runs and compiles Visual Basic 6 programs without Visual Basic. It is a
C++ reimplementation of the VB6 ecosystem: the VB and VBA language and
libraries, the `MSVBVM60` runtime, forms and their controls, and the Microsoft
control libraries that VB6 projects use.

- `wfc project.vbp` runs a project, compiled to machine code.
- `wfc build project.vbp -o app.exe` writes a program that needs nothing
  installed.
- `wfc debug project.vbp`, WFC Editor and the VS Code extension debug it.

It targets Windows x86, x64 and ARM64, and uses WCRT and WSP as its runtime
and engineering-process foundations.

## See It Run

Seven real VB6 games being played in WFC. Their source is in the
[`vb6games`](https://github.com/Thewafflication/vb6games) corpus, with the
author and license of each:

<table>
  <tr>
    <td align="center" colspan="2">
      <img src="evidence/screenshots/play-captureking-game.gif" width="640"
        alt="Capture King, a whole game of chess"><br>
      <b>Capture King</b>: chess, a whole local game with chat
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="evidence/screenshots/play-clix.gif" width="400"
        alt="Clix being played"><br>
      <b>Clix</b>: groups of balls marked and removed
    </td>
    <td align="center">
      <img src="evidence/screenshots/play-connect4.gif" width="400"
        alt="Connect 4 being played"><br>
      <b>Connect 4</b>: with Undo and Redo
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="evidence/screenshots/play-executioner.gif" width="400"
        alt="Executioner being played"><br>
      <b>Executioner</b>: hangman, from 1999
    </td>
    <td align="center">
      <img src="evidence/screenshots/play-pipes.gif" width="400"
        alt="Pipes being played"><br>
      <b>Pipes</b>: a pipe laid from the inlet
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="evidence/screenshots/play-restaum.gif" width="300"
        alt="Resta Um being solved"><br>
      <b>Resta Um</b>: the 31-move solution of peg solitaire
    </td>
    <td align="center">
      <img src="evidence/screenshots/play-sumboku.gif" width="300"
        alt="SuMBOku solving an example"><br>
      <b>SuMBOku</b>: sudoku, solved step by step
    </td>
  </tr>
</table>

The recordings come from scripted play sessions: `scripts/New-PlayGif.ps1` runs
one in a native window and takes a frame after each move. The test suite plays
the games too, two copies of Capture King against each other over real
sockets among them.

**WFC Editor** ([`tools/wfc-editor`](https://github.com/Thewafflication/wfc-editor))
is itself a VB6 project built by WFC. It shows a project as a tree, edits its
source and the layout of its forms in tabs, with a toolbox and a list of all
properties, and runs, builds and debugs it
([guide](https://github.com/Thewafflication/wfc-editor/blob/master/WFC-Editor.md)).
Files, panels and toolbar dock wherever the mouse puts them. The docking comes
from [`tools/wfc-ui`](https://github.com/Thewafflication/wfc-ui), which any VB6
project can use. Design view shows a form in the window it has when it runs,
drawn by Windows:

![WFC Editor with a form in Design view](https://raw.githubusercontent.com/Thewafflication/wfc-editor/master/images/wfc-editor-design.png)

It debugs with breakpoints, stepping and a watch list, and opens the installed
shells in tabs:

![WFC Editor at a breakpoint](https://raw.githubusercontent.com/Thewafflication/wfc-editor/master/images/wfc-editor-debug.png)

It colors the source and lists what [`tools/wfc-lint`](https://github.com/Thewafflication/wfc-lint)
finds in it. The linter is also a program of its own, `vb6lint`, and the VS
Code extension shows its findings too:

![Source in colors, with the Problems panel](https://raw.githubusercontent.com/Thewafflication/wfc-editor/master/images/wfc-editor-problems.png)

Dialogs change project files, the pictures and lists in `.frx` files, and `.res`
files, and add control libraries (`.ocx`) to the project and the toolbox. With
Git on the PC there is a panel for it, built on
[`tools/wfc-git`](https://github.com/Thewafflication/wfc-git), a VB6 class that is
also an ActiveX DLL for other programs:

![WFC Editor with the Source Control panel](https://raw.githubusercontent.com/Thewafflication/wfc-editor/master/images/wfc-editor-git.png)

**Windows Common Controls**, from `lib/wfc-mscomctl`
([project](https://github.com/Thewafflication/wfc-mscomctl/tree/master/examples/common-controls)):

![MSComctlLib controls in a native window](evidence/screenshots/gui-comctl-closing.png)

**Intrinsic controls**, with a menu bar and a picture box drawn by `Line`,
`Circle` and `Print` ([`tests/gui/gui-showcase.vbp`](tests/gui/gui-showcase.vbp)),
and an **MDI** parent with a child form:

![The form showcase driven by a script](evidence/screenshots/play-showcase.gif)

![An MDI parent and child form](evidence/screenshots/gui-mdi-closing.png)

## Current Progress

Milestones MP-0001 through MP-0009 are closed: the VB/VBA language and its
libraries, classes and COM Automation, forms and intrinsic controls, ActiveX
hosting and component authoring, the common controls, packaged programs, real
VB6 projects, and native code for x86, x64 and ARM64. MP-0010, the
compatibility closure candidate (`0.10.0`), is active. WFC is not yet a
complete replacement for VB6; the
[1.0 compatibility profile](planning/compatibility-profile-1.0.md) says what
that will mean and what is left out.

## Planning

The [roadmap to 1.0.0](planning/roadmap-1.0.md) divides delivery into
evidence-gated milestones. The [planning index](planning/README.md) lists them
with their plans, work logs and closeout records; the active one is
[MP-0010](planning/MP-0010-compatibility-closure.md).
The [VB6 discovery baseline](planning/reference-environment.md) records the
installed reference components and inspection tools.

The [project requirements index](requirements/README.md) contains the proposed
compatibility contracts produced by discovery.

The [architecture overview](architecture/README.md) defines the component and
dependency boundaries for the implementation.

The [Visual Basic class requirements](requirements/vb/README.md) identify the
form hosts, intrinsic controls, run-time service classes, and behavioral
contracts exposed by VB6.

The [VBA requirements](requirements/vba/README.md) inventory the standard
library classes, function modules, enumerations, and constants.

The [standard OLE requirements](requirements/stdole/README.md) capture the
font, picture, persistence-function, and constant contracts used by VB6 forms.

The [VB6 runtime requirements](lib/wfc-vbrun/requirements/README.md) capture the native
runtime binary, export layout, compiler helpers, and language services.

## Install and Use

`wpm install wfc` runs the install script (`scripts/Install-Wfc.ps1`, also in
the package as `Install-Wfc.ps1`). Run as an administrator it installs for every
user into `Program Files\WFC`; run without administrator rights it installs for
the current user into `%LOCALAPPDATA%\Programs\WFC`. An installation of WFC
0.8.23 or earlier (below `C:\wfc`) is removed first. Either way it:

- puts `bin` on the PATH and sets `WFC_HOME`;
- keeps each library in its own versioned folder,
  `lib\<name>\<version>\<arch>`, so versions sit side by side;
- adds the Start menu entry "WFC Editor", and a Start menu entry and a Windows
  Terminal profile "WFC Command Prompt": a console with `wfc` on the PATH
  (`bin\wfc-prompt.cmd`);
- opens the Visual Basic file types in WFC Editor and gives them icons. A type
  that another program has (Visual Basic itself, for example) stays with it:
  the editor is then in its "Open with" menu, and Settings > Apps > Default
  apps > WFC Editor hands the types over;
- puts the VS Code extension in the install folder. Add it to VS Code with
  `code --install-extension "<install folder>\wfc-vscode.vsix"`;
- adds an Apps & features entry; `Install-Wfc.ps1 -Uninstall` (or `wpm remove
  wfc`) takes it all away.
- registers the libraries with Windows (`regsvr32`): `HKLM` for a machine
  install, `HKCU` for a user install. The registration records the version and
  the path under `Software\WFC\Libraries\<name>` and gives every control a
  ProgID and class id of WFC's own (`WFC.MSComctlLib.ListView`). Add
  `-RegisterMicrosoftIds` to serve the Microsoft ProgIDs and class ids
  (`MSComctlLib.ListView.2`) as well; the entries that were there are kept and
  come back with the uninstall. `-NoRegister` skips all of it.

Each library is versioned for the Microsoft component it replaces and stays
`0.x` until it matches it:

| Package | Version | Replaces | Contents |
| --- | --- | --- | --- |
| [`wfc-vbrun`](lib/wfc-vbrun) | 0.8.0 | `msvbvm60.dll` | the VB6 runtime: all 635 named exports |
| [`wfc-mscomctl`](lib/wfc-mscomctl) | 0.6.11 | `mscomctl.ocx` | TabStrip, Toolbar, StatusBar, ProgressBar, TreeView, ListView, ImageList, Slider, ImageCombo |
| [`wfc-mscomctl2`](lib/wfc-mscomctl2) | 0.6.7 | `mscomct2.ocx` | Animation, UpDown, MonthView, DTPicker, FlatScrollBar |
| [`wfc-comdlg32`](lib/wfc-comdlg32) | 0.6.11 | `comdlg32.ocx` | CommonDialog |
| [`wfc-mswinsck`](lib/wfc-mswinsck) | 0.6.8 | `mswinsck.ocx` | Winsock, for programs and for COM clients without a form |
| [`wfc-adodb`](lib/wfc-adodb) | 0.4.5 | `msado15.dll` | ADODB over SQLite or ODBC |
| [`wfc-gauge32`](lib/wfc-gauge32) | 1.0.0 | `gauge32.ocx` | the MicroHelp Gauge control |
| [`wfc-brun71`](lib/wfc-brun71) | 0.7.1 | `BRUN71.EXE` | the BASIC PDS 7.1 text screen (part of WFC, no package of its own) |

Installing a library package copies the DLL to
`lib\<name>\<version>\<arch>` of the installation and registers it, so a
dynamically linked program gets the update without a new wfc
(`scripts/Install-WfcLibrary.ps1`). `wfc libs` lists the libraries and
versions in use.

The command line:

```text
wfc <project.vbp>                  run a project (compiled to machine code)
wfc check <project.vbp>            compile only, report the first error
wfc build <project.vbp> -o app.exe [--gui] [--link static|dynamic] [--bundle] [--pdb]
wfc debug <project.vbp>            debug a project in the interpreter
wfc debug --listen <port>          let another machine debug programs here
wfc debug --connect <host:port> <project.vbp>   debug on another machine
wfc libs                           the libraries and their versions
wfc env                            where wfc is installed and what it finds
wfc completion powershell          tab completion (| Out-String | Invoke-Expression)
wfc help [command]
```

Arguments after `--` go to the program: `wfc tool.vbp -- a "b c"` runs
it with `Command$` = `a "b c"`; a built program gets its own command
line. `tools/wfc-editor` is such a tool, written in VB6: it shows what the
files of a VB6 project hold (`.vbp`, `.frm` with `.frx`, `.res` and the
rest) and checks a project's binary records (ADR-0014).

A program can also be debugged on another machine, whatever its processor or
system ([ADR-0017](architecture/adr-0017-remote-debugging.md)). `wfc debug
--listen 4711` there accepts connections from that machine only; an SSH tunnel
brings this one, and encrypts the connection:

```text
ssh -N -L 4711:127.0.0.1:4711 user@other-machine
wfc debug --connect 127.0.0.1:4711 Project1.vbp
```

The project's files are sent (`--send data` adds files the program reads), and
breakpoints name the files here. Listening on another address, such as
`--listen 0.0.0.0:4711`, needs a token (`--token-file`) and is not encrypted:
use it only in a network you trust, since a client can run any program. Linux
machines need only `wfc-remote` from the Linux package, which takes the options
of `wfc debug --connect`. It needs no Wine and runs on Debian 10, Ubuntu 20.04,
RHEL 8 and newer; elsewhere, build it: `cmake -S src/remote -B out/remote &&
cmake --build out/remote`. A program can also run on Linux, with the Linux
`wfc`, in the interpreter or (`--native`) as machine code.

`vb6lint` (`tools/wfc-lint`) checks VB6 source without compiling it: `vb6lint
Project1.vbp` prints the unused variables, unreachable code and other mistakes
it finds, and `--json` gives them to other tools.

The [VS Code extension](tools/vscode-wfc/README.md) debugs VB6 programs, shows
what `vb6lint` finds and edits form layouts. `wfc build --pdb` writes a PDB for Visual Studio, WinDbg
and cdb.

A mistake in an option names it and suggests the nearest one (`unknown option
'--natve' (did you mean '--native'?)`); a missing file says so; the exit codes
are 0 done, 1 the program failed, 2 usage error, 3 compile error.

**Windows 2000 and later.** `wfc build <project.vbp> -o app.exe --target
win2000` writes a console program of x86 machine code that runs on Windows
2000 and later: it is a copy of `wfcw2k.exe`, a small runtime written in C
(`src/win2000/wfcw2k.c`, built with TinyCC against
[WCRT](https://github.com/Thewafflication/wcrt) and WCRT's startup object),
followed by the compiled program. It needs no C++ runtime and imports only
`KERNEL32` functions that Windows 2000 has. The program may use Print, strings,
arrays, numbers, math and error handling; one that uses Variants, classes,
forms, files or other library statements is refused at build time with the
name of the missing feature. `wfcw2k.exe` is built when TinyCC is installed
(`-DWFC_BUILD_WIN2000=OFF` turns it off).

Windows 2000 support is deferred: wfc builds with the current MSVC and
`wfc build` takes the full runtime by default. With `WFC_TARGET=win2000` set,
`wfc build` writes a program on `wfcw2k.exe` whenever the program can run on
it, and otherwise falls back to the full runtime with a note that names the
missing feature. `--target win2000` insists (an error instead of the
fallback) and `--target host` always takes the full runtime.

**Static or dynamic libraries.** `wfc build` links the runtime statically by
default: the program is one file holding the whole runtime. `--link dynamic`
writes a small launcher (`wfcl.exe`) that loads `wfcrt.dll` when it starts,
from beside the program (`--bundle` copies it there), from `%WFC_HOME%`, or
from the installation; it refuses a runtime of another major.minor version
and says which file it found. The same holds for the libraries: the control
libraries are linked statically unless CMake is configured with
`-DWFC_OCX_SHARED=ON`, which builds `mscomctl.ocx`, `mscomct2.ocx`,
`comdlg32.ocx` and `mswinsck.ocx`; `wfc-vbrun` is built both as
`msvbvm60.dll` and as the static library `wfcvbrun_static.lib`. The game
packages carry every game both ways (`<game>-x64.exe`, `<game>-x64-dynamic.exe`).

**ActiveX DLLs.** A project with `Type=OleDll` builds as a COM DLL, as in
Visual Basic 6, that any COM client (VB6, VBA, C++, C#, scripts, WFC programs)
can use:

```
wfc build Shop.vbp -o Shop.dll
regsvr32 Shop.dll                   for every user (needs administrator rights)
regsvr32 /n /i:user Shop.dll        for this user only; /u removes either
```

After that `CreateObject("Shop.Cart")` makes an object, and the DLL itself is
the type library to reference for early binding and events. The host must have
the DLL's architecture, so a DLL for VB6 itself needs `--target x86`.
`--manifest` writes `Shop.assembly.manifest` too, for use without
registration. `--link dynamic` makes a small DLL that loads `wfcrt.dll`
(`--bundle` copies it beside the DLL). Class ids stay the same from build to
build, and `CompatibleMode=2` with `CompatibleEXE32=` in the `.vbp` keeps those
of an earlier DLL, also one made by VB6, or says which member broke the
compatibility. The `Public Type`s of public classes are records of the type
library and work in members, arrays, events and Variants. Not supported, and
refused with the reason: `End`. Forms must be shown modally, and all objects of
a DLL live in one thread. See
[REQ-0323](requirements/language/req-0323-activex-dll.md).

**ActiveX controls.** A project with `Type=Control` builds as an `.ocx`
(`wfc build Gadgets.vbp -o Gadgets.ocx`), registered and used like an ActiveX
DLL. Its public UserControls work in the containers of other programs and on
forms (`Controls.Add("Gadgets.Meter", "ctlMeter")`): properties kept in a
property bag or a stream, events, focus, timers and ambient properties.
Property pages, and fonts or pictures as saved properties, are not supported.
See [REQ-0328](requirements/language/req-0328-activex-control.md).

**Cross-compiling.** `wfc build <project.vbp> -o app.exe --target
x86|x64|arm64` writes a program for that architecture, whichever one wfc runs
on (an x64 wfc writes x86 and ARM64 programs; an x86 or ARM64 wfc writes x64
ones). `WfcTarget=arm64` in the `.vbp` does the same without the option;
`--target` wins, and `--target host` means the architecture of this wfc. The
machine code comes from that architecture's back end, and the program is a
copy of that architecture's `wfc.exe` (static) or `wfcl.exe` with its
`wfcrt.dll` (dynamic; `--bundle` copies its `wfcrt.dll` and control libraries
of that architecture beside it). wfc looks for them in `--runtime <dir>` (the
folder itself or `<dir>\<arch>`, as a release package lays them out), in
`<arch>` beside the running wfc, in `bin\<arch>` of the installation
(`Install-Wfc.ps1` installs the other architectures of a package there) and in
`lib\wfcrt\<version>\<arch>`. They must be of the target's machine and of
this wfc's version (the image format and the runtime entry table belong to the
version); wfc says which file is wrong otherwise. `wfc env` lists what it finds
for each architecture, and `wfc check --target <arch>` compiles with that
back end without building. `wfc run` compiles for this wfc only.

**Linux programs.** `--target linux-x64` and `--target linux-arm64` make native
Linux programs (ELF files that need no Wine), from Windows and from Linux; a
wfc that runs on Linux makes them by default:

```sh
cmake -S . -B out/linux -DCMAKE_BUILD_TYPE=Release   # GCC, no Wine
cmake --build out/linux --target wfc --parallel
out/linux/wfc build hello.vbp -o hello && ./hello
```

The release packages carry that `wfc` for both, and the installation has it in
`bin\linux-x64` and `bin\linux-arm64`, so wfc on Windows makes Linux programs
too. One built by hand goes into a folder of that name below one of the folders
named above. The language, files, `Collection`, the
file system object, regular expressions, ADODB over SQLite and text-mode forms
(`WfcTextUI=1`, in a terminal) work. So do forms in windows: WFC draws the
intrinsic and the common controls, MDI forms, menus and dialogs itself and
needs only an X server or XWayland (`libX11`) and a TrueType font. Printing, the
Animation, OLE and Winsock controls, ActiveX and COM do not work yet or cannot:
`wfc build` refuses the controls and warns of calls that will fail. A `\` in a
file name and names in another case are understood. See
[REQ-0335](requirements/language/req-0335-linux-programs.md) and
[ADR-0016](architecture/adr-0016-linux-programs.md). The Winelib build, a
Windows program under Wine, is a separate thing and stays.

`--appimage` wraps such a program in an AppImage, one file with its icon and
desktop entry. It needs the official AppImage runtime as `appimage-runtime`
beside the Linux `wfc`; without it, wfc names its address and SHA-256 and
downloads nothing.

The libraries are submodules below `lib/`, each with its own sources,
`VERSION` and version resource. WFC Editor (`tools/wfc-editor`), its UI
library (`tools/wfc-ui`), the linter (`tools/wfc-lint`) and the Git library
(`tools/wfc-git`) are submodules too.

**Text-mode programs.** `lib/wfc-brun71` is a BASIC PDS 7.1 runtime (`BRUN71`): the
text screen of `SCREEN 0`, `INKEY$` and a Windows console host. wfc runs PDS
and QuickBASIC programs on it, interpreted and as native code: `CLS`,
`LOCATE`, `COLOR`, `WIDTH`, `VIEW PRINT`, `INPUT`, `LINE INPUT`, `INKEY$`,
`INPUT$`, `CSRLIN` and `POS` in a standard module start the text screen,
shown live in the console (or printed as text at the end when the output is
redirected; keys then come from the standard input). `PRINT USING` formats
numbers and strings as PDS does; `SOUND`, `PLAY`, `BEEP`, `SLEEP` and the
soft keys (`KEY n`, `KEY ON`), key trapping (`ON KEY(n) GOSUB`), `WRITE`
and `SCREEN(row, col)` work too, and an error no handler takes ends the
program with BRUN71's message. See
`architecture/adr-0011-pds-text-programs.md`.

A VB6 project with `WfcTextUI=1` in its `.vbp` (or run with `wfc --text-ui`)
shows its forms on the same text screen: forms, labels, buttons, check and
option boxes, frames, text, list and combo boxes, scroll bars, timers, menus,
`MsgBox`, `InputBox` and the mouse, driven by the unchanged VB6 form model;
`wfc build` makes it a console program. See
`architecture/adr-0012-text-mode-forms.md`.

## Build the Current Development Slice

Prerequisites are Visual Studio 2022 (Visual Studio 2026 for the ARM64
preset, whose generator is `Visual Studio 18 2026`) with the Desktop
development with C++ workload and CMake 3.28 or newer (4.2 or newer for the
ARM64 preset). Initialize the controlled dependencies after
cloning:

```powershell
git submodule update --init --recursive
```

Configure, build, and test the native x64 debug slice:

```powershell
cmake --preset windows-x64-debug
cmake --build --preset windows-x64-debug
ctest --preset windows-x64-debug
```

Before committing, install the commit gate, which runs lint, the build
and the tests of the changed modules on every commit (see [commit checks](planning/commit-checks.md)
for tool versions and the canonical `scripts/Invoke-*.ps1` commands; pushing a
release tag runs the full suite):

```powershell
python -m pip install --user --requirement requirements-dev.txt
Install-Module PSScriptAnalyzer -RequiredVersion 1.25.0 -Scope CurrentUser
pre-commit install
```

Equivalent `windows-x86-debug` and `windows-arm64-debug` presets are provided.
ARM64 execution evidence must be collected on a native or approved emulated
ARM64 runner; a successful cross-build alone is not an execution result.

## Run and Test a Form Project

A project with forms lists them in its `.vbp` (`Form=Form1.frm`) and names the
startup form (`Startup="Form1"`). The sources for the examples below are in
[`tests/corpus`](tests/corpus) (`151-form-basic.*` and the other `15x`/`16x`
form cases) and [`tests/gui`](tests/gui).

**Headless run (the default, used by the automated tests).** Add a
`WfcUiScript=` line to the `.vbp` naming an input script, then run the
project. The script plays the part of the user; when it ends, the remaining
forms are closed.

```powershell
# 151-form-basic.vbp contains: Form=151-form-basic.frm, Startup="Form1",
# WfcUiScript=151-form-basic.ui
out/build/windows-x64-debug/Debug/wfc.exe tests/corpus/151-form-basic.vbp
```

An input script has one command per line (`'` or `#` starts a comment):

| Command | Effect |
| --- | --- |
| `click Form1.Command1`, `click Command1`, `click Option1(1)` | click a control or menu item (a bare name searches the loaded forms) |
| `dblclick <control>`, `focus <control>` | double-click, move the focus |
| `set <textbox> some text` / `type <control> text` | replace a text box's text / type keys with key events |
| `press tab`, `press shift+tab`, `press enter`, `press esc`, `press alt+f` | send a key to the focused control (also `space`, letters, `f1`..`f12`) |
| `select <list> <index>` | choose a list or combo box item |
| `scroll <bar> <value>`, `scrollby <bar> <delta>` | drag or step a scroll bar |
| `wait <ms>` | advance the virtual clock so `Timer` controls fire |
| `close <form>` | close a form as the user would |
| `answer msgbox <result>`, `answer inputbox <text>`, `answer popupmenu <item>` | queue the answer for the next dialog |
| `trace` | print the drawing operations (`line`, `circle`, `text`, `picture`, ...) made since the last `trace` |

`Print` in form code writes to the program output when running headless, so
a test can compare it; `Debug.Print` goes to standard error. A test is a
`.vbp` + `.frm` + `.ui` + `.expected` set in `tests/corpus` (the `.expected`
file holds the standard output); re-run `cmake --preset windows-x64-debug` so
CTest picks the new case up.

**Real windows.** `--gui` runs the same project in real Win32 windows. You
operate the form, and closing the last form ends the program:

```powershell
out/build/windows-x64-debug/Debug/wfc.exe tests/gui/gui-showcase.vbp --gui
```

**Screenshots as evidence.** `--screenshots <folder>` saves a PNG of each form
when it is shown and just before it is unloaded (`<FormName>-shown.png`,
`<FormName>-closing.png`):

```powershell
out/build/windows-x64-debug/Debug/wfc.exe tests/gui/gui-showcase.vbp --gui `
  --screenshots out/screenshots
```

The `TC-MP0004-gui-showcase` and `TC-MP0004-gui-form-timer` tests do exactly
this (these programs close themselves from a timer), so a normal test run
leaves the images in `out/build/<preset>/screenshots/`, and the GitHub Actions
run uploads them with the other Debug evidence. They need an interactive
desktop; without one `--gui` falls back to the headless host and those two
tests fail rather than pass.

A reference capture of the showcase form is kept in
[`evidence/screenshots`](evidence/screenshots/gui-showcase-closing.png).

**Packaged programs.** `wfc build` writes a program that needs nothing
installed, for the architecture of the `wfc` that builds it. It holds machine
code and the WFC runtime; a project the compiler cannot take yet is carried for
the interpreter instead (`--native` makes that an error). `--gui` makes the
program show its forms in windows:

```powershell
out/build/windows-x64-debug/Debug/wfc.exe build tests/gui/gui-showcase.vbp `
  -o out/showcase.exe --gui
out/showcase.exe
```

**Running someone else's project.** `--exit-after <ms>` ends a `--gui` run after
that long (closing the forms), and `--ui-script <file>` supplies scripted
input (clicks, drags, `wait`, `screenshot <form> <name>`) to a headless run or,
with `--gui`, to the real windows, so a project can be tested without editing
its `.vbp`.
The `tests/vb6games` submodule holds archived VB6 games for this:

```powershell
git submodule update --init
out/build/windows-x64-debug/Debug/wfc.exe tests/vb6games/captureking/CaptureKing.vbp `
  --gui --exit-after 6000 --screenshots out/screenshots/captureking
```

On GitHub every push also runs all tests of the current games (the job "VB6
games x64"), and a release is packaged only when they pass. To register them
locally, configure with `-DWFC_VB6GAMES_FULL=ON`.

Run only the form tests:

```powershell
ctest --preset windows-x64-debug -R "TC-MP0004|form" --output-on-failure
```

`wfc --eval <source>` runs a standalone module; `wfc --class <Name> <source>`
(repeatable) supplies one or more class modules alongside it. `wfc
project.vbp` (or `wfc a.bas b.bas c.cls`) loads real VB6 project files: the
`.vbp`'s `Module=`/`Class=` entries are read, standard modules are
concatenated, class modules are registered by their `VB_Name`, and `Sub Main`
is run as the startup routine. The evaluator currently covers, at a high
level: declarations (`Dim`/`Const`/`Static`/`Public`/`Private`, multi-variable
forms, implicit declaration without `Option Explicit`), the value types
`Boolean`, `Byte`, `Integer`, `Long`, `Single`, `Double`, `Currency`,
`Decimal`, `Date`, `String`, `Variant`, `Object`, fixed-length strings,
`Enum` and `Type` (value-semantics user-defined types), control flow (`If`/
`Select Case`/`While`/`Do`/`For`/`For Each`/`With`/`GoTo`/`GoSub`/`On
Error`/`Resume`/`End`), arrays (fixed, dynamic, multi-dimensional, class and
UDT elements), conditional compilation (`#If`), line continuation, the
`Strings`/`Conversion`/`Information`/`Math`/`DateTime`/`Financial`/
`FileSystem`/`Interaction` libraries (including `Split`/`Join`/`Format`,
sequential/binary/random file I/O, `CVErr`), a built-in `Collection`, and
class modules (fields, array fields, methods, properties, `Const`/`Enum`,
`New`/`Me`, `Implements`, events (`Event`/`RaiseEvent`/`WithEvents`), default
members, lazy `As New`, lifecycle hooks, `Public`/`Private`/`Friend`),
the built-in `Scripting.Dictionary`, `FileSystemObject` and `VBScript.RegExp`
classes (usable late- or early-bound), named arguments, `DefType` statements,
numbered lines with `Erl`, single-line procedures, `Static` procedures, `NewEnum`
enumerators, `VBA.`-qualified library calls, and deep recursion (error 28 beyond
5000 nested calls). `Debug.Print` text goes to standard error and a failing
program still shows what it printed before the error, with the failing
`line`/`column` (or `file:line:col` for projects). Programs loaded from files
(`wfc project.vbp`, `wfc a.bas`) print numbers the way VB6 does (a sign position
before and a space after, so `Print 5` writes ` 5 `); `--eval` snippets print
numbers compactly. It does not claim general VB6 compatibility —
see the [language requirements index](requirements/language/README.md) for
exactly what is specified and implemented, `REQ`-numbered and cross-referenced
to its diagnostics and scope boundary, and
[`planning/work-log-mp-0002.md`](planning/work-log-mp-0002.md) for the
chronological build-out and the remaining gaps.

A representative sample (the exhaustive, always-current set of runnable
examples is the `TC-MP0002-*-cli` integration tests in `CMakeLists.txt`):

<details>
<summary>Show the examples</summary>

```powershell
# Basics and control flow
out/build/windows-x64-debug/Debug/wfc.exe --eval 'Print "Hello, WFC!"'
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim total As Long`nIf True Then`n total = 42`nEnd If`nPrint total"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim i As Long`nFor i = 1 To 10`n If i = 3 Then`n  Exit For`n End If`nNext i`nPrint i"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Select Case 7`nCase Is >= 5`n Print `"selected`"`nEnd Select"

# Types, conversions, and strings
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim x As Currency`nx = 10.5`nPrint x & `" `" & TypeName(x) & `" `" & (10@ / 3@)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim x`nx = 5`nPrint TypeName(x)`nx = Null`nPrint CStr(IsNull(x))"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Print Replace(InStrRev(`"one two one`", `"one`") & `": `" & Mid$(`"Hello, WFC!`", 8, 3), `"WFC`", `"world`")"

# Arrays (fixed-size and dynamic) and the minimal object stub
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim arr(3) As Long`narr(0) = 10`narr(3) = 40`nPrint arr(0) & `" `" & arr(3) & `" `" & LBound(arr) & `" `" & UBound(arr)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim arr() As Long`nReDim arr(3)`narr(0) = 1`narr(3) = 4`nReDim Preserve arr(5)`nPrint arr(0) & `" `" & arr(3) & `" `" & UBound(arr)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim arr(3) As Long`nDim x As Long`nDim total As Long`narr(0)=10`narr(1)=20`narr(2)=30`narr(3)=40`nFor Each x In arr`ntotal = total + x`nNext x`nErase arr`nPrint total & `" `" & UBound(arr)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim grid(1 To 2, 1 To 3) As Long`ngrid(1, 1) = 1`ngrid(2, 3) = 6`nPrint grid(1, 1) & `" `" & grid(2, 3) & `" `" & LBound(grid, 2) & `" `" & UBound(grid, 2)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim arr(2) As Variant`narr(0) = 5`narr(1) = `"hello`"`narr(2) = True`nPrint TypeName(arr(0)) & `" `" & TypeName(arr(1)) & `" `" & TypeName(arr(2)) & `" `" & TypeName(arr)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Dim x As Object`nPrint TypeName(Nothing)`nSet x = Nothing`nPrint CStr(x Is Nothing)"

# Class-typed array elements
out/build/windows-x64-debug/Debug/wfc.exe --class Counter "Public value As Long" --eval "Dim arr(1) As Counter`nPrint TypeName(arr) & `" `" & CStr(arr(0) Is Nothing)`nDim c As New Counter`nSet arr(0) = c`nPrint CStr(arr(0) Is c)"

# Procedures, with Optional/ParamArray/array parameters/parenless calls
out/build/windows-x64-debug/Debug/wfc.exe --eval "Function Factorial(n As Long) As Long`nIf n <= 1 Then`nFactorial = 1`nElse`nFactorial = n * Factorial(n - 1)`nEnd If`nEnd Function`nPrint Factorial(5)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Function Greet(name As String, Optional greeting As String = `"Hello`") As String`nGreet = greeting & `", `" & name`nEnd Function`nFunction Total(ParamArray nums() As Long) As Long`nDim i As Long`nDim s As Long`nFor i = LBound(nums) To UBound(nums)`ns = s + nums(i)`nNext i`nTotal = s`nEnd Function`nPrint Greet(`"World`") & `" | `" & Total(1, 2, 3, 4)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Sub DoubleAll(nums() As Long)`nDim i As Long`nFor i = LBound(nums) To UBound(nums)`nnums(i) = nums(i) * 2`nNext i`nEnd Sub`nDim arr(2) As Long`narr(0) = 1`narr(1) = 2`narr(2) = 3`nCall DoubleAll(arr)`nPrint arr(0) & `" `" & arr(1) & `" `" & arr(2)"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Function NextId() As Long`nStatic counter As Long`ncounter = counter + 1`nNextId = counter`nEnd Function`nPrint NextId`nCall NextId`nPrint NextId & `" `" & Rnd"
out/build/windows-x64-debug/Debug/wfc.exe --class Counter "Private n As Long`n`nSub Increment()`nn = n + 1`nEnd Sub`n`nProperty Get Total() As Long`nTotal = n`nEnd Property" --eval "Dim c As New Counter`nc.Increment`nCall c.Increment`nPrint c.Total"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Sub Fill(nums() As Variant)`nnums(0) = `"a`"`nnums(1) = 5`nEnd Sub`nDim arr(1) As Variant`nCall Fill(arr)`nPrint TypeName(arr(0)) & `" `" & TypeName(arr(1))"
out/build/windows-x64-debug/Debug/wfc.exe --eval "Function MakeArray() As Long()`nDim result(2) As Long`nresult(0) = 10`nresult(1) = 20`nresult(2) = 30`nMakeArray = result`nEnd Function`nDim x() As Long`nx = MakeArray()`nPrint x(0) & `" `" & x(1) & `" `" & x(2) & `" `" & UBound(x)"

# Class modules: fields, methods, properties, New/Me, lifecycle, Private
out/build/windows-x64-debug/Debug/wfc.exe --class Counter "Public value As Long`n`nSub Increment()`nvalue = value + 1`nEnd Sub`n`nProperty Get Doubled() As Long`nDoubled = value * 2`nEnd Property" --eval "Dim c As New Counter`nCall c.Increment()`nCall c.Increment()`nPrint c.value & `" `" & c.Doubled & `" `" & TypeName(c)"
out/build/windows-x64-debug/Debug/wfc.exe --class Foo "Private n As Long`n`nSub Class_Initialize()`nn = 100`nEnd Sub`n`nSub Class_Terminate()`nPrint `"term `" & n`nEnd Sub`n`nSub Bump()`nn = n + 1`nPrint Me.n`nEnd Sub" --eval "Dim x As New Foo`nCall x.Bump()`nSet x = Nothing"
out/build/windows-x64-debug/Debug/wfc.exe --class Pair "Public a As Long`nPublic b As Long`n`nProperty Get Item(i As Long) As Long`nIf i = 0 Then`nItem = a`nElse`nItem = b`nEnd If`nEnd Property`n`nProperty Let Item(i As Long, v As Long)`nIf i = 0 Then`na = v`nElse`nb = v`nEnd If`nEnd Property" --eval "Dim p As New Pair`np.Item(0) = 10`np.Item(1) = 20`nPrint p.Item(0) & `" `" & p.Item(1)"
```

</details>

## License

WFC is free software: you can redistribute it and modify it under the terms of
the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version
(`GPL-3.0-or-later`). The full text is in [LICENSE](LICENSE). WFC is
distributed in the hope that it will be useful, but without any warranty.

Copyright (C) 2026 Jordan Waughtal.

Third-party material keeps its own license: the `wcrt` submodule is
GPL-3.0-licensed, and the VB6 programs of the `vb6games` corpus are licensed by
their authors (see each project's `PROVENANCE.md`). The reference inventories
under `evidence/` describe Microsoft components and contain no Microsoft code.
