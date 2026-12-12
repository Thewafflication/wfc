<#
.SYNOPSIS
Cross-compiles with the real runtimes of a release (CI).

.DESCRIPTION
`-Package` holds one folder per architecture (x86, x64, arm64) with the files
the release collects (wfc.exe, wfcl.exe, wfcrt.dll, ...). The wfc of `-Wfc`
builds the project for each architecture of `-Targets`, statically and
dynamically, with `--runtime <Package>`; each program must be of that
machine, and the ones this runner can execute (`-Run`) must print what the
project prints.
#>
param(
    [Parameter(Mandatory)] [string] $Package,
    [Parameter(Mandatory)] [string] $Wfc,
    [Parameter(Mandatory)] [string[]] $Targets,
    [string[]] $Run = @(),
    [Parameter(Mandatory)] [string] $Project,
    [Parameter(Mandatory)] [string] $Work
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$machines = @{ x86 = 0x014C; x64 = 0x8664; arm64 = 0xAA64 }
$Package = (Resolve-Path -LiteralPath $Package).Path
New-Item -ItemType Directory -Force -Path $Work | Out-Null
$Work = (Resolve-Path -LiteralPath $Work).Path
$failed = 0

function Get-FileMachine([string] $path) {
    $bytes = [IO.File]::ReadAllBytes($path)
    $pe = [BitConverter]::ToInt32($bytes, 0x3C)
    [BitConverter]::ToUInt16($bytes, $pe + 4)
}

# No installation of the runner may supply a runtime.
$env:WFC_HOME = Join-Path $Work 'nowhere'
foreach ($target in $Targets) {
    foreach ($link in 'static', 'dynamic') {
        $folder = Join-Path $Work "$target-$link"
        New-Item -ItemType Directory -Force -Path $folder | Out-Null
        $program = Join-Path $folder 'app.exe'
        $arguments = @('build', $Project, '-o', $program, '--native',
            '--target', $target, '--runtime', $Package, '--link', $link)
        if ($link -eq 'dynamic') { $arguments += '--bundle' }
        & $Wfc @arguments
        if ($LASTEXITCODE -ne 0) {
            Write-Output "FAIL: $target $link build exited $LASTEXITCODE"
            ++$failed
            continue
        }
        $machine = Get-FileMachine $program
        if ($machine -ne $machines[$target]) {
            Write-Output ("FAIL: $target $link program has machine 0x{0:X4}" `
                    -f $machine)
            ++$failed
            continue
        }
        if ($Run -notcontains $target) {
            Write-Output "$target ${link}: built (not run on this machine)"
            continue
        }
        $printed = & $program
        if ($LASTEXITCODE -ne 0 -or "$printed" -notmatch 'printed') {
            Write-Output ("FAIL: $target $link program printed '$printed' " +
                "($LASTEXITCODE)")
            ++$failed
            continue
        }
        Write-Output "$target ${link}: built and ran"
    }
}
if ($failed -gt 0) { exit 1 }
