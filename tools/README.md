# Tools

**Content type:** Tool directory guide

## Live tools

| Tool | What it is |
| --- | --- |
| [`wfc-editor/`](https://github.com/Thewafflication/wfc-editor) | WFC Editor, a standalone editor for VB6 projects written in VB6, a submodule |
| `wfc-editor/vb6proj.vbp` | A tool written in VB6 that looks inside the files of a VB6 project (`.vbp`, `.frm` and `.frx`, `.res` and the rest), checks and edits them (ADR-0014) |
| [`wfc-ui/`](https://github.com/Thewafflication/wfc-ui) | Docking panels, documents and toolbars, a console and a terminal for VB6 forms, a submodule; the editor uses it |
| [`vscode-wfc/`](vscode-wfc/README.md) | The VS Code extension: the debugger and the form editor |
| `file-icons/` | The icons the installer gives the Visual Basic file types |
| `fuzz_native_vs_interpreter.py` | Writes random programs, runs each with `--interpret` and with `--native`, and keeps the ones that differ (see MP-0010) |

## Retired discovery scripts

**Status:** Retired (maintainer decision, 2026-10-09)

The PowerShell scripts in this folder performed the MP-0001 static discovery. They exported
the installed VB6, VBA, `stdole`, `MSComctlLib`, and `MSVBVM60.DLL` type
information into `evidence/reference/*.json` and generated the initial
requirement records (`REQ-0001`–`REQ-0131`) from it.

| Script | Produced |
| --- | --- |
| `Export-TypeLibrary.ps1`, `Export-MsComctlTypeLibrary.ps1` | Type-library evidence JSON |
| `Export-VbRuntime.ps1` | `msvbvm60-6.0-runtime.json` export inventory |
| `New-*Requirements.ps1` | Initial requirement records and their indexes |

They are kept for provenance only and must not be re-run against the
repository: the generated requirements have since been edited by hand (status
changes, dispositions, tailoring), and a re-run would overwrite those
decisions. Running them also needs the VB6 type-library tools and 32-bit
Windows PowerShell.

Because they are retired, they are outside the owned-source scope of the WSP
source-style and PowerShell profiles (`WSP-STYLE-0001`–`0007`,
`WSP-LANG-0007`); see the WSP adoption record. A future discovery tool is
written as new, in-scope source rather than by reviving these.
