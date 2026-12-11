<#
.SYNOPSIS
Installs WFC on a clean Windows machine the way a user does, checks what the
install changed outside its folder, uninstalls it through Apps & features and
checks that the machine is as it was.

.DESCRIPTION
This changes the PATH, WFC_HOME, the Start menu, Windows Terminal, the Apps &
features list, the Visual Basic file types and the COM registration of the
machine or the user. It runs only on a GitHub Actions runner or a throwaway
machine (-ThrowawayMachine); never on a machine someone works on.

.PARAMETER Package
The folder of the package: <arch>\ with wfc.exe and the libraries, icons\ and
wfc-vscode.vsix, as Install-Wfc.ps1 takes it.

.PARAMETER Scope
User or Machine (Machine needs an administrator).

.PARAMETER Project
A project to build with the installed wfc; the program must print "printed".

.PARAMETER RegisterMicrosoftIds
Installs with -RegisterMicrosoftIds and checks that the Microsoft ProgIDs
lead to the installation and are gone (or as before) after the uninstall.
#>
param(
    [Parameter(Mandatory)][string]$Package,
    [Parameter(Mandatory)][ValidateSet('User', 'Machine')][string]$Scope,
    [Parameter(Mandatory)][string]$Project,
    [Parameter(Mandatory)][string]$Work,
    [switch]$RegisterMicrosoftIds,
    [switch]$ThrowawayMachine
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

if ($env:GITHUB_ACTIONS -ne 'true' -and -not $ThrowawayMachine) {
    throw ('This test changes the PATH, the Start menu and the registry. ' +
        'Run it on a GitHub Actions runner or with -ThrowawayMachine.')
}

$scripts = Join-Path $PSScriptRoot '..\..\scripts'
. (Join-Path $scripts 'WfcInstallCommon.ps1')
$installer = Join-Path $scripts 'Install-Wfc.ps1'
$root = Get-DefaultRoot $Scope
$target = if ($Scope -eq 'Machine') { 'Machine' } else { 'User' }
$software = if ($Scope -eq 'Machine') { 'HKLM:\Software' } else {
    'HKCU:\Software'
}
$classes = "$software\Classes"
$menu = if ($Scope -eq 'Machine') {
    Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\WFC'
} else {
    Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\WFC'
}
$fragments = if ($Scope -eq 'Machine') {
    Join-Path $env:ProgramData 'Microsoft\Windows Terminal\Fragments\WFC'
} else {
    Join-Path $env:LOCALAPPDATA 'Microsoft\Windows Terminal\Fragments\WFC'
}
$uninstallKey = "$software\Microsoft\Windows\CurrentVersion\Uninstall\WFC"
$failures = New-Object Collections.Generic.List[string]

function Test-That([string]$What, [bool]$Condition) {
    if ($Condition) {
        Write-Output "ok   $What"
    } else {
        Write-Output "FAIL $What"
        $failures.Add($What)
    }
}

function Get-Value([string]$Key, [string]$Name) {
    $item = Get-ItemProperty -LiteralPath $Key -Name $Name `
        -ErrorAction SilentlyContinue
    if ($item) { return $item.$Name }
    return $null
}

# The ProgIDs below Classes that start with a prefix, with the server each
# one leads to.
function Get-ProgId([string]$Prefix) {
    $found = [ordered]@{}
    if (-not (Test-Path -LiteralPath $classes)) { return $found }
    $names = (Get-Item -LiteralPath $classes).GetSubKeyNames() |
        Where-Object { $_.StartsWith($Prefix) } | Sort-Object
    foreach ($name in $names) {
        $clsid = Get-Value "$classes\$name\CLSID" '(default)'
        $server = $null
        if ($clsid) {
            $server = Get-Value "$classes\CLSID\$clsid\InprocServer32" `
                '(default)'
            if (-not $server) {
                $server = Get-Value `
                    "$classes\WOW6432Node\CLSID\$clsid\InprocServer32" `
                    '(default)'
            }
        }
        $found[$name] = $server
    }
    return $found
}

# The entries of a PATH, without the empty ones.
function Get-PathEntry([string]$Text) {
    return (@($Text -split ';' | Where-Object { $_ -ne '' })) -join ';'
}

