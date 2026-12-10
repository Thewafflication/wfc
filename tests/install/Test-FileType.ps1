# Registers the Visual Basic file types below a scratch registry key, checks
# what a free type and a type of another program get, and takes it back.
# The associations of the machine are only looked at through -Merged, which is
# the scratch key here too.
param([Parameter(Mandatory)][string]$Common)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. $Common

function Assert-Equal([string]$What, $Actual, $Expected) {
    if ($Actual -cne $Expected) {
        throw "${What}: expected '$Expected', found '$Actual'"
    }
}

$test = "HKCU:\Software\WfcFileTypeTest$PID"
$classes = "$test\Classes"
$given = @{
    Software = $test
    Editor = 'C:\Program Files\WFC\bin\wfceditor.exe'
    Icons = 'C:\Program Files\WFC\icons'
    Merged = $classes
}
$command = '"C:\Program Files\WFC\bin\wfceditor.exe" "%1"'
try {
    # .frm belongs to another program; the owner of .bas is gone.
    Write-RegistryText "$classes\.frm" '(default)' 'Other.Form'
    Write-RegistryText "$classes\Other.Form" '(default)' 'Other form'
    Write-RegistryText "$classes\.bas" '(default)' 'Removed.Module'
    Write-RegistryText "$test\RegisteredApplications" 'Other' 'kept'

    # Twice: an update registers over the earlier installation.
    foreach ($run in 1, 2) {
        $said = @(Register-FileType @given)
        Assert-Equal "messages of run $run" $said.Count 1
        Assert-Equal '.vbp' (Get-RegistryText "$classes\.vbp" '') 'WFC.Project'
        Assert-Equal '.bas' (Get-RegistryText "$classes\.bas" '') 'WFC.Module'
        Assert-Equal '.frm' (Get-RegistryText "$classes\.frm" '') 'Other.Form'
        Assert-Equal 'Open with' `
            (Get-RegistryText "$classes\.frm\OpenWithProgids" 'WFC.Form') ''
        Assert-Equal 'command' (Get-RegistryText `
                "$classes\WFC.Project\shell\open\command" '') $command
        Assert-Equal 'icon' `
            (Get-RegistryText "$classes\WFC.Project\DefaultIcon" '') `
            'C:\Program Files\WFC\icons\vbp.ico'
        Assert-Equal 'no command for form data' `
            (Test-Path "$classes\WFC.FormData\shell") $false
        $application = Get-RegistryText "$test\RegisteredApplications" `
            'WFC Editor'
        Assert-Equal 'capabilities' (Get-RegistryText `
                "HKCU:\$application\FileAssociations" '.vbp') 'WFC.Project'
    }

    Unregister-FileType -Software $test
    Assert-Equal '.vbp after' (Test-Path "$classes\.vbp") $false
    Assert-Equal '.bas after' (Test-Path "$classes\.bas") $false
    Assert-Equal '.frm after' (Get-RegistryText "$classes\.frm" '') `
        'Other.Form'
    Assert-Equal 'Open with after' `
        (Test-Path "$classes\.frm\OpenWithProgids") $false
    Assert-Equal 'WFC after' (Test-Path "$test\WFC") $false
    $left = @(Get-ChildItem $classes | ForEach-Object PSChildName |
            Sort-Object) -join ' '
    Assert-Equal 'classes after' $left '.frm Applications Other.Form'
    $registered = Get-Item "$test\RegisteredApplications"
    Assert-Equal 'applications after' ($registered.Property -join ' ') 'Other'

    # Nothing to take back: an installation that never registered them.
    Unregister-FileType -Software $test
} finally {
    Remove-Item -LiteralPath $test -Recurse -Force
}

# Every type has its icon in the repository.
$icons = Join-Path (Split-Path -Parent (Split-Path -Parent $Common)) `
    'tools\file-icons'
foreach ($type in $script:FileTypes) {
    if (-not (Test-Path (Join-Path $icons "$($type[0]).ico"))) {
        throw "No icon for .$($type[0])"
    }
}
Write-Output 'file types ok'
