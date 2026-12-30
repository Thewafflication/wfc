<#
.SYNOPSIS
Runs the WFC canonical full test stage.
.DESCRIPTION
Runs every registered CTest test for one preset, including negative tests.
Zero registered tests is an error. The preset must already be built
(scripts/Invoke-Build.ps1).
.PARAMETER Preset
CMake test preset name.
.PARAMETER Scope
Full (the default, used by CI and releases) runs every registered test.
Changed (the commit gate) runs the tests of the modules the staged files
belong to (scripts/test-modules.json); files that belong to no module run the
fast tier, which is every test except the slow probes and game packages.
Docs-only changes run nothing.
On a developer's PC the tests run on a desktop of their own
(tests/private_desktop.cpp), so their windows neither show nor need an unlocked
PC. In CI they use the desktop of the user, as programs do.
.PARAMETER JUnitPath
Optional path for a JUnit XML result file (used by CI evidence).
.EXAMPLE
pwsh -NoProfile -File scripts/Invoke-Tests.ps1
#>
[CmdletBinding()]
param(
    [string]$Preset = 'windows-x64-debug',
    [ValidateSet('Full', 'Changed')]
    [string]$Scope = 'Full',
    [string]$JUnitPath = ''
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Import-Module (Join-Path $PSScriptRoot 'WfcChecks.psm1') -Force

$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    # The log is followed live by scripts/Show-TestProgress.ps1.
    $progressLog = Join-Path $root 'out/test-progress.log'
    New-Item -ItemType Directory -Force -Path (Split-Path $progressLog) |
        Out-Null
    $arguments = @('--preset', $Preset, '--output-on-failure')
    if ($Scope -eq 'Full') {
        $arguments += '--no-tests=error'
    } else {
        $selection = Get-ChangedTestSelection -Root $root
        Write-Output "[tests] scope Changed: $($selection.Reason)"
        if ($selection.Skip) {
            Write-Output "[PASS] tests $Preset (nothing to run)"
            return
        }
        $arguments += $selection.Arguments
    }
    if ($JUnitPath) {
        $arguments += @('--output-junit', $JUnitPath)
    }
    # In a commit hook Git's variables name this repository and the author; a
    # test that runs git must not work on it.
    Get-ChildItem -Path Env:GIT_* | Remove-Item
    # Each line goes to the log as soon as ctest prints it.
    [IO.File]::WriteAllText($progressLog, '')
    $command = @('ctest')
    if (-not $env:CI) {
        $desktop = Join-Path $root (
            "out/build/$Preset/Debug/wfc_private_desktop.exe")
        if (Test-Path $desktop) { $command = @($desktop, 'ctest') }
    }
    $program = $command[0]
    $arguments = @($command | Select-Object -Skip 1) + $arguments
    & $program @arguments 2>&1 | ForEach-Object {
        $line = "$_"
        [IO.File]::AppendAllText($progressLog, $line + "`n")
        $line
    }
    if ($LASTEXITCODE -ne 0) {
        throw "$program $($arguments -join ' ') failed ($LASTEXITCODE)."
    }
    Write-Output "[PASS] tests $Preset"
}
finally {
    Pop-Location
}
