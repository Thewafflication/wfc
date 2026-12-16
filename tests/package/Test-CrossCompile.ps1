<#
.SYNOPSIS
wfc build --target writes a program for another architecture than its own.

.DESCRIPTION
The program of another architecture is a copy of that architecture's wfc.exe
(static) or wfcl.exe (dynamic) with the machine code of that architecture.
This test runs on one machine, so the "other" runtime is a copy of this
build's own files whose PE header names the other machine: the test checks
which files wfc picks and what it writes (the machine of the program, of its
code DLL and of the compiled image), not that the program runs. CI runs the
real cross-compiled programs (build.yml, the cross-compile job).

Windows PowerShell 5.1 compatible.
#>
param(
    [Parameter(Mandatory)] [string] $Wfc,
    [Parameter(Mandatory)] [string] $Project,
    [Parameter(Mandatory)] [string] $Work
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$machines = @{ x86 = 0x014C; x64 = 0x8664; arm64 = 0xAA64 }
$imageArchitectures = @{ x86 = 0; x64 = 1; arm64 = 2 }
$failures = New-Object System.Collections.Generic.List[string]

function Fail([string] $message) {
    $failures.Add($message)
    Write-Output "FAIL: $message"
}

function Invoke-Wfc([string[]] $arguments, [hashtable] $environment = @{}) {
    $saved = @{}
    foreach ($name in $environment.Keys) {
        $saved[$name] = [Environment]::GetEnvironmentVariable($name)
        [Environment]::SetEnvironmentVariable($name, $environment[$name])
    }
    try {
        $out = Join-Path $Work 'stdout.txt'
        $err = Join-Path $Work 'stderr.txt'
        $process = Start-Process -FilePath $Wfc -ArgumentList (
            $arguments | ForEach-Object { '"' + $_ + '"' }) -NoNewWindow `
            -Wait -PassThru -RedirectStandardOutput $out `
            -RedirectStandardError $err
        [pscustomobject]@{
            Code = $process.ExitCode
            Out = [IO.File]::ReadAllText($out)
            Err = [IO.File]::ReadAllText($err)
        }
    } finally {
        foreach ($name in $saved.Keys) {
            [Environment]::SetEnvironmentVariable($name, $saved[$name])
        }
    }
}

function Get-PeMachine([byte[]] $bytes, [int] $start = 0) {
    $pe = [BitConverter]::ToInt32($bytes, $start + 0x3C)
    [BitConverter]::ToUInt16($bytes, $start + $pe + 4)
}

function Get-FileMachine([string] $path) {
    $stream = [IO.File]::OpenRead($path)
    try {
        $head = New-Object byte[] 4096
        [void] $stream.Read($head, 0, $head.Length)
        Get-PeMachine $head
    } finally {
        $stream.Dispose()
    }
}

function Set-FileMachine([string] $path, [int] $machine) {
    $bytes = [IO.File]::ReadAllBytes($path)
    $pe = [BitConverter]::ToInt32($bytes, 0x3C)
    $bytes[$pe + 4] = [byte] ($machine -band 0xFF)
    $bytes[$pe + 5] = [byte] (($machine -shr 8) -band 0xFF)
    [IO.File]::WriteAllBytes($path, $bytes)
}

# The files the packaged program carries (wfc::package::build): a footer
# "WFCPKG01" + payload size, the payload ending before it.
function Get-PackagedFiles([string] $path) {
    $stream = [IO.File]::OpenRead($path)
    try {
        $reader = New-Object IO.BinaryReader $stream
        [void] $stream.Seek(-16, [IO.SeekOrigin]::End)
        $magic = [Text.Encoding]::ASCII.GetString($reader.ReadBytes(8))
        if ($magic -ne 'WFCPKG01') { throw "$path is not a packaged program" }
        $size = $reader.ReadInt64()
        [void] $stream.Seek(-16 - $size, [IO.SeekOrigin]::End)
        $text = { [Text.Encoding]::UTF8.GetString(
                $reader.ReadBytes($reader.ReadInt32())) }
        [void] $reader.ReadInt32()  # payload version
        $options = $reader.ReadInt32()
        for ($i = 0; $i -lt $options; ++$i) { [void] (& $text) }
        [void] (& $text)  # the project's file name
        $count = $reader.ReadInt32()
        $files = @{}
        for ($i = 0; $i -lt $count; ++$i) {
            $name = & $text
            $length = $reader.ReadInt64()
            $files[$name] = $reader.ReadBytes([int] $length)
        }
        $files
    } finally {
        $stream.Dispose()
    }
}

# Checks a program built for `$architecture`.
function Test-Program([string] $path, [string] $architecture,
    [bool] $native = $true) {
    if (-not (Test-Path -LiteralPath $path)) {
        Fail "$path was not written"
        return
    }
    $machine = Get-FileMachine $path
    if ($machine -ne $machines[$architecture]) {
        Fail ("{0}: machine 0x{1:X4}, expected {2}" -f $path, $machine,
            $architecture)
    }
    if (-not $native) { return }
    $files = Get-PackagedFiles $path
    $image = $files['__wfc_native.bin']
    if ($null -eq $image) {
        Fail "$path carries no compiled image"
    } else {
        $made = [Text.Encoding]::ASCII.GetString($image, 0, 8)
        $imageArchitecture = [BitConverter]::ToInt32($image, 12)
        if ($made -ne 'WFCNATIV' -or
            $imageArchitecture -ne $imageArchitectures[$architecture]) {
            Fail "${path}: the image is for architecture $imageArchitecture"
        }
    }
    $code = $files['__wfc_code.dll']
    if ($null -eq $code) {
        Fail "$path carries no code DLL"
    } elseif ((Get-PeMachine $code) -ne $machines[$architecture]) {
        Fail "${path}: the code DLL is not $architecture"
    }
}

if (Test-Path -LiteralPath $Work) {
    Remove-Item -LiteralPath $Work -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $Work | Out-Null
$Work = (Resolve-Path -LiteralPath $Work).Path
$bin = Split-Path -Parent $Wfc

$environmentText = (Invoke-Wfc @('env')).Out
if ($environmentText -notmatch 'architecture\s+(\w+)') {
    throw "wfc env names no architecture:`n$environmentText"
}
$hostArchitecture = $Matches[1]
# A 64-bit architecture other than this wfc's: its PE32+ header stays
# consistent when only the machine changes.
$other = if ($hostArchitecture -eq 'x64') { 'arm64' } else { 'x64' }
Write-Output "host $hostArchitecture, cross-compiling for $other"

# Every back end compiles the project, whatever this wfc runs on.
foreach ($architecture in 'x86', 'x64', 'arm64') {
    $result = Invoke-Wfc @('check', $Project, '--target', $architecture)
    if ($result.Code -ne 0 -or $result.Out -notmatch 'ok') {
        Fail "check --target $architecture ($($result.Code)): $($result.Err)"
    }
}

# The runtime of the other architecture.
$runtime = Join-Path $Work 'runtime'
$otherFolder = Join-Path $runtime $other
New-Item -ItemType Directory -Force -Path $otherFolder | Out-Null
foreach ($name in 'wfc.exe', 'wfcl.exe', 'wfcrt.dll', 'wfccom.dll') {
    Copy-Item -LiteralPath (Join-Path $bin $name) -Destination $otherFolder
    Set-FileMachine (Join-Path $otherFolder $name) $machines[$other]
}
$nowhere = @{ WFC_HOME = (Join-Path $Work 'nowhere') }

# Static: a copy of the other architecture's wfc.exe.
$static = Join-Path $Work 'static\app.exe'
New-Item -ItemType Directory -Force -Path (Split-Path $static) | Out-Null
$result = Invoke-Wfc @('build', $Project, '-o', $static, '--native',
    '--target', $other, '--runtime', $runtime) $nowhere
if ($result.Code -ne 0) {
    Fail "static build for $other ($($result.Code)): $($result.Err)"
} else {
    Test-Program $static $other
}

# Dynamic, with the runtime library beside it (--runtime names the folder
# of that architecture itself).
$dynamic = Join-Path $Work 'dynamic\app.exe'
New-Item -ItemType Directory -Force -Path (Split-Path $dynamic) | Out-Null
$result = Invoke-Wfc @('build', $Project, '-o', $dynamic, '--native',
    '--target', $other, '--runtime', $otherFolder, '--link', 'dynamic',
    '--bundle') $nowhere
if ($result.Code -ne 0) {
    Fail "dynamic build for $other ($($result.Code)): $($result.Err)"
} else {
    Test-Program $dynamic $other
    $library = Join-Path (Split-Path $dynamic) 'wfcrt.dll'
    if (-not (Test-Path -LiteralPath $library) -or
        (Get-FileMachine $library) -ne $machines[$other]) {
        Fail "--bundle did not copy the $other wfcrt.dll"
    }
}

# An ActiveX DLL (ADR-0015), linked both ways.
$shop = Join-Path $PSScriptRoot '..\fixtures\activex\shop\Shop.vbp'
foreach ($link in 'static', 'dynamic') {
    $dll = Join-Path $Work "dll-$link\Shop.dll"
    New-Item -ItemType Directory -Force -Path (Split-Path $dll) | Out-Null
    $result = Invoke-Wfc @('build', $shop, '-o', $dll, '--target', $other,
        '--runtime', $runtime, '--link', $link) $nowhere
    if ($result.Code -ne 0) {
        Fail "$link DLL for $other ($($result.Code)): $($result.Err)"
    } elseif ((Get-FileMachine $dll) -ne $machines[$other]) {
        Fail "the $link DLL is not $other"
    }
}

# An installation with the other architecture in bin\<arch> (as
# Install-Wfc.ps1 lays it out) needs no --runtime.
$installed = Join-Path $Work 'installed'
New-Item -ItemType Directory -Force -Path (Join-Path $installed 'bin') |
    Out-Null
Copy-Item -LiteralPath $Wfc -Destination (Join-Path $installed 'bin')
Copy-Item -LiteralPath $otherFolder -Destination (Join-Path $installed 'bin') `
    -Recurse
$fromInstall = Join-Path $Work 'from-install\app.exe'
New-Item -ItemType Directory -Force -Path (Split-Path $fromInstall) | Out-Null
$result = Invoke-Wfc @('build', $Project, '-o', $fromInstall, '--native',
    '--target', $other) @{ WFC_HOME = $installed }
if ($result.Code -ne 0) {
    Fail "build from the installation ($($result.Code)): $($result.Err)"
} else {
    Test-Program $fromInstall $other
}
$listed = (Invoke-Wfc @('env') @{ WFC_HOME = $installed }).Out
if ($listed -notmatch "(?m)^\s+$other\s+.*bin\\$other\\wfc\.exe") {
    Fail "wfc env does not list the installed $other runtime:`n$listed"
}

# The project names its architecture: WfcTarget=.
$copy = Join-Path $Work 'project'
Copy-Item -LiteralPath (Split-Path -Parent $Project) -Destination $copy `
    -Recurse
$copyProject = Join-Path $copy (Split-Path -Leaf $Project)
Add-Content -LiteralPath $copyProject -Value "WfcTarget=$other"
$fromProject = Join-Path $Work 'from-project\app.exe'
New-Item -ItemType Directory -Force -Path (Split-Path $fromProject) | Out-Null
$result = Invoke-Wfc @('build', $copyProject, '-o', $fromProject,
    '--runtime', $runtime) $nowhere
if ($result.Code -ne 0) {
    Fail "WfcTarget build ($($result.Code)): $($result.Err)"
} else {
    Test-Program $fromProject $other
}
# --target wins over WfcTarget=.
$overridden = Join-Path $Work 'overridden\app.exe'
New-Item -ItemType Directory -Force -Path (Split-Path $overridden) | Out-Null
$result = Invoke-Wfc @('build', $copyProject, '-o', $overridden, '--native',
    '--target', 'host') $nowhere
if ($result.Code -ne 0) {
    Fail "--target host over WfcTarget ($($result.Code)): $($result.Err)"
} else {
    Test-Program $overridden $hostArchitecture
}

# The program of this wfc's own architecture, named, still runs.
$own = Join-Path $Work 'own\app.exe'
New-Item -ItemType Directory -Force -Path (Split-Path $own) | Out-Null
$result = Invoke-Wfc @('build', $Project, '-o', $own, '--native',
    '--target', $hostArchitecture)
if ($result.Code -ne 0) {
    Fail "build --target $hostArchitecture ($($result.Code)): $($result.Err)"
} else {
    Test-Program $own $hostArchitecture
    $printed = & $own
    if ($LASTEXITCODE -ne 0 -or "$printed" -notmatch 'printed') {
        Fail "the $hostArchitecture program printed '$printed' ($LASTEXITCODE)"
    }
}

# Mistakes are reported.
$cases = @(
    @{ Name = 'no runtime'; Code = 1
        Matches = "$other wfc\.exe, which was not found"
        Arguments = @('build', $Project, '-o', (Join-Path $Work 'x\app.exe'),
            '--target', $other) },
    @{ Name = 'bad target'; Code = 2; Matches = '--target takes'
        Arguments = @('build', $Project, '-o', (Join-Path $Work 'x\app.exe'),
            '--target', 'sparc') },
    @{ Name = 'run another architecture'; Code = 2
        Matches = "is for 'build' and 'check'"
        Arguments = @($Project, '--target', $other) }
)
foreach ($case in $cases) {
    $result = Invoke-Wfc $case.Arguments $nowhere
    if ($result.Code -ne $case.Code -or $result.Err -notmatch $case.Matches) {
        Fail ("{0}: exit {1}, stderr: {2}" -f $case.Name, $result.Code,
            $result.Err)
    }
}
# A runtime of the wrong machine (this wfc's own, in the other's folder).
$wrong = Join-Path $Work 'wrong'
New-Item -ItemType Directory -Force -Path (Join-Path $wrong $other) | Out-Null
Copy-Item -LiteralPath $Wfc -Destination (Join-Path $wrong $other)
$result = Invoke-Wfc @('build', $Project, '-o', (Join-Path $Work 'x\app.exe'),
    '--target', $other, '--runtime', $wrong) $nowhere
if ($result.Code -ne 1 -or
    $result.Err -notmatch
        "is not an? $other program \(it is $hostArchitecture\)") {
    Fail "wrong machine: exit $($result.Code), stderr: $($result.Err)"
}

if ($failures.Count -gt 0) {
    Write-Output "$($failures.Count) failure(s)"
    exit 1
}
Write-Output 'cross-compile: all checks passed'
