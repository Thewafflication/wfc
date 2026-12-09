# WFC Visual Basic Tools for VS Code

**Content type:** Tool guide

Debugs Visual Basic 6 programs in the WFC interpreter from VS Code, through
`wfc debug --dap` (ADR-0013). Breakpoints (with conditions, hit counts and
log messages), procedure breakpoints, break on errors, stepping, the call
stack, Locals and Module variables, watches, hovers and the Debug Console
(the Immediate window: `x = 5` assigns, `?x` prints) all work.

## Install

The extension has no build step. Copy or link this folder into the VS Code
extensions folder, or package it with `vsce package` and install the
`.vsix`:

```powershell
New-Item -ItemType Junction -Path "$env:USERPROFILE\.vscode\extensions\wfc-debug" -Target "$PWD\tools\vscode-wfc"
```

`wfc` must be on `PATH`, or set `wfc.path` to its full path.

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
Visual Studio, WinDbg or cdb with its PDB.
