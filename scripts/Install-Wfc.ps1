<#
.SYNOPSIS
Installs or removes WFC (the Waughtal Form Compiler) and its libraries.

.DESCRIPTION
Run as an administrator the install is for every user of the machine and goes
to Program Files\WFC; run without administrator rights it is for the current
user only and goes to %LOCALAPPDATA%\Programs\WFC. -Scope overrides the
choice. An installation of WFC 0.8.23 or earlier (C:\wfc, or
C:\wfc\users\<name>) is removed first.

Layout below the root:

  bin\                     wfc.exe, wfcl.exe, wfccom.dll, vb6proj.exe,
                           vb6projw.exe, vb6lint.exe, wfceditor.exe,
                           wfc-prompt.cmd of this
                           machine's architecture; bin\<arch>\ for another
                           architecture installed beside it;
                           bin\linux-<arch>\wfc makes native Linux programs
  lib\<name>\<ver>\<arch>\ the libraries, each in its own versioned folder
                           (wfcrt, msvbvm60, and mscomctl, comdlg32,
                           mswinsck when present)
  icons\                   the icons of the Visual Basic file types
  wfc-vscode.vsix          the VS Code extension
  install.json             what is installed, with versions
  Install-Wfc.ps1          this script, for the uninstall

The install puts bin on the PATH of the machine (or of the user), sets
WFC_HOME, adds the Start menu entries "WFC Editor" and "WFC Command Prompt" (a
console with wfc on the PATH), a Windows Terminal profile, and an Apps &
features entry. The editor opens the Visual Basic file types (.vbp, .frm, .bas,
.cls, .ctl, .pag, .dsr, .dob); a type that already belongs to another program
stays with it and gets the editor in its "Open with" menu.

.PARAMETER Source
The folder of the package: one folder per architecture (x64, x86, arm64)
holding wfc.exe, wfcl.exe, wfccom.dll, wfcrt.dll, msvbvm60.dll and optionally
mscomctl.ocx, comdlg32.ocx and mswinsck.ocx; linux-x64 and linux-arm64 with
the wfc for Linux are optional.

.PARAMETER Scope
Machine (all users, needs administrator rights), User, or Auto (default).

.PARAMETER Root
Overrides the install folder.

.PARAMETER Uninstall
Removes what the install put there.

.PARAMETER RegisterMicrosoftIds
Also registers the controls under the Microsoft ProgIDs and class ids
(MSComctlLib.ListView and so on), so programs that ask for the Microsoft
control get the WFC library. What was registered before is kept and comes back
with the uninstall. Without it only WFC's own ProgIDs (WFC.MSComctlLib.*) are
registered.

.PARAMETER NoRegister
Leaves the libraries unregistered (they are registered with Windows by
default: HKLM for a machine install, HKCU for a user install).

.PARAMETER FilesOnly
Copies the files and writes install.json, but leaves the PATH, WFC_HOME, the
Start menu, Windows Terminal, Apps & features, the file types and the
registration of the libraries alone (for tests).

