<#
.SYNOPSIS
Generates the picture probe: a Visual Basic 6 project that records what Format,
FormatNumber, FormatCurrency, FormatPercent, Left, Right and Mid answer for the
calls listed in evidence\reference\picture-probe\calls.txt.

.DESCRIPTION
The calls are pictures of every kind (numbers, dates, text, sections, literals,
exponents, unusual characters) with values of every type, most of them made at
random. Each call is one line of a module: the result goes through a Variant
and Main writes "<line number> <result>" to picture-probe.txt next to the
program, where the result is "<TypeName> [<text>]", "Null" or "error <n>".

.PARAMETER Output
The folder to write; the default is evidence\reference\picture-probe.

.EXAMPLE
pwsh -NoProfile -File scripts/New-PictureProbe.ps1
python scripts/run_vb6_probe.py --make `
    evidence/reference/picture-probe/PictureProbe.vbp `
    evidence/reference/picture-probe/capture/picture-probe.txt
#>
[CmdletBinding()]
param(
    [string]$Output = (Join-Path (Split-Path -Parent $PSScriptRoot) `
        'evidence\reference\picture-probe')
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$root = Split-Path -Parent $PSScriptRoot
$calls = @(Get-Content -LiteralPath (Join-Path $root `
            'evidence\reference\picture-probe\calls.txt') |
        Where-Object { $_ -ne '' })
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$chunk = 120
$modules = [math]::Ceiling($calls.Count / $chunk)
$crlf = "`r`n"

$main = New-Object System.Text.StringBuilder
[void]$main.Append('Attribute VB_Name = "Probe"' + $crlf)
[void]$main.Append(@'
Public Sub W(ByVal N As Long, ByVal V As Variant)
    Dim S As String
    If Err.Number <> 0 Then
        S = "error" & Str(Err.Number)
    ElseIf IsNull(V) Then
        S = "Null"
    Else
        S = TypeName(V) & " [" & V & "]"
    End If
    Print #1, CStr(N) & " " & S
    Err.Clear
End Sub

Public Sub Main()
    Open App.Path & "\picture-probe.txt" For Output As #1

'@.Replace("`r`n", "`n").Replace("`n", $crlf))
for ($m = 0; $m -lt $modules; $m++) {
    [void]$main.Append("    Calls$m.Go$crlf")
}
[void]$main.Append("    Close #1$crlf" + "End Sub$crlf")
$utf8 = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText((Join-Path $Output 'Probe.bas'),
    $main.ToString(), $utf8)

$project = New-Object System.Text.StringBuilder
[void]$project.Append('Type=Exe' + $crlf)
[void]$project.Append('Reference=*\G{00020430-0000-0000-C000-000000000046}' +
    '#2.0#0#stdole2.tlb#OLE Automation' + $crlf)
[void]$project.Append('Module=Probe; Probe.bas' + $crlf)
for ($m = 0; $m -lt $modules; $m++) {
    $text = New-Object System.Text.StringBuilder
    [void]$text.Append("Attribute VB_Name = `"Calls$m`"$crlf")
    [void]$text.Append("Public Sub Go()$crlf    Dim V As Variant$crlf")
    [void]$text.Append("    On Error Resume Next$crlf")
    $last = [math]::Min($calls.Count, ($m + 1) * $chunk) - 1
    for ($i = $m * $chunk; $i -le $last; $i++) {
        [void]$text.Append("    V = Null: V = $($calls[$i]): W $i, V$crlf")
    }
    [void]$text.Append("End Sub$crlf")
    [System.IO.File]::WriteAllText((Join-Path $Output "Calls$m.bas"),
        $text.ToString(), $utf8)
    [void]$project.Append("Module=Calls$m; Calls$m.bas$crlf")
}
[void]$project.Append('Startup="Sub Main"' + $crlf)
[void]$project.Append('ExeName32="PictureProbe.exe"' + $crlf)
[void]$project.Append('Name="PictureProbe"' + $crlf)
[System.IO.File]::WriteAllText((Join-Path $Output 'PictureProbe.vbp'),
    $project.ToString(), $utf8)
