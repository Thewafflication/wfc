<#
.SYNOPSIS
Adds firewall exceptions for the test programs of every WFC checkout.
.DESCRIPTION
Some tests listen on a network port (the Winsock control). The first time a
program does that from a new path, Windows asks whether to allow it, and the
question takes the foreground from the GUI tests until somebody answers it.

Windows keys its rules on the full path of a program, so this script adds one
inbound allow rule for each test program of each checkout that
`git worktree list` names, built or not. Run it again after adding a
worktree: it adds what is missing and removes its own rules of checkouts that
are gone. It never changes rules it did not make; it warns about a block rule
for one of the programs, because that wins over an allow rule.

Changing rules needs an administrator, so the script asks for elevation (UAC)
when there is something to change. -WhatIf shows the changes without it.
.PARAMETER Remove
Removes every rule this script made.
.EXAMPLE
pwsh -NoProfile -File scripts/Add-FirewallRules.ps1 -WhatIf
.EXAMPLE
pwsh -NoProfile -File scripts/Add-FirewallRules.ps1
#>
[CmdletBinding(SupportsShouldProcess)]
param([switch]$Remove)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$group = 'WFC commit gate'
$prefix = 'WFC test: '
$root = Split-Path -Parent $PSScriptRoot

# The programs of a checkout that listen: wfc itself, running the Winsock
# tests, and the packaged game of run_package_gui.cmake.
$programs = @(
    'out\build\windows-x64-debug\Debug\wfc.exe',
    'out\build\windows-x64-debug\package-standalone\standalone.exe'
)

$wanted = @()
if (-not $Remove) {
    $listing = @(git -C $root worktree list --porcelain)
    if ($LASTEXITCODE -ne 0) { throw 'git worktree list failed.' }
    $checkouts = @($listing | Where-Object { $_ -like 'worktree *' } |
            ForEach-Object { $_.Substring(9).Replace('/', '\') } |
            Where-Object { Test-Path -LiteralPath $_ })
    $wanted = @(foreach ($checkout in $checkouts) {
            foreach ($program in $programs) { Join-Path $checkout $program }
        })
}

# The path is in the display name, so that the rules can be compared without
# the slow lookup of each rule's application filter.
$ours = @(Get-NetFirewallRule -Group $group -ErrorAction SilentlyContinue)
$present = @($ours | ForEach-Object {
        $_.DisplayName.Substring($prefix.Length)
    })
$missing = @($wanted | Where-Object { $present -notcontains $_ })
$stale = @($ours | Where-Object {
        $wanted -notcontains $_.DisplayName.Substring($prefix.Length)
    })

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$elevated = ([Security.Principal.WindowsPrincipal]$identity).IsInRole(
    [Security.Principal.WindowsBuiltInRole]::Administrator)
$changes = $missing.Count + $stale.Count
if ($changes -gt 0 -and -not $elevated -and -not $WhatIfPreference) {
    Write-Output "$changes firewall changes to make; asking for elevation."
    $arguments = "-NoProfile -File `"$PSCommandPath`""
    if ($Remove) { $arguments += ' -Remove' }
    $process = Start-Process pwsh -Verb RunAs -ArgumentList $arguments `
        -WindowStyle Hidden -PassThru -Wait
    if ($process.ExitCode -ne 0) {
        throw "The elevated run failed (exit code $($process.ExitCode))."
    }
} else {
    foreach ($path in $missing) {
        if ($PSCmdlet.ShouldProcess($path, 'Allow inbound connections')) {
            [void](New-NetFirewallRule -Group $group `
                    -DisplayName ($prefix + $path) -Program $path `
                    -Direction Inbound -Action Allow -Profile Any)
        }
    }
    foreach ($rule in $stale) {
        if ($PSCmdlet.ShouldProcess($rule.DisplayName, 'Remove rule')) {
            $rule | Remove-NetFirewallRule
        }
    }
}

# Answering Windows' question with Cancel leaves a block rule behind.
if ($wanted.Count -gt 0) {
    Get-NetFirewallRule -Direction Inbound -Action Block -Enabled True `
        -ErrorAction SilentlyContinue | ForEach-Object {
        $blocked = ($_ | Get-NetFirewallApplicationFilter).Program
        if ($wanted -contains $blocked) {
            Write-Warning ("Rule '$($_.DisplayName)' ($($_.Name)) blocks " +
                "$blocked; remove it in Windows Defender Firewall.")
        }
    }
}

if ($WhatIfPreference) { return }
$left = @(Get-NetFirewallRule -Group $group -ErrorAction SilentlyContinue)
if ($left.Count -ne $wanted.Count) {
    throw "Expected $($wanted.Count) rules, found $($left.Count)."
}
Write-Output "[PASS] $($left.Count) firewall rules in group '$group'"