function Get-Snapshot {
    return [ordered]@{
        Path = Get-PathEntry (
            [Environment]::GetEnvironmentVariable('Path', $target))
        Home = [Environment]::GetEnvironmentVariable('WFC_HOME', $target)
        Menu = Test-Path -LiteralPath $menu
        Fragments = Test-Path -LiteralPath $fragments
        Uninstall = Test-Path -LiteralPath $uninstallKey
        Vbp = Get-Value "$classes\.vbp" '(default)'
        Frm = Get-Value "$classes\.frm" '(default)'
        WfcProgIds = (Get-ProgId 'WFC.').Count
        Gauge = ((Get-ProgId 'GaugeLib.').GetEnumerator() |
            ForEach-Object { "$($_.Key)=$($_.Value)" }) -join ';'
        Microsoft = ((Get-ProgId 'MSComctlLib.').GetEnumerator() |
            ForEach-Object { "$($_.Key)=$($_.Value)" }) -join ';'
        Root = Test-Path -LiteralPath (Join-Path $root 'bin')
    }
}

# The PATH a newly started program gets: the machine's, then the user's.
function Get-FreshPath {
    $machine = [Environment]::GetEnvironmentVariable('Path', 'Machine')
    $user = [Environment]::GetEnvironmentVariable('Path', 'User')
    return [Environment]::ExpandEnvironmentVariables("$machine;$user")
}

$before = Get-Snapshot
Test-That "no WFC installed for $Scope before the test" (
    -not $before.Root -and -not $before.Uninstall -and -not $before.Home)

# Windows PowerShell 5.1 runs the install, as on a machine without pwsh.
$arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File',
    $installer, '-Source', $Package, '-Scope', $Scope)
if ($RegisterMicrosoftIds) { $arguments += '-RegisterMicrosoftIds' }
& powershell.exe @arguments
Test-That 'the install succeeds' ($LASTEXITCODE -eq 0)

$bin = Join-Path $root 'bin'
$path = [Environment]::GetEnvironmentVariable('Path', $target)
Test-That "bin is on the $target PATH" (
    @($path -split ';') -contains $bin)
Test-That 'WFC_HOME is the install folder' (
    [Environment]::GetEnvironmentVariable('WFC_HOME', $target) -eq $root)

$shell = New-Object -ComObject WScript.Shell
$prompt = Join-Path $menu 'WFC Command Prompt.lnk'
$editor = Join-Path $menu 'WFC Editor.lnk'
Test-That 'Start menu: WFC Command Prompt' (Test-Path -LiteralPath $prompt)
Test-That 'Start menu: WFC Editor' (Test-Path -LiteralPath $editor)
if (Test-Path -LiteralPath $editor) {
    Test-That 'the WFC Editor shortcut opens the installed editor' (
        $shell.CreateShortcut($editor).TargetPath -eq (
            Join-Path $bin 'wfceditor.exe'))
}
if (Test-Path -LiteralPath $prompt) {
    Test-That 'the command prompt shortcut runs wfc-prompt.cmd' (
        $shell.CreateShortcut($prompt).Arguments -like '*wfc-prompt.cmd*')
}
$profileFile = Join-Path $fragments 'wfc.json'
Test-That 'Windows Terminal profiles' (Test-Path -LiteralPath $profileFile)
if (Test-Path -LiteralPath $profileFile) {
    $profiles = (Get-Content -Raw -LiteralPath $profileFile |
            ConvertFrom-Json).profiles
    Test-That 'two Windows Terminal profiles' (@($profiles).Count -eq 2)
}

Test-That 'Apps & features entry' (Test-Path -LiteralPath $uninstallKey)
$version = Get-Value $uninstallKey 'DisplayVersion'
Test-That "Apps & features shows a version ($version)" (
    $version -match '^\d+\.\d+\.\d+')
$uninstallString = Get-Value $uninstallKey 'UninstallString'

$command = Get-Value "$classes\WFC.Project\shell\open\command" '(default)'
Test-That 'the editor opens .vbp files' (
    $command -like "*$(Join-Path $bin 'wfceditor.exe')*")
