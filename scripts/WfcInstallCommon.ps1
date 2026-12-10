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

# --- Visual Basic file types ------------------------------------------------

# The Visual Basic file types: extension, WFC's ProgID, description, and
# whether the editor opens them (the others only get their icon).
$script:FileTypes = @(
    @('vbp', 'WFC.Project', 'Visual Basic Project', $true),
    @('vbg', 'WFC.ProjectGroup', 'Visual Basic Project Group', $false),
    @('frm', 'WFC.Form', 'Visual Basic Form', $true),
    @('bas', 'WFC.Module', 'Visual Basic Module', $true),
    @('cls', 'WFC.ClassModule', 'Visual Basic Class Module', $true),
    @('ctl', 'WFC.UserControl', 'Visual Basic User Control', $true),
    @('pag', 'WFC.PropertyPage', 'Visual Basic Property Page', $true),
    @('dsr', 'WFC.Designer', 'Visual Basic Designer', $true),
    @('dob', 'WFC.UserDocument', 'Visual Basic User Document', $true),
    @('frx', 'WFC.FormData', 'Visual Basic Form Binary Data', $false)
)

function Write-RegistryText([string]$Key, [string]$Name, [string]$Text) {
    if (-not (Test-Path -LiteralPath $Key)) {
        New-Item -Path $Key -Force | Out-Null
    }
    Set-ItemProperty -LiteralPath $Key -Name $Name -Value $Text
}

function Get-RegistryText([string]$Key, [string]$Name) {
    $item = Get-Item -LiteralPath $Key -ErrorAction SilentlyContinue
    if (-not $item) { return $null }
    return $item.GetValue($Name)
}

# Explorer reads the associations and their icons again.
function Update-ShellAssociation {
    [CmdletBinding(SupportsShouldProcess)]
    param()
    if (-not $PSCmdlet.ShouldProcess('Explorer', 'Refresh file types')) {
        return
    }
    $declaration = '[DllImport("shell32.dll")] public static extern void ' +
        'SHChangeNotify(int id, uint flags, IntPtr one, IntPtr two);'
    $shell = Add-Type -MemberDefinition $declaration -Name Shell `
        -Namespace Wfc -PassThru
    # SHCNE_ASSOCCHANGED
    $shell::SHChangeNotify(0x08000000, 0, [IntPtr]::Zero, [IntPtr]::Zero)
}

# Registers the editor and the icons for the Visual Basic file types.
# A type that no program has becomes WFC's. One that belongs to another
# program (Visual Basic itself, for example) stays with it: the editor is then
# in its "Open with" menu and can be chosen in Settings > Default apps.
# -Software is the registry key to write below; -Merged is where the types of
# the machine and the user are looked up.
function Register-FileType {
    param(
        [Parameter(Mandatory)][string]$Software,
        [Parameter(Mandatory)][string]$Editor,
        [Parameter(Mandatory)][string]$Icons,
        [string]$Merged = 'Registry::HKEY_CLASSES_ROOT'
    )
    $classes = "$Software\Classes"
    $command = "`"$Editor`" `"%1`""
    $application = "$classes\Applications\wfceditor.exe"
    $capabilities = "$Software\WFC\Editor\Capabilities"
    Write-RegistryText $application 'FriendlyAppName' 'WFC Editor'
    Write-RegistryText "$application\shell\open\command" '(default)' $command
    Write-RegistryText $capabilities 'ApplicationName' 'WFC Editor'
    Write-RegistryText $capabilities 'ApplicationDescription' `
        'Edits, runs and builds Visual Basic 6 projects'
    foreach ($type in $script:FileTypes) {
        $extension, $class, $description, $opens = $type
        $key = "$classes\$class"
        Write-RegistryText $key '(default)' $description
        Write-RegistryText "$key\DefaultIcon" '(default)' `
            (Join-Path $Icons "$extension.ico")
        $owner = Get-RegistryText "$Merged\.$extension" ''
        if ($owner -and -not (Test-Path -LiteralPath "$Merged\$owner")) {
            $owner = $null  # left behind by a program that was removed
        }
        if (-not $owner) {
            Write-RegistryText "$classes\.$extension" '(default)' $class
        }
        if (-not $opens) { continue }
        Write-RegistryText "$key\shell\open\command" '(default)' $command
        Write-RegistryText "$classes\.$extension\OpenWithProgids" $class ''
        Write-RegistryText "$application\SupportedTypes" ".$extension" ''
        Write-RegistryText "$capabilities\FileAssociations" ".$extension" $class
        if ($owner -and $owner -ne $class) {
            Write-Output (".$extension stays with $owner; WFC Editor is in " +
                'its "Open with" menu')
        }
    }
    Write-RegistryText "$Software\RegisteredApplications" 'WFC Editor' `
        ($capabilities -replace '^[^\\]*\\', '')
}

# Takes back what Register-FileType wrote.
function Unregister-FileType {
    param([Parameter(Mandatory)][string]$Software)
    $classes = "$Software\Classes"
    foreach ($type in $script:FileTypes) {
        $extension, $class = $type[0, 1]
        $key = "$classes\.$extension"
        if ((Get-RegistryText $key '') -eq $class) {
            # Remove-ItemProperty does not find a default value.
            $writable = (Get-Item -LiteralPath $key).OpenSubKey('', $true)
            $writable.DeleteValue('')
            $writable.Dispose()
        }
        if (Test-Path -LiteralPath "$key\OpenWithProgids") {
            Remove-ItemProperty -LiteralPath "$key\OpenWithProgids" `
                -Name $class -ErrorAction SilentlyContinue
        }
        # The keys of the extension go when nothing else is in them.
        foreach ($part in "$key\OpenWithProgids", $key) {
            $item = Get-Item -LiteralPath $part -ErrorAction SilentlyContinue
            if ($item -and $item.ValueCount -eq 0 -and
                $item.SubKeyCount -eq 0) {
                Remove-Item -LiteralPath $part
            }
        }
        if (Test-Path -LiteralPath "$classes\$class") {
            Remove-Item -LiteralPath "$classes\$class" -Recurse
        }
    }
    foreach ($key in "$classes\Applications\wfceditor.exe",
        "$Software\WFC\Editor") {
        if (Test-Path -LiteralPath $key) {
            Remove-Item -LiteralPath $key -Recurse
        }
    }
    $item = Get-Item -LiteralPath "$Software\WFC" -ErrorAction SilentlyContinue
    if ($item -and $item.ValueCount -eq 0 -and $item.SubKeyCount -eq 0) {
        Remove-Item -LiteralPath "$Software\WFC"
    }
    if (Test-Path -LiteralPath "$Software\RegisteredApplications") {
        Remove-ItemProperty -LiteralPath "$Software\RegisteredApplications" `
            -Name 'WFC Editor' -ErrorAction SilentlyContinue
    }
}
