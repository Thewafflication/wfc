<#
.SYNOPSIS
Builds the WFC WPM packages: one per Windows architecture and one for Linux.

.DESCRIPTION
Two stages (see planning/MP-0008-release-plan.md):

  -Collect   Run on each architecture's own machine: copies that
             architecture's Release binaries into out/package-input/<arch>,
             then builds the project tools and runs their smoke tests.

  (default)  Assembles from out/package-input:
               wfc-<arch>-<version>.zip    for each of -Architectures (x86,
                                           x64, arm64): wfc.exe, wfcl.exe,
                                           wfccom.dll, wfcw2k.exe,
                                           wfcrt.dll and the
                                           VB6 project tools in an
                                           <arch> folder, the icons of the
                                           Visual Basic file types, the VS Code
                                           extension (wfc-vscode.vsix),
                                           LICENSE, README.MD and
                                           the install scripts, and for
                                           -LinuxRuntimes the runtimes of
                                           native Linux programs from
                                           out/package-input/linux-native-*
                                           in linux-<arch>; it depends on
                                           the library packages (wfc-vbrun,
                                           wfc-mscomctl, wfc-mscomctl2,
                                           wfc-comdlg32, wfc-mswinsck,
                                           wfc-gauge32) at the
                                           versions in lib/*/VERSION
               wfc-linux-any-<version>.zip for -LinuxArchitectures, from
                                           out/package-input/linux-<arch>
                                           (the Winelib build: wfc.exe.so and
                                           its launcher), LICENSE, README.MD;
                                           with -LinuxRuntimes also the wfc
                                           that needs no Wine

The corpus games and the libraries are packaged and released by their own
repositories (vb6games, wfc-vbrun, wfc-mscomctl, ...).

Nothing is signed unless -SigningKey is given (CI passes the key from the
protected release environment), and nothing is published.

.PARAMETER Version
Package version, for example 0.8.0.

.PARAMETER Collect
Collect stage for one architecture (see -Architectures).

.PARAMETER Architectures
Windows architectures to collect or to package; Collect needs the Release
build (out/build/windows-<arch>-release/Release).

.PARAMETER LinuxArchitectures
Linux architectures for wfc-linux-any; none by default.

.PARAMETER LinuxRuntimes
Architectures (x64, arm64) of the native Linux wfc (ADR-0016) to put into the
packages, so that wfc on Windows makes Linux programs; none by default.

.PARAMETER Wpm
Path of wpm.exe.

.PARAMETER SigningKey
Optional WPM private key file; the packages are unsigned without it.

.PARAMETER InputRoot
Where the collect stage writes and the assemble stage reads.

.PARAMETER Output
Folder for the packages.

.EXAMPLE
pwsh scripts/Build-WpmPackage.ps1 -Collect -Architectures x64
pwsh scripts/Build-WpmPackage.ps1 -Version 0.8.0 -Architectures x64
#>
[CmdletBinding()]
param(
    [string]$Version,
    [switch]$Collect,
    [string[]]$Architectures = @('x64'),
    [string[]]$LinuxArchitectures = @(),
    [string[]]$LinuxRuntimes = @(),
    [string]$Wpm = 'wpm.exe',
    [string]$SigningKey,
    [string]$InputRoot = 'out/package-input',
    [string]$Output = 'out/packages'
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$toolFiles = @(
    'wfc.exe', 'wfcl.exe', 'wfccom.dll', 'wfcw2k.exe', 'wfcrt.dll',
    'msvbvm60.dll',
    'mscomctl.ocx', 'mscomct2.ocx', 'comdlg32.ocx', 'mswinsck.ocx',
    'gauge32.ocx'
)

# What a wfc package carries; the library DLLs come in their own packages.
$requiredPackageFiles = @(
    'wfc.exe', 'wfcl.exe', 'wfccom.dll', 'wfcrt.dll', 'vb6proj.exe',
    'vb6projw.exe', 'vb6lint.exe', 'wfceditor.exe'
)
$libraries = 'vbrun', 'mscomctl', 'mscomctl2', 'comdlg32', 'mswinsck', 'gauge32'

function Get-InputDirectory([string]$Architecture) {
    return Join-Path $root "$InputRoot/$Architecture"
}

function Invoke-Collect([string]$Architecture) {
    $build = Join-Path $root "out/build/windows-$Architecture-release/Release"
    if (-not (Test-Path (Join-Path $build 'wfc.exe'))) {
        throw "No Release wfc.exe for ${Architecture}: $build"
    }
    $target = Get-InputDirectory $Architecture
    if (Test-Path $target) { Remove-Item $target -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $target | Out-Null
    foreach ($name in $toolFiles) {
        if (Test-Path (Join-Path $build $name)) {
            Copy-Item (Join-Path $build $name) $target
        }
    }

    $compiler = Join-Path $build 'wfc.exe'
    foreach ($name in 'vb6proj', 'vb6projw', 'wfceditor') {
        & $compiler build "tools/wfc-editor/$name.vbp" --link dynamic `
            -o (Join-Path $target "$name.exe")
        if ($LASTEXITCODE -ne 0) {
            throw "Could not build $name for $Architecture."
        }
    }

    $lint = Join-Path $target 'vb6lint.exe'
    & $compiler build 'tools/wfc-lint/vb6lint.vbp' --link dynamic --console `
        -o $lint
    if ($LASTEXITCODE -ne 0) {
        throw "Could not build vb6lint for $Architecture."
    }
    $rules = & $lint --rules
    if ($LASTEXITCODE -ne 0 -or -not ($rules -match '^option-explicit ')) {
        throw "Packaged vb6lint failed on $Architecture."
    }

    $tests = Join-Path $root 'tools/wfc-editor/tests/vb6proj'
    foreach ($test in @(
        @{ Tool = 'vb6proj'; Case = 'cases/show-project'; Extension = 'args' }
        @{ Tool = 'vb6projw'; Case = 'release/forms-smoke'; Extension = 'ui' }
    )) {
        $case = $test.Case
        $program = Join-Path $target ($test.Tool + '.exe')
        $scratch = Join-Path $root "out/package-test/$Architecture/$case"
        & cmake "-DPROGRAM=$program" "-DFIXTURES=$tests/fixtures" `
            "-DCASE=$tests/$case.$($test.Extension)" `
            "-DEXPECTED=$tests/$case.expected" "-DSCRATCH=$scratch" `
            -P "$tests/run_vb6proj_case.cmake"
        if ($LASTEXITCODE -ne 0) {
            throw "Packaged $($test.Tool) failed on $Architecture."
        }
    }
    # Drive the editor from its project so WFC supplies the headless UI host.
    $scratch = Join-Path $root "out/package-test/$Architecture/editor"
    & cmake "-DWFC=$compiler" "-DTOOL=$root/tools/wfc-editor/vb6proj.vbp" `
        "-DFORM_PROJECT=$root/tools/wfc-editor/wfceditor.vbp" `
        "-DFIXTURES=$tests/fixtures" "-DCASE=$tests/release/editor-smoke.ui" `
        "-DEXPECTED=$tests/release/editor-smoke.expected" "-DSCRATCH=$scratch" `
        -P "$tests/run_vb6proj_case.cmake"
    if ($LASTEXITCODE -ne 0) {
        throw "The editor smoke test failed on $Architecture."
    }
    # The built editor itself: it must find all it needs in its own file.
    $editor = Start-Process (Join-Path $target 'wfceditor.exe') `
        -ArgumentList '--exit-after', '3000' -PassThru
    if (-not $editor.WaitForExit(60000)) {
        $editor.Kill()
        throw "The packaged editor did not end on $Architecture."
    }
    if ($editor.ExitCode -ne 0) {
        $code = $editor.ExitCode
        throw "The packaged editor failed on ${Architecture}: $code."
    }
}

# The wfc for Linux without Wine, one folder per architecture as wfc looks for
# them (linux-x64, linux-arm64).
function Copy-LinuxRuntime([string]$Directory) {
    foreach ($architecture in $LinuxRuntimes) {
        $collected = Get-InputDirectory "linux-native-$architecture"
        $file = Join-Path $collected 'wfc'
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
            throw "Missing Linux runtime for ${architecture}: $file"
        }
        $target = Join-Path $Directory "linux-$architecture"
        New-Item -ItemType Directory -Force -Path $target | Out-Null
        Copy-Item -LiteralPath $file -Destination $target
    }
}

function Write-PackageInfo([string]$Directory, [string]$Name,
                           [string]$Description, [string]$Revision,
                           [string]$Architecture = 'any',
                           [string[]]$Depends = @()) {
    New-Item -ItemType Directory -Force `
        -Path (Join-Path $Directory '.wpm') | Out-Null
    @(
        "name=$Name"
        "version=$Version"
        "arch=$Architecture"
        'debug=false'
        "description=$Description"
        'maintainer=Jordan Waughtal'
        'homepage=https://github.com/Thewafflication/wfc'
        'repository=https://github.com/Thewafflication/wfc'
        'license=GPL-3.0-or-later'
        "source-version=$Version"
        "source-revision=$Revision"
        foreach ($dependency in $Depends) { "depends=$dependency" }
    ) | Set-Content (Join-Path $Directory '.wpm/package.txt') -Encoding ascii
}

function Build-Package([string]$Directory, [string]$Name, [string]$Packages,
                       [string]$Architecture = 'any') {
    $arguments = @('build', $Directory, $Packages)
    if ($SigningKey) {
        $arguments += @('--sign', (Resolve-Path $SigningKey).Path)
    }
    & $Wpm @arguments
    if ($LASTEXITCODE -ne 0) { throw "wpm build failed for $Name" }
    $package = Join-Path $Packages "$Name-$Architecture-$Version.zip"
    if (-not (Test-Path $package)) { throw "Missing package: $package" }
    return $package
}

Push-Location $root
try {
    if ($Collect) {
        foreach ($architecture in $Architectures) {
            Invoke-Collect $architecture
        }
        return
    }

    if (-not $Version) { throw 'Assembling needs -Version.' }
    $revision = (git rev-parse HEAD).Trim()
    $staging = Join-Path $root 'out/wpm-staging'
    $packages = Join-Path $root $Output
    if (Test-Path $staging) { Remove-Item $staging -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $staging, $packages | Out-Null

    # Each library at the version this source carries (its submodule).
    $depends = foreach ($library in $libraries) {
        $libraryVersion = (Get-Content "lib/wfc-$library/VERSION" `
                -TotalCount 1).Trim()
        "wfc-$library>=$libraryVersion"
    }

    # --- wfc, one package per Windows architecture ----------------------
    foreach ($architecture in $Architectures) {
        $collected = Get-InputDirectory $architecture
        $tool = Join-Path $staging "wfc-$architecture"
        $target = Join-Path $tool $architecture
        New-Item -ItemType Directory -Force -Path $target | Out-Null
        foreach ($name in $requiredPackageFiles) {
            $file = Join-Path $collected $name
            if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
                throw "Missing package input for ${architecture}: $file"
            }
            Copy-Item -LiteralPath $file -Destination $target
        }
        $legacy = Join-Path $collected 'wfcw2k.exe'
        if (Test-Path -LiteralPath $legacy -PathType Leaf) {
            Copy-Item -LiteralPath $legacy -Destination $target
        }
        Copy-LinuxRuntime $tool
        Copy-Item LICENSE $tool
        # WPM runs .wpm/install.cmd and .wpm/remove.cmd: they hand over to the
        # install script, which installs machine-wide as an administrator
        # (C:\wfc) and for the current user otherwise.
        Copy-Item scripts/Install-Wfc.ps1, scripts/WfcInstallCommon.ps1 $tool
        New-Item -ItemType Directory -Force -Path (Join-Path $tool '.wpm') |
            Out-Null
        $script = '"%~dp0..\Install-Wfc.ps1"'
        Set-Content (Join-Path $tool '.wpm/install.cmd') -Encoding ascii `
            -Value @(
            '@echo off'
            "powershell -NoProfile -ExecutionPolicy Bypass -File $script " +
                '-Source "%~dp0.." || exit /b 1'
            'exit /b 0'
        )
        Set-Content (Join-Path $tool '.wpm/remove.cmd') -Encoding ascii `
            -Value @(
            '@echo off'
            "powershell -NoProfile -ExecutionPolicy Bypass -File $script " +
                '-Uninstall || exit /b 1'
            'exit /b 0'
        )
        $icons = Join-Path $tool 'icons'
        New-Item -ItemType Directory -Force -Path $icons | Out-Null
        Copy-Item tools/file-icons/*.ico $icons
        & (Join-Path $PSScriptRoot 'New-VsCodePackage.ps1') `
            -Path (Join-Path $tool 'wfc-vscode.vsix')
        Copy-Item README.MD $tool
        Copy-Item planning/compatibility-profile-1.0.md $tool
        Write-PackageInfo $tool 'wfc' `
            "Waughtal Form Compiler: a VB6 interpreter ($architecture)" `
            $revision $architecture $depends
        Build-Package $tool 'wfc' $packages $architecture
    }

    # --- wfc-linux, the Winelib build for each Linux architecture -------
    if ($LinuxArchitectures.Count -gt 0) {
        $linux = Join-Path $staging 'wfc-linux-any'
        foreach ($architecture in $LinuxArchitectures) {
            $collected = Get-InputDirectory "linux-$architecture"
            if (-not (Test-Path (Join-Path $collected 'wfc.exe.so'))) {
                throw "Nothing collected for Linux ${architecture}: $collected"
            }
            $target = Join-Path $linux $architecture
            New-Item -ItemType Directory -Force -Path $target | Out-Null
            Copy-Item (Join-Path $collected '*') $target -Recurse
        }
        Copy-LinuxRuntime $linux
        Copy-Item LICENSE, README.MD $linux
        Copy-Item planning/compatibility-profile-1.0.md $linux
        Set-Content (Join-Path $linux 'LINUX.txt') -Encoding ascii -Value @(
            'WFC for Linux, built with Wine''s winegcc (Winelib).'
            ''
            'Each folder is one architecture. Copy it anywhere, install Wine'
            '(the wine64 or wine package of the distribution) and run'
            ''
            '    wine64 <folder>/wfc.exe.so --help'
            ''
            'or the launcher script <folder>/wfc.exe when wine is on the PATH.'
            'Paths given to wfc are Linux paths.'
            ''
            '<folder>/wfc-remote debugs programs on another machine that runs'
            '"wfc debug --listen"; it needs no Wine. Make it executable'
            'first: chmod +x <folder>/wfc-remote'
            'It runs on Debian 10, Ubuntu 20.04, RHEL 8 and newer. wfc.exe.so'
            'needs glibc 2.38: Ubuntu 24.04 or newer.'
            if ($LinuxRuntimes.Count -gt 0) {
                ''
                'linux-x64/wfc and linux-arm64/wfc need no Wine and make native'
                'Linux programs; both need glibc 2.35: Ubuntu 22.04, Debian 12'
                'or newer. Make the file executable and run it:'
                ''
                '    chmod +x linux-x64/wfc'
                '    linux-x64/wfc build hello.vbp -o hello'
            }
        )
        New-Item -ItemType Directory -Force -Path (Join-Path $linux '.wpm') |
            Out-Null
        # The package is for Linux: on Windows WPM only unpacks it.
        foreach ($name in 'install.cmd', 'remove.cmd') {
            $file = Join-Path $linux ".wpm/$name"
            Set-Content $file -Encoding ascii -Value @(
                '@echo off'
                'echo wfc-linux holds the Linux programs: see LINUX.txt.'
                'exit /b 0'
            )
        }
        Write-PackageInfo $linux 'wfc-linux' `
            'Waughtal Form Compiler for Linux (Winelib)' $revision
        Build-Package $linux 'wfc-linux' $packages
    }
}
finally {
    Pop-Location
}