if (-not $before.Vbp) {
    Test-That '.vbp, which had no program, is WFC.Project' (
        (Get-Value "$classes\.vbp" '(default)') -eq 'WFC.Project')
}

# The wfc package carries the runtime and Gauge; the other controls come in
# packages of their own, with WFC's ProgIDs (WFC.MSComctlLib.ListView ...).
$architecture = Get-NativeArchitecture
$packaged = Join-Path $Package $architecture
if (Test-Path -LiteralPath (Join-Path $packaged 'gauge32.ocx')) {
    $gauge = Get-ProgId 'GaugeLib.'
    $ours = @($gauge.Values | Where-Object { $_ -and $_.StartsWith($root) })
    Test-That 'Gauge is registered from the install folder' ($ours.Count -gt 0)
}
$wfc = Get-ProgId 'WFC.'
$elsewhere = @($wfc.GetEnumerator() | Where-Object {
        $_.Value -and -not $_.Value.StartsWith($root)
    })
Test-That 'every WFC ProgID leads into the install folder' (
    $elsewhere.Count -eq 0)
foreach ($entry in $elsewhere) {
    Write-Output "     $($entry.Key) -> $($entry.Value)"
}
if ($RegisterMicrosoftIds -and
    (Test-Path -LiteralPath (Join-Path $packaged 'mscomctl.ocx'))) {
    $microsoft = Get-ProgId 'MSComctlLib.'
    $ours = @($microsoft.Values | Where-Object {
            $_ -and $_.StartsWith($root)
        })
    Test-That 'MSComctlLib ProgIDs lead to the installation' (
        $ours.Count -gt 0)
}

# A new process, as from the Start menu: wfc is found on the fresh PATH and
# builds a program that runs on the installed runtime.
$saved = $env:Path
$savedHome = $env:WFC_HOME
try {
    $env:Path = Get-FreshPath
    $env:WFC_HOME = $null
    $found = (Get-Command wfc.exe -ErrorAction SilentlyContinue)
    Test-That 'wfc is found on the PATH of a new process' (
        $found -and $found.Source -eq (Join-Path $bin 'wfc.exe'))
    $out = & cmd.exe /d /c "`"$(Join-Path $bin 'wfc-prompt.cmd')`" < nul"
    Test-That 'the WFC command prompt starts' (
        ($out -join "`n") -match "WFC $([regex]::Escape($version))")
    New-Item -ItemType Directory -Force -Path $Work | Out-Null
    $program = Join-Path $Work 'app.exe'
    & wfc.exe build $Project -o $program --native --link dynamic
    Test-That 'the installed wfc builds a program' ($LASTEXITCODE -eq 0)
    if (Test-Path -LiteralPath $program) {
        $printed = & $program
        Test-That 'the program runs on the installed runtime' (
            ($printed -join "`n") -match 'printed')
    }
    $libs = & wfc.exe libs
    Test-That 'wfc libs sees the installed runtime' (
        ($libs -join "`n") -match 'wfcrt +[0-9.]+ +dynamic')
} finally {
    $env:Path = $saved
    $env:WFC_HOME = $savedHome
}

# The uninstall as Apps & features runs it.
Test-That 'Apps & features has an uninstall command' ([bool]$uninstallString)
if ($uninstallString) {
    & cmd.exe /d /c $uninstallString
    Test-That 'the uninstall succeeds' ($LASTEXITCODE -eq 0)
}
$after = Get-Snapshot
foreach ($name in $before.Keys) {
    Test-That "after the uninstall, $name is as before" (
        "$($after[$name])" -eq "$($before[$name])")
    if ("$($after[$name])" -ne "$($before[$name])") {
        Write-Output "     before: $($before[$name])"
        Write-Output "     after:  $($after[$name])"
    }
}
$left = @(Get-ChildItem -LiteralPath $root -Force -Recurse `
        -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -ne 'Install-Wfc.ps1' })
Test-That 'the install folder is empty but for the uninstall script' (
    $left.Count -eq 0)

if ($failures.Count -gt 0) {
    Write-Output "$($failures.Count) check(s) failed"
    exit 1
}
Write-Output "the $Scope install and uninstall left the machine as it was"
