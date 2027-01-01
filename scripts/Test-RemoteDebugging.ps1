<#
.SYNOPSIS
Runs the debugger cases with a client and a server of two builds of WFC.

.DESCRIPTION
Each case of tests/debugger runs in a server ('wfc debug --listen') on the
loopback address and is debugged by the client; the transcript must be the
expected one of the local debugger (ADR-0017). CTest does the same with the
two programs of one build.

.PARAMETER Server
The wfc that runs the programs.

.PARAMETER Client
The wfc_remote_tests that starts the server and is the client.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Server,
    [Parameter(Mandatory)][string]$Client
)

$ErrorActionPreference = 'Stop'
$serverPath = (Resolve-Path -LiteralPath $Server).Path
$clientPath = (Resolve-Path -LiteralPath $Client).Path
$cases = Join-Path (Split-Path $PSScriptRoot) 'tests/debugger'
$work = Join-Path ([IO.Path]::GetTempPath()) "wfc-remote-cases-$PID"
$failed = 0
foreach ($file in Get-ChildItem -LiteralPath $cases -File |
        Where-Object Extension -In '.gdb', '.dap' | Sort-Object Name) {
    $arguments = @("-DWFC=$serverPath", "-DREMOTE=$clientPath")
    $expected = Join-Path $cases ($file.BaseName + '.expected')
    $arguments += "-DEXPECTED=$expected"
    if ($file.Extension -eq '.gdb') {
        $name = $file.BaseName -replace '\.native$', ''
        $program = Join-Path $cases "$name.vbp"
        if (-not (Test-Path -LiteralPath $program)) {
            $program = Join-Path $cases "$name.bas"
        }
        $arguments += "-DINPUT=$program", "-DCOMMANDS=$($file.FullName)"
        if ($name -ne $file.BaseName) { $arguments += '-DNATIVE=1' }
        $runner = 'run_debugger_case.cmake'
    } else {
        $arguments += "-DSCRIPT=$($file.FullName)", "-DWORK=$work"
        $runner = 'run_dap_case.cmake'
    }
    & cmake @arguments -P (Join-Path $cases $runner)
    if ($LASTEXITCODE -eq 0) {
        Write-Output "passed  $($file.Name)"
    } else {
        Write-Output "FAILED  $($file.Name)"
        $failed++
    }
}
if (Test-Path -LiteralPath $work) {
    Remove-Item -LiteralPath $work -Recurse -Force
}
exit [int]($failed -gt 0)
