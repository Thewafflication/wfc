# Reference Environment — VB6 Discovery Baseline

**Content type:** Project planning record  
**Status:** Active  
**Recorded:** 2026-08-26

This record identifies the reference environment used to inspect and characterize
the VB6 ecosystem during MP-0001. It is not a statement that every discovered
behavior will be duplicated; compatibility decisions require a project
requirement and verification evidence.

## Reference Product Components

| Component | Path | Version |
| --- | --- | --- |
| Visual Basic 6 IDE | `C:\Program Files (x86)\Microsoft Visual Studio\VB98\VB6.EXE` | 6.00.8176 |
| Visual Basic object library | `C:\Program Files (x86)\Microsoft Visual Studio\VB98\VB6.OLB` | Type library 6.0 |
| Visual Basic for Applications library | `C:\Program Files (x86)\Microsoft Visual Studio\VB98\VBA6.DLL` | 6.0.8169 |
| Visual Basic runtime | `C:\Windows\SysWOW64\msvbvm60.dll` | 6.00.9848 |
| Standard OLE type library | `C:\Windows\SysWOW64\stdole2.tlb` | Type library 2.0 |
| Microsoft Windows Common Controls 6.0 | `C:\Windows\SysWOW64\MSCOMCTL.OCX` | 6.00.8177 |

The reference components are x86. Tests and tools that load them shall run in
an x86 process; x64 tooling may inspect files but cannot load these in-process.

## Available Discovery Tools

| Tool | Path | Use |
| --- | --- | --- |
| OLE/COM Object Viewer | `C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x86\oleview.exe` | Extract COM registrations and type-library contracts as reconstructed IDL |
| Dumpbin | `C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.44.35207\bin\Hostx86\x86\dumpbin.exe` | Inspect PE headers, imports, exports, and dependent DLL names |
| Process Monitor | `C:\ProgramData\chocolatey\bin\Procmon.exe` | Record file-system, Registry, process, thread, and DLL activity during probes |
| Inspect | `C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x86\inspect.exe` | Record UI Automation and accessibility information for visible controls |

The core VB6 `VB98.CHM` documentation is not installed in this reference
environment. The search result and substituted documentation policy are
recorded in `evidence/reference/vb6-form-control-documentation.md`; executable
VB6 probes remain authoritative for behavioral acceptance.

## Collection Procedure

For each target library, runtime feature, or control:

1. Record the binary identity: path, SHA-256, file/product version,
   architecture, COM registration, and type-library GUID/version.
2. Save the exported type-library/IDL view and derive a member inventory.
3. Write the smallest VB6 probe that exercises one specified behavior.
4. Capture its source, expected observable result, and actual result. Add a
   filtered Procmon trace or Inspect capture when behavior depends on system or
   UI interaction.
5. Create a project requirement that states the intended compatibility claim,
   then allocate an automated WFC test to it.

Store probes and retained evidence under source control once the project
testing structure is established. Do not commit proprietary Microsoft binaries
or distribute extracted material beyond what is permitted by their licenses.

## Capture and verify a fresh IDE probe

Use the same generated project and locale for both products. With VB6 installed
and the Windows desktop unlocked, run from the repository root:

```powershell
pwsh -NoProfile -File scripts/New-SelectCaseProbe.ps1
$probe = "evidence/reference/select-case-probe"
python -B scripts/run_vb6_probe.py "$probe/SelectCaseProbe.vbp" "$probe/select-case-probe.txt"
python -B scripts/vb6_probe_record.py "$probe/select-case-probe.txt"
```

The runner presses Ctrl+F5 and writes a sibling
`select-case-probe.txt.provenance.json` after successful completion. It records
Windows version, architecture and locales; VB6.EXE and the reference runtime
file versions, x86 architecture and hashes; project and exact output hashes;
and the capture time. Use `--vb6` or `--runtime` for nonstandard paths and
repeat `--component` for relevant reference DLLs/OCXs. These are the selected
files on disk, not a trace proving what modules the process loaded. Record
registration or load evidence separately when the probe needs it.

To compare WFC with the fresh output, use the existing CMake comparison
driver with that output as the reference. Set `$wfc` to the absolute path to
the WFC executable under test:

```powershell
$reference = (Resolve-Path "$probe/select-case-probe.txt").Path
$generator = (Resolve-Path scripts/New-SelectCaseProbe.ps1).Path
$pwsh = (Get-Command pwsh).Source
$comparison = Join-Path $env:TEMP ("wfc-select-case-" + [guid]::NewGuid())
foreach ($mode in "interpret", "native") {
    cmake "-DWFC=$wfc" "-DPWSH=$pwsh" "-DGENERATOR=$generator" `
        "-DREFERENCE=$reference" "-DWORK=$comparison/$mode" `
        "-DPROJECT=SelectCaseProbe.vbp" "-DOUTPUT=select-case-probe.txt" `
        "-DMODE=$mode" -P tests/select_case_probe/run_probe.cmake
    if ($LASTEXITCODE -ne 0) { throw "Select Case comparison failed: $mode" }
}
```

Retain the result and sidecar with the same basenames in the probe's
`capture/` directory so Git preserves the captured bytes. Do not rewrite
existing conformance fixtures merely to add metadata. The 13 prior reference
sets do not have these capture records. Their individual READMEs may support
some identity fields (e.g. Select Case IDE 6.00.8176 or the first control
probe's MSCOMCTL.OCX 6.00.8177); do not infer missing fields from the MP-0001
discovery baseline.

A probe that needs the compiled program (or that should run without the IDE
window and the keyboard) uses the `/make` workflow: `run_vb6_probe.py --make`
compiles the project into a temporary folder, runs the program there, copies
the file it wrote to the output path and records the capture with the mode
`vb6-make-compile`. The picture probe was captured this way:

```powershell
pwsh -NoProfile -File scripts/New-PictureProbe.ps1
$probe = "evidence/reference/picture-probe"
python -B scripts/run_vb6_probe.py --make "$probe/PictureProbe.vbp" "$probe/capture/picture-probe.txt"
python -B scripts/vb6_probe_record.py "$probe/capture/picture-probe.txt"
```
