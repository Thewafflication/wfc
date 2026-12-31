# WFC Visual Basic Tools for VS Code

**Content type:** Tool guide

Debugs Visual Basic 6 programs in the WFC interpreter from VS Code, through
`wfc debug --dap` (ADR-0013). Breakpoints (with conditions, hit counts and
log messages), procedure breakpoints, break on errors, stepping, the call
stack, Locals and Module variables, watches, hovers and the Debug Console
(the Immediate window: `x = 5` assigns, `?x` prints) all work. It also checks
the code with WFC's linter and adds a layout editor for `.frm` files (below).

## Install

The Windows packages of WFC bring the extension as `wfc-vscode.vsix` in the
install folder (`Program Files\WFC`, or `%LOCALAPPDATA%\Programs\WFC` for one
user):

```powershell
code --install-extension "$env:WFC_HOME\wfc-vscode.vsix"
```

From a checkout, `scripts/New-VsCodePackage.ps1 -Path wfc-vscode.vsix` writes
the same file. The extension has no build step, so its folder can also be
linked into the VS Code extensions folder:

```powershell
New-Item -ItemType Junction -Path "$env:USERPROFILE\.vscode\extensions\wfc-debug" -Target "$PWD\tools\vscode-wfc"
```

`wfc` must be on `PATH`, or set `wfc.path` to its full path.

## Check the code

The extension runs [`vb6lint`](https://github.com/Thewafflication/wfc-lint) on
a Visual Basic file when it is opened and each time it is saved, and shows what
it found in the text and in the **Problems** panel. A `.vb6lint` file in the
folder of the project sets the rules. `vb6lint` comes with WFC; set
`wfc.lint.path` when it is not on `PATH` or beside `wfc.path`, and
`wfc.lint.enabled` to `false` to do without it.

## Edit a form

Right-click an existing VB6 `.frm` file in the Explorer and select
**Open With… → WFC Form Editor**. Select a form or control in the list
to edit its position, size, caption, or text where supported. Drag a control
to move it within its current container. Choose a control type and select
**Add control** to insert it into the selected form or container. Layout
measurements use twips. Save and undo work through VS Code.

The design surface is a layout preview for forms that use twip coordinates.
It shows controls with stored bounds and keeps other objects in the list.
Use **Open source** for event code, custom properties, and project-specific
control setup. Existing resource references stay in the form file.

## Use

Open a `.bas` or `.vbp` file and press F5, or add a launch configuration:

```json
{
  "type": "wfc",
  "request": "launch",
  "name": "Debug with wfc",
  "program": "${workspaceFolder}/Project1.vbp",
  "stopOnEntry": false
}
```

The program runs in the interpreter; its `Print` output appears in the
Debug Console. With `"native": true` the program is compiled to machine
code (for the machine wfc runs on) and debugged as such, with the same breakpoints, stepping and
variables. A program built with `wfc build --pdb` can also be debugged in
Visual Studio, WinDbg or cdb with its PDB. `"gui": true` shows the program's
forms in windows.

## Debug on another machine

The program can run on another machine, of another processor or system, while
VS Code stays here. Start the server there; it accepts connections from that
machine only, so an SSH tunnel carries this one (and encrypts it):

```powershell
wfc debug --listen 4711
```

```powershell
ssh -N -L 4711:127.0.0.1:4711 user@other-machine
```

Add `connect` to the configuration:

```json
{
  "type": "wfc",
  "request": "launch",
  "name": "Debug on another machine",
  "program": "${workspaceFolder}/Project1.vbp",
  "connect": "127.0.0.1:4711",
  "send": ["data"]
}
```

The project's files go into a private folder there, which is removed at the
end; breakpoints and the call stack use the files here. `send` names files and
folders the program reads, `tokenFile` a file with the server's token, and
`remoteProgram` a file of the other machine to run instead of sending the
project. On Linux and macOS the extension uses the small program `wfc-remote`
(set `wfc.remotePath` when it is not on `PATH`); it needs neither WFC nor Wine:

```sh
cmake -S src/remote -B out/remote && cmake --build out/remote
```

A program that runs already cannot be attached to.