.EXAMPLE
powershell -NoProfile -File Install-Wfc.ps1 -Source .
#>
[CmdletBinding(SupportsShouldProcess)]
param(
    [string]$Source = '',
    [ValidateSet('Auto', 'Machine', 'User')]
    [string]$Scope = 'Auto',
    [string]$Root,
    [switch]$Uninstall,
    [switch]$RegisterMicrosoftIds,
    [switch]$NoRegister,
    [switch]$FilesOnly
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
# Windows PowerShell 5.1 leaves $PSCommandPath empty in parameter defaults, so
# the folder of this script is taken here.
if (-not $Source) { $Source = $PSScriptRoot }

. (Join-Path $PSScriptRoot 'WfcInstallCommon.ps1')

function Add-PathEntry([string]$Entry, [string]$Target) {
    $current = [Environment]::GetEnvironmentVariable('Path', $Target)
    $parts = @($current -split ';' | Where-Object { $_ -ne '' })
    if ($parts -notcontains $Entry) {
        [Environment]::SetEnvironmentVariable(
            'Path', (($parts + $Entry) -join ';'), $Target)
    }
}

function Remove-PathEntry([string]$Entry, [string]$Target) {
    $current = [Environment]::GetEnvironmentVariable('Path', $Target)
    $parts = @($current -split ';' |
            Where-Object { $_ -ne '' -and $_ -ne $Entry })
    [Environment]::SetEnvironmentVariable('Path', ($parts -join ';'), $Target)
}

$administrator = Test-Administrator
if ($Scope -eq 'Auto') {
    $Scope = if ($administrator) { 'Machine' } else { 'User' }
}
if ($Scope -eq 'Machine' -and -not $administrator -and -not $FilesOnly) {
    throw 'A machine-wide install needs an administrator; use -Scope User.'
}
$target = if ($Scope -eq 'Machine') { 'Machine' } else { 'User' }
$rootGiven = [bool]$Root
if (-not $Root) {
    $Root = Get-DefaultRoot $Scope
}
$bin = Join-Path $Root 'bin'
$prompt = Join-Path $bin 'wfc-prompt.cmd'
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
$software = if ($Scope -eq 'Machine') { 'HKLM:\Software' } else {
    'HKCU:\Software'
}
$uninstallKey = "$software\Microsoft\Windows\CurrentVersion\Uninstall\WFC"
$editor = Join-Path $bin 'wfceditor.exe'
$icons = Join-Path $Root 'icons'
$extensionPackage = Join-Path $Root 'wfc-vscode.vsix'

# What the install adds outside the root: the PATH, WFC_HOME, the Start menu
# shortcuts, the Visual Basic file types, a Windows Terminal profile and the
# Apps & features entry.
function Register-Integration([string]$Version) {
    Add-PathEntry $bin $target
    [Environment]::SetEnvironmentVariable('WFC_HOME', $Root, $target)

    New-Item -ItemType Directory -Force -Path $menu | Out-Null
    $shell = New-Object -ComObject WScript.Shell
    $link = $shell.CreateShortcut((Join-Path $menu 'WFC Command Prompt.lnk'))
    $link.TargetPath = "$env:SystemRoot\System32\cmd.exe"
    $link.Arguments = "/k `"$prompt`""
    $link.WorkingDirectory = $env:USERPROFILE
    $link.Description = 'A command prompt with wfc on the PATH'
    $link.Save()
    if (Test-Path -LiteralPath $editor) {
        $link = $shell.CreateShortcut((Join-Path $menu 'WFC Editor.lnk'))
        $link.TargetPath = $editor
        $link.WorkingDirectory = $env:USERPROFILE
        $link.Description = 'Edits, runs and builds Visual Basic 6 projects'
        $link.Save()
        if (Test-Path -LiteralPath $icons) {
            Register-FileType -Software $software -Editor $editor -Icons $icons
            Update-ShellAssociation
        }
    }

    New-Item -ItemType Directory -Force -Path $fragments | Out-Null
    # The PowerShell profile has wfc on the PATH and tab completion for it.
    $session = "`$env:WFC_HOME='$Root'; `$env:Path='$bin;'+`$env:Path; " +
        'wfc completion powershell | Out-String | Invoke-Expression; ' +
        'wfc version'
    $profileJson = [ordered]@{
        profiles = @(
            [ordered]@{
                name = 'WFC'
                commandline = "cmd.exe /k `"$prompt`""
                startingDirectory = '%USERPROFILE%'
            }
            [ordered]@{
                name = 'WFC PowerShell'
                commandline = 'powershell.exe -NoLogo -NoExit -Command ' +
                    "`"$session`""
                startingDirectory = '%USERPROFILE%'
            }
        )
    } | ConvertTo-Json -Depth 4
    [IO.File]::WriteAllText((Join-Path $fragments 'wfc.json'), $profileJson,
        (New-Object Text.UTF8Encoding $false))

    $script = Join-Path $Root 'Install-Wfc.ps1'
    New-Item -Path $uninstallKey -Force | Out-Null
    $properties = @{
        DisplayName = 'WFC (Waughtal Form Compiler)'
        DisplayVersion = $Version
        Publisher = 'Waughtal'
        InstallLocation = $Root
        UninstallString = 'powershell -NoProfile -ExecutionPolicy Bypass ' +
            "-File `"$script`" -Uninstall -Scope $Scope"
        NoModify = 1
        NoRepair = 1
    }
    foreach ($key in $properties.Keys) {
        Set-ItemProperty -Path $uninstallKey -Name $key `
            -Value $properties[$key]
    }
}

# The DLLs of the libraries that register with Windows, from entries of
# "<library> <architecture>" names and version values (install.json).
function Get-RegisteredFile([object[]]$Entries) {
    $files = @()
    foreach ($entry in $Entries) {
        $library, $architecture = $entry.Name -split ' '
        if ($script:RegisteredLibraries -notcontains $library) { continue }
        $folder = "lib\$library\$($entry.Value)\$architecture"
        $files += [pscustomobject]@{
            Path = Join-Path $Root "$folder\$(Get-LibraryFile $library)"
            Architecture = $architecture
        }
    }
    return $files
}

function Unregister-InstalledLibrary {
    $record = Join-Path $Root 'install.json'
    if (-not (Test-Path -LiteralPath $record)) { return }
    $data = Get-Content -Raw -LiteralPath $record | ConvertFrom-Json
    $entries = @($data.libraries.PSObject.Properties)
    foreach ($file in Get-RegisteredFile $entries) {
        if (Test-Path -LiteralPath $file.Path) {
            Invoke-LibraryRegistration -Dll $file.Path `
                -Architecture $file.Architecture -Scope $Scope -Unregister
        }
    }
}

if ($Uninstall) {
    if (-not $PSCmdlet.ShouldProcess($Root, 'Remove WFC')) { return }
    if (-not $FilesOnly -and -not $NoRegister) {
        Unregister-InstalledLibrary
    }
    if (-not $FilesOnly) {
        Unregister-FileType -Software $software
        Update-ShellAssociation
        Remove-PathEntry $bin $target
        [Environment]::SetEnvironmentVariable('WFC_HOME', $null, $target)
        foreach ($path in @($menu, $fragments, $uninstallKey)) {
            if (Test-Path -LiteralPath $path) {
                Remove-Item -LiteralPath $path -Recurse -Force
            }
        }
    }
    if (Test-Path -LiteralPath $Root) {
        # The running script lives in the root: leave it for the last.
        Get-ChildItem -LiteralPath $Root -Force |
            Where-Object { $_.Name -ne 'Install-Wfc.ps1' } |
            Remove-Item -Recurse -Force
        Write-Output "Removed WFC from $Root"
    }
    return
}

$architectures = @(
    'x64', 'x86', 'arm64' |
        Where-Object { Test-Path (Join-Path $Source "$_\wfc.exe") }
)
if ($architectures.Count -eq 0) {
    throw "No wfc.exe for any architecture below $Source."
}
# This machine's architecture goes straight into bin; another one goes to
# bin\<arch>, unless bin has no wfc.exe yet.
$machine = Get-NativeArchitecture
$native = if ($architectures -contains $machine) { $machine } else {
    $architectures[0]
}
$intoBin = $native -eq $machine -or
    -not (Test-Path -LiteralPath (Join-Path $bin 'wfc.exe'))
if (-not $PSCmdlet.ShouldProcess($Root, "Install WFC ($Scope)")) { return }

# WFC 0.8.23 and earlier installed below C:\wfc: remove that installation
# (its PATH entry, WFC_HOME, Start menu, registrations and files) with its own
# script, then install here. The library packages installed there move here
# first: WPM still counts them as installed and would not install them again.
$carried = [ordered]@{}
$legacy = Get-LegacyRoot $Scope
$legacyScript = Join-Path $legacy 'Install-Wfc.ps1'
if (-not $rootGiven -and -not $FilesOnly -and $legacy -ne $Root -and
    (Test-Path -LiteralPath (Join-Path $legacy 'install.json')) -and
    (Test-Path -LiteralPath $legacyScript)) {
    $legacyRecord = Get-Content -Raw -LiteralPath (
        Join-Path $legacy 'install.json') | ConvertFrom-Json
    $recorded = $legacyRecord.PSObject.Properties['libraries']
    if ($recorded -and $recorded.Value) {
        foreach ($property in $recorded.Value.PSObject.Properties) {
            $library, $architecture = $property.Name -split ' '
            if ($library -eq 'wfcrt') { continue }
            $from = Join-Path $legacy `
                "lib\$library\$($property.Value)\$architecture"
            if (-not (Test-Path -LiteralPath $from)) { continue }
            $to = Join-Path $Root "lib\$library\$($property.Value)"
            New-Item -ItemType Directory -Force -Path $to | Out-Null
            Copy-Item -LiteralPath $from -Destination $to -Recurse -Force
            $carried[$property.Name] = $property.Value
        }
    }
    Write-Output ("Moving $($carried.Count) libraries from $legacy and " +
        'removing the earlier installation there')
    # -Source too: that script's default for it fails in Windows PowerShell.
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $legacyScript `
        -Uninstall -Scope $Scope -Root $legacy -Source $legacy
    if ($LASTEXITCODE -ne 0) {
        throw "Could not remove the earlier installation at $legacy."
    }
    Remove-Item -LiteralPath $legacyScript -Force -ErrorAction SilentlyContinue
    if (-not (Get-ChildItem -LiteralPath $legacy -Force)) {
        Remove-Item -LiteralPath $legacy -Force
    }
}

$libraries = [ordered]@{}
foreach ($architecture in $architectures) {
    $from = Join-Path $Source $architecture
    $archBin = if ($architecture -eq $native -and $intoBin) { $bin } else {
        Join-Path $bin $architecture
    }
    New-Item -ItemType Directory -Force -Path $archBin | Out-Null
    if ($archBin -eq $bin) {
        # Earlier versions kept a second copy in bin\<arch>.
        $copy = Join-Path $bin $architecture
        if (Test-Path -LiteralPath $copy) {
            Remove-Item -LiteralPath $copy -Recurse -Force
        }
    }
    foreach ($name in 'wfc.exe', 'wfcl.exe') {
        Copy-Item -LiteralPath (Join-Path $from $name) -Destination $archBin `
            -Force
    }
    # wfccom.dll becomes the DLLs that programs of other makers load; packages
    # before it do not have it.
    foreach ($name in 'wfccom.dll', 'vb6proj.exe', 'vb6projw.exe',
        'vb6lint.exe', 'wfceditor.exe') {
        $file = Join-Path $from $name
        if (Test-Path -LiteralPath $file -PathType Leaf) {
            Copy-Item -LiteralPath $file -Destination $archBin -Force
        }
    }
    # The small runtime for programs for Windows 2000 (x86, whatever the
    # architecture of this wfc).
    if (Test-Path -LiteralPath (Join-Path $from 'wfcw2k.exe')) {
        Copy-Item -LiteralPath (Join-Path $from 'wfcw2k.exe') `
            -Destination $archBin -Force
    }
    foreach ($library in 'wfcrt', 'wfcvbrun', 'wfcmscomctl', 'wfcmscomctl2',
        'wfccomdlg32', 'wfcmswinsck', 'wfcadodb', 'wfcgauge32') {
        $file = Join-Path $from (Get-LibraryFile $library)
        if (-not (Test-Path -LiteralPath $file)) { continue }
        $libraryVersion = Get-LibraryVersion $file
        $folder = Join-Path $Root "lib\$library\$libraryVersion\$architecture"
        New-Item -ItemType Directory -Force -Path $folder | Out-Null
        Copy-Item -LiteralPath $file -Destination $folder -Force
        $libraries["$library $architecture"] = $libraryVersion
    }
}
# The runtimes of native Linux programs (wfc build --target linux-x64).
foreach ($name in 'linux-x64', 'linux-arm64') {
    $file = Join-Path (Join-Path $Source $name) 'wfc'
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { continue }
    $folder = Join-Path $bin $name
    New-Item -ItemType Directory -Force -Path $folder | Out-Null
    Copy-Item -LiteralPath $file -Destination $folder -Force
}
$version = '0.0.0'
if ($libraries.Contains("wfcrt $native")) {
    $version = $libraries["wfcrt $native"]
}
$promptText = @(
    '@echo off'
    'set "WFC_HOME=%~dp0.."'
    'set "PATH=%~dp0;%PATH%"'
    'title WFC command prompt'
    'prompt $E[36mwfc$E[0m $P$G'
    "echo WFC $version - type 'wfc help' for usage"
    'cmd /k'
)
Set-Content -LiteralPath $prompt -Value $promptText -Encoding ascii
if ($PSCommandPath -ne (Join-Path $Root 'Install-Wfc.ps1')) {
    # The uninstall runs from the root: it needs the shared helpers too.
    foreach ($name in 'Install-Wfc.ps1', 'WfcInstallCommon.ps1') {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) `
            -Destination (Join-Path $Root $name) -Force
    }
}
$from = Join-Path $Source 'icons'
if ((Test-Path -LiteralPath $from) -and $from -ne $icons) {
    New-Item -ItemType Directory -Force -Path $icons | Out-Null
    Copy-Item -Path (Join-Path $from '*.ico') -Destination $icons -Force
}
$from = Join-Path $Source 'wfc-vscode.vsix'
if ((Test-Path -LiteralPath $from) -and $from -ne $extensionPackage) {
    Copy-Item -LiteralPath $from -Destination $extensionPackage -Force
}
# Keep what other packages recorded: the library packages WPM installs before
# wfc (its dependencies) and the wfc package of another architecture.
$recordPath = Join-Path $Root 'install.json'
if (Test-Path -LiteralPath $recordPath) {
    $earlier = Get-Content -Raw -LiteralPath $recordPath | ConvertFrom-Json
    $recorded = $earlier.PSObject.Properties['libraries']
    if ($recorded -and $recorded.Value) {
        foreach ($property in $recorded.Value.PSObject.Properties) {
            if (-not $libraries.Contains($property.Name)) {
                $libraries[$property.Name] = $property.Value
            }
        }
    }
    $recorded = $earlier.PSObject.Properties['architectures']
    if ($recorded) {
        $architectures = @(@($architectures) + @($recorded.Value) |
                Where-Object { $_ } | Select-Object -Unique)
    }
}
foreach ($name in $carried.Keys) {
    if (-not $libraries.Contains($name)) {
        $libraries[$name] = $carried[$name]
    }
}
# Every library of the installation is registered here, the ones the library
# packages installed too: removing an earlier installation unregisters them.
if (-not $FilesOnly) {
    Register-Integration $version
    if (-not $NoRegister) {
        $entries = @($libraries.GetEnumerator() | ForEach-Object {
                [pscustomobject]@{ Name = $_.Key; Value = $_.Value }
            })
        foreach ($file in Get-RegisteredFile $entries) {
            Invoke-LibraryRegistration -Dll $file.Path `
                -Architecture $file.Architecture -Scope $Scope `
                -MicrosoftIds:$RegisterMicrosoftIds
        }
    }
}

$record = [ordered]@{
    version = $version
    scope = $Scope
    root = $Root
    architectures = $architectures
    libraries = $libraries
}
# UTF-8 without a byte order mark, whatever the PowerShell edition.
[IO.File]::WriteAllText((Join-Path $Root 'install.json'),
    ($record | ConvertTo-Json -Depth 4), (New-Object Text.UTF8Encoding $false))
Write-Output "Installed WFC $version for $Scope at $Root"
if (Test-Path -LiteralPath $extensionPackage) {
    Write-Output ('VS Code extension: code --install-extension ' +
        "`"$extensionPackage`"")
}
