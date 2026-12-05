# Helpers shared by Install-Wfc.ps1 and Install-WfcLibrary.ps1; dot-sourced.
# Compatible with Windows PowerShell 5.1.

function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = [Security.Principal.WindowsPrincipal]::new($identity)
    return $principal.IsInRole(
        [Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Get-NativeArchitecture {
    $machine = $env:PROCESSOR_ARCHITEW6432
    if (-not $machine) { $machine = $env:PROCESSOR_ARCHITECTURE }
    switch ($machine) {
        'ARM64' { return 'arm64' }
        'AMD64' { return 'x64' }
        default { return 'x86' }
    }
}

# Where WFC installs when no root is given: Program Files for every user of
# the machine, the user's own Programs folder for one user.
function Get-DefaultRoot([string]$Scope) {
    if ($Scope -eq 'Machine') {
        $programs = $env:ProgramW6432
        if (-not $programs) { $programs = $env:ProgramFiles }
        return Join-Path $programs 'WFC'
    }
    return Join-Path $env:LOCALAPPDATA 'Programs\WFC'
}

# The roots of WFC 0.8.23 and earlier, which installed below C:\wfc.
function Get-LegacyRoot([string]$Scope) {
    if ($Scope -eq 'Machine') { return 'C:\wfc' }
    return "C:\wfc\users\$env:USERNAME"
}

function Test-LegacyRoot([string]$Path) {
    if (-not $Path) { return $false }
    $full = $Path.TrimEnd('\')
    return $full -ieq 'C:\wfc' -or $full -like 'C:\wfc\users\*'
}

function Get-LibraryVersion([string]$Path) {
    $info = (Get-Item -LiteralPath $Path).VersionInfo
    return "$($info.FileMajorPart).$($info.FileMinorPart)." +
        "$($info.FileBuildPart)"
}

# The libraries that register with Windows (they export DllRegisterServer).
$script:RegisteredLibraries = @(
    'wfcvbrun', 'wfcmscomctl', 'wfcmscomctl2', 'wfccomdlg32', 'wfcmswinsck',
    'wfcadodb', 'wfcgauge32'
)

# The file each library is built as: the name of the Microsoft original it
# replaces (wfcrt is the WFC runtime and has no original).
$script:LibraryFiles = @{
    wfcrt = 'wfcrt.dll'
    wfcvbrun = 'msvbvm60.dll'
    wfcmscomctl = 'mscomctl.ocx'
    wfcmscomctl2 = 'mscomct2.ocx'
    wfccomdlg32 = 'comdlg32.ocx'
    wfcmswinsck = 'mswinsck.ocx'
    wfcadodb = 'msado15.dll'
    wfcgauge32 = 'gauge32.ocx'
}

function Get-LibraryFile([string]$Library) {
    return $script:LibraryFiles[$Library]
}

# The regsvr32 that loads a library of the given architecture, or $null when
# this machine cannot run it.
function Get-Regsvr32([string]$Architecture) {
    $native = Get-NativeArchitecture
    if ($Architecture -eq 'x86' -and $native -ne 'x86') {
        return Join-Path $env:SystemRoot 'SysWOW64\regsvr32.exe'
    }
    if ($Architecture -eq $native) {
        return Join-Path $env:SystemRoot 'System32\regsvr32.exe'
    }
    return $null
}

# Registers (or unregisters) one library DLL with Windows. The scope picks the
# registry (Machine: HKLM, User: HKCU); MicrosoftIds also serves the
# Microsoft ProgIDs and class ids of the controls.
function Invoke-LibraryRegistration {
    param(
        [Parameter(Mandatory)][string]$Dll,
        [Parameter(Mandatory)][string]$Architecture,
        [Parameter(Mandatory)][string]$Scope,
        [switch]$MicrosoftIds,
        [switch]$Unregister
    )
    $regsvr32 = Get-Regsvr32 $Architecture
    if (-not $regsvr32) {
        Write-Warning ("Cannot register the $Architecture library " +
            "$(Split-Path -Leaf $Dll) on this machine.")
        return
    }
    $names = 'WFC_REGISTER_SCOPE', 'WFC_REGISTER_MICROSOFT_IDS'
    $saved = @{}
    foreach ($name in $names) {
        $saved[$name] = [Environment]::GetEnvironmentVariable($name)
    }
    try {
        $env:WFC_REGISTER_SCOPE = if ($Scope -eq 'Machine') {
            'machine'
        } else {
            'user'
        }
        $env:WFC_REGISTER_MICROSOFT_IDS = if ($MicrosoftIds) {
            '1'
        } else {
            '0'
        }
        $arguments = @('/s')
        if ($Unregister) { $arguments += '/u' }
        if ($Scope -eq 'User' -and
            (Split-Path -Leaf $Dll) -ieq $script:LibraryFiles.wfcgauge32) {
            $arguments += '/n', '/i:user'
        }
        $arguments += "`"$Dll`""
        $process = Start-Process -FilePath $regsvr32 `
            -ArgumentList $arguments -Wait -PassThru -NoNewWindow
        if ($process.ExitCode -ne 0) {
            Write-Warning ("regsvr32 failed for $Dll (exit " +
                "$($process.ExitCode)).")
        }
    } finally {
        foreach ($name in $names) {
            [Environment]::SetEnvironmentVariable($name, $saved[$name])
        }
    }
}
