<#
.SYNOPSIS
Runs the picture probe under WFC and compares each answer with the one
Visual Basic 6 gave (evidence\reference\picture-probe\capture).

.DESCRIPTION
The calls listed in known-differences.txt may differ; every other line must be
the line of Visual Basic 6. Exits with 1 and lists the first differences
otherwise.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string]$Wfc,
    [Parameter(Mandatory)] [string]$Work,
    [ValidateSet('interpret', 'native')] [string]$Mode = 'native'
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$evidence = Join-Path $root 'evidence\reference\picture-probe'
Remove-Item -Recurse -Force -LiteralPath $Work -ErrorAction Ignore
New-Item -ItemType Directory -Force -Path $Work | Out-Null
& (Join-Path $root 'scripts\New-PictureProbe.ps1') -Output $Work

$arguments = @()
# `run --native` fails when the compiler refuses the program; a plain run falls
# back to the interpreter and says nothing.
if ($Mode -eq 'interpret') { $arguments += '--interpret' }
else { $arguments += 'run', '--native' }
$arguments += (Join-Path $Work 'PictureProbe.vbp')
Push-Location $Work
try {
    & $Wfc @arguments
    if ($LASTEXITCODE -ne 0) { throw "wfc exited with $LASTEXITCODE" }
} finally {
    Pop-Location
}

$calls = @(Get-Content -LiteralPath (Join-Path $evidence 'calls.txt') |
        Where-Object { $_ -ne '' })
$wanted = @(Get-Content -LiteralPath `
        (Join-Path $evidence 'capture\picture-probe.txt'))
$measured = @(Get-Content -LiteralPath (Join-Path $Work 'picture-probe.txt'))
$known = @{}
foreach ($line in Get-Content -LiteralPath `
        (Join-Path $evidence 'known-differences.txt')) {
    if ($line -ne '' -and -not $line.StartsWith('#')) { $known[$line] = $true }
}
if ($measured.Count -ne $wanted.Count) {
    throw ("the probe wrote $($measured.Count) lines, " +
        "Visual Basic wrote $($wanted.Count)")
}
$different = 0
for ($i = 0; $i -lt $wanted.Count; $i++) {
    $same = $wanted[$i] -ceq $measured[$i]
    if (-not $same -and -not $known.ContainsKey($calls[$i])) {
        $different++
        if ($different -le 10) {
            Write-Host $calls[$i]
            Write-Host "  Visual Basic: $($wanted[$i])"
            Write-Host "  WFC:          $($measured[$i])"
        }
    }
}
if ($different -gt 0) {
    Write-Host "$different of $($wanted.Count) calls differ from Visual Basic 6"
    exit 1
}
Write-Host ("all $($wanted.Count) calls answer as in Visual Basic 6 " +
    "($($known.Count) known differences)")
