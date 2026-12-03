<#
.SYNOPSIS
Generates the VBA surface program from the VBA 6 type-library evidence.

.DESCRIPTION
Reads evidence/reference/vba-6.0-type-library.json and writes a VB program
that names every member of the VBA library (REQ-0069 to REQ-0094):

- every constant of every enumeration, printed with its value; the expected
  values are the type library's, so a wrong value fails the test;
- every function, procedure and property of the modules and of the ErrObject
  and Collection classes, called once with harmless arguments. A member that
  WFC does not know stops the native compiler, or prints "missing" when the
  interpreter raises error 35 or 438.

Members that would change the machine (the system clock, the registry,
windows of other programs, a beep, a dialog) are only named inside a
procedure that is never called: the native compiler still resolves them.

The program records the SHA-256 of the evidence, so a CTest check can detect
that it was generated from other evidence. The same program is written to
the corpus (interpreter against the expected text) and to tests/native
(native code against the interpreter).

.PARAMETER EvidencePath
Path of the VBA type-library evidence JSON.

.PARAMETER CorpusPath
Path of the corpus program; the expected text is written beside it.

.PARAMETER NativePath
Path of the copy run by the native comparison.

.EXAMPLE
pwsh -NoProfile -File scripts/New-VbaSurfaceProbe.ps1
#>
[CmdletBinding()]
param(
    [Parameter()]
    [string] $EvidencePath = 'evidence/reference/vba-6.0-type-library.json',

    [Parameter()]
    [string] $CorpusPath = 'tests/corpus/255-vba-surface.bas',

    [Parameter()]
    [string] $NativePath = 'tests/native/88-vba-surface.bas'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# How each member is used. {f} is the name as written in VB: the member name,
# or for the type library's _B_str_X and _B_var_X forms, X$ and X.
# A template that starts with "!" is only named, never run.
$calls = @{
    'Asc' = 'v = {f}("a")'
    'Chr' = 'v = {f}(65)'
    'LCase' = 'v = {f}("A")'
    'Mid' = 'v = {f}("abc", 2)'
    'MidB' = 'v = {f}("abc", 2)'
    'InStr' = 'v = {f}(1, "abc", "b")'
    'InStrB' = 'v = {f}(1, "abc", "b")'
    'Left' = 'v = {f}("abc", 1)'
    'LeftB' = 'v = {f}("abc", 1)'
    'LTrim' = 'v = {f}(" a")'
    'RightB' = 'v = {f}("abc", 1)'
    'Right' = 'v = {f}("abc", 1)'
    'RTrim' = 'v = {f}("a ")'
    'Space' = 'v = {f}(2)'
    'StrConv' = 'v = {f}("abc", vbUpperCase)'
    'String' = 'v = {f}(2, "x")'
    'Trim' = 'v = {f}(" a ")'
    'UCase' = 'v = {f}("a")'
    'StrComp' = 'v = {f}("a", "b")'
    'Format' = 'v = {f}(1, "0.0")'
    'Len' = 'v = {f}("abc")'
    'LenB' = 'v = {f}("abc")'
    'AscB' = 'v = {f}("a")'
    'ChrB' = 'v = {f}(65)'
    'AscW' = 'v = {f}("a")'
    'ChrW' = 'v = {f}(65)'
    'FormatDateTime' = 'v = {f}(#1/2/2000#)'
    'FormatNumber' = 'v = {f}(1)'
    'FormatPercent' = 'v = {f}(1)'
    'FormatCurrency' = 'v = {f}(1)'
    'WeekdayName' = 'v = {f}(1)'
    'MonthName' = 'v = {f}(1)'
    'Replace' = 'v = {f}("abc", "b", "x")'
    'StrReverse' = 'v = {f}("abc")'
    'Join' = 'v = {f}(Array("a", "b"))'
    'Filter' = 'v = {f}(Array("a", "b"), "a")'
    'InStrRev' = 'v = {f}("abc", "b")'
    'Split' = 'v = {f}("a b")'
    'Hex' = 'v = {f}(255)'
    'Oct' = 'v = {f}(8)'
    'MacID' = 'v = {f}("TEXT")'
    'Str' = 'v = {f}(1)'
    'Val' = 'v = {f}("1")'
    'CStr' = 'v = {f}(1)'
    'CByte' = 'v = {f}(1)'
    'CBool' = 'v = {f}(1)'
    'CCur' = 'v = {f}(1)'
    'CDate' = 'v = {f}(#1/2/2000#)'
    'CVDate' = 'v = {f}(#1/2/2000#)'
    'CInt' = 'v = {f}(1)'
    'CLng' = 'v = {f}(1)'
    'CSng' = 'v = {f}(1)'
    'CDbl' = 'v = {f}(1)'
    'CVar' = 'v = {f}(1)'
    'CVErr' = 'v = {f}(5)'
    'Error' = 'v = {f}(5)'
    'Fix' = 'v = {f}(1.5)'
    'Int' = 'v = {f}(1.5)'
    'CDec' = 'v = {f}(1)'
    'ChDir' = '{f} CurDir$'
    'ChDrive' = '{f} CurDir$'
    'EOF' = 'v = {f}(1)'
    'FileAttr' = 'v = {f}(1, 1)'
    'FileCopy' = '{f} "wfcnone.tmp", "wfcnone2.tmp"'
    'FileDateTime' = 'v = {f}("wfcnone.tmp")'
    'FileLen' = 'v = {f}("wfcnone.tmp")'
    'GetAttr' = 'v = {f}("wfcnone.tmp")'
    'Kill' = '{f} "wfcnone.tmp"'
    'Loc' = 'v = {f}(1)'
    'LOF' = 'v = {f}(1)'
    'MkDir' = '!{f} "wfcnone"'
    'Reset' = '{f}'
    'RmDir' = '{f} "wfcnone"'
    'Seek' = 'v = {f}(1)'
    'SetAttr' = '{f} "wfcnone.tmp", vbNormal'
    'CurDir' = 'v = {f}'
    'FreeFile' = 'v = {f}'
    'Dir' = 'v = {f}("wfcnone.tmp")'
    'Get:Date' = 'v = {f}'
    'Let:Date' = '!{f} = {f}'
    'Get:Time' = 'v = {f}'
    'Let:Time' = '!{f} = {f}'
    'Get:Now' = 'v = {f}'
    'Get:Timer' = 'v = {f}'
    'Get:Calendar' = 'v = {f}'
    'Let:Calendar' = '{f} = vbCalGreg'
    'DateSerial' = 'v = {f}(2000, 1, 2)'
    'DateValue' = 'v = {f}("2000-01-02")'
    'Day' = 'v = {f}(#1/2/2000#)'
    'Hour' = 'v = {f}(#1/2/2000 3:04:05 AM#)'
    'Minute' = 'v = {f}(#1/2/2000 3:04:05 AM#)'
    'Month' = 'v = {f}(#1/2/2000#)'
    'Second' = 'v = {f}(#1/2/2000 3:04:05 AM#)'
    'TimeSerial' = 'v = {f}(1, 2, 3)'
    'TimeValue' = 'v = {f}("01:02:03")'
    'Weekday' = 'v = {f}(#1/2/2000#)'
    'Year' = 'v = {f}(#1/2/2000#)'
    'DateAdd' = 'v = {f}("d", 1, #1/2/2000#)'
    'DateDiff' = 'v = {f}("d", #1/2/2000#, #1/3/2000#)'
    'DatePart' = 'v = {f}("d", #1/2/2000#)'
    'Erl' = 'v = {f}'
    'Err' = 'v = {f}.Number'
    'IMEStatus' = 'v = {f}'
    'IsArray' = 'v = {f}(1)'
    'IsDate' = 'v = {f}(1)'
    'IsEmpty' = 'v = {f}(1)'
    'IsError' = 'v = {f}(1)'
    'IsMissing' = 'v = {f}(1)'
    'IsNull' = 'v = {f}(1)'
    'IsNumeric' = 'v = {f}(1)'
    'IsObject' = 'v = {f}(1)'
    'TypeName' = 'v = {f}(1)'
    'VarType' = 'v = {f}(1)'
    'QBColor' = 'v = {f}(1)'
    'RGB' = 'v = {f}(1, 2, 3)'
    'AppActivate' = '!{f} "WFC VBA surface"'
    'Beep' = '!{f}'
    'CreateObject' = 'v = {f}("Scripting.Dictionary").Count'
    'DoEvents' = 'v = {f}'
    'GetObject' = 'Set o = {f}(, "WFC.NoSuchClass")'
    'InputBox' = '!v = {f}("WFC VBA surface")'
    'MacScript' = 'v = {f}("")'
    'MsgBox' = '!v = {f}("WFC VBA surface")'
    'SendKeys' = '!{f} "a"'
    'Shell' = '!v = {f}("cmd.exe /c exit")'
    'Partition' = 'v = {f}(1, 0, 9, 5)'
    'Choose' = 'v = {f}(1, "a", "b")'
    'Environ' = 'v = {f}("PATH")'
    'Switch' = 'v = {f}(True, 1)'
    'Command' = 'v = {f}'
    'IIf' = 'v = {f}(True, 1, 2)'
    'GetSetting' = 'v = {f}("WFC VBA surface", "s", "k", "d")'
    'SaveSetting' = '!{f} "WFC VBA surface", "s", "k", "v"'
    'DeleteSetting' = '!{f} "WFC VBA surface"'
    'GetAllSettings' = 'v = {f}("WFC VBA surface", "s")'
    'CallByName' = 'v = {f}(c, "Count", VbGet)'
    'Abs' = 'v = {f}(1)'
    'Atn' = 'v = {f}(1)'
    'Cos' = 'v = {f}(1)'
    'Exp' = 'v = {f}(1)'
    'Log' = 'v = {f}(1)'
    'Randomize' = '{f} 1'
    'Rnd' = 'v = {f}'
    'Sin' = 'v = {f}(1)'
    'Sqr' = 'v = {f}(1)'
    'Tan' = 'v = {f}(1)'
    'Sgn' = 'v = {f}(1)'
    'Round' = 'v = {f}(1.5)'
    'SLN' = 'v = {f}(1000, 100, 5)'
    'SYD' = 'v = {f}(1000, 100, 5, 1)'
    'DDB' = 'v = {f}(1000, 100, 5, 1)'
    'IPmt' = 'v = {f}(0.1, 1, 12, 1000)'
    'PPmt' = 'v = {f}(0.1, 1, 12, 1000)'
    'Pmt' = 'v = {f}(0.1, 12, 1000)'
    'PV' = 'v = {f}(0.1, 12, -100)'
    'FV' = 'v = {f}(0.1, 12, -100)'
    'NPer' = 'v = {f}(0.1, -100, 1000)'
    'Rate' = 'v = {f}(12, -100, 1000)'
    'IRR' = 'v = {f}(cf)'
    'MIRR' = 'v = {f}(cf, 0.1, 0.1)'
    'NPV' = 'v = {f}(0.1, cf)'
    'Array' = 'v = {f}(1, 2)'
    'InputB' = 'v = {f}(1, #1)'
    'Input' = 'v = {f}(1, #1)'
    'Width' = '{f} #1, 80'
    'VarPtr' = 'v = {f}(n)'
    'StrPtr' = 'v = {f}(s)'
    'ObjPtr' = 'v = {f}(c)'
    'ErrObject.Get:Number' = 'v = Err.Number'
    'ErrObject.Let:Number' = 'Err.Number = 0'
    'ErrObject.Get:Source' = 'v = Err.Source'
    'ErrObject.Let:Source' = 'Err.Source = "s"'
    'ErrObject.Get:Description' = 'v = Err.Description'
    'ErrObject.Let:Description' = 'Err.Description = "d"'
    'ErrObject.Get:HelpFile' = 'v = Err.HelpFile'
    'ErrObject.Let:HelpFile' = 'Err.HelpFile = "h"'
    'ErrObject.Get:HelpContext' = 'v = Err.HelpContext'
    'ErrObject.Let:HelpContext' = 'Err.HelpContext = 1'
    'ErrObject.Raise' = 'Err.Raise 5'
    'ErrObject.Clear' = 'Err.Clear'
    'ErrObject.Get:LastDllError' = 'v = Err.LastDllError'
    'Collection.Item' = 'v = c.Item(1)'
    'Collection.Add' = 'c.Add 1, "k"'
    'Collection.Count' = 'v = c.Count'
    'Collection.Remove' = 'c.Remove 1'
    'Collection._NewEnum' = 'For Each x In c: Next'
}

function Get-Use {
    param([string] $Module, $Member)
    $name = $Member.name
    $written = $name
    $base = $name
    if ($name -match '^_B_(str|var)_(.+)$') {
        $base = $Matches[2]
        $written = if ($Matches[1] -eq 'str') { "$base`$" } else { $base }
    }
    $kind = switch ($Member.kind) {
        'PropertyGet' { 'Get:' }
        'PropertyLet' { 'Let:' }
        default { '' }
    }
    $keys = @("$Module.$kind$base", "$kind$base", $base)
    foreach ($key in $keys) {
        if ($calls.ContainsKey($key)) {
            $label = "$Module.$written"
            if ($kind -eq 'Let:') { $label += ' (Let)' }
            return [pscustomobject]@{
                Label = $label
                Code = $calls[$key].Replace('{f}', $written)
            }
        }
    }
    throw "no use for VBA member $Module.$name ($($Member.kind))"
}

$evidence = Get-Content -LiteralPath $EvidencePath -Raw | ConvertFrom-Json
$latin1 = [System.Text.Encoding]::GetEncoding(28591)
$raw = $latin1.GetString([System.IO.File]::ReadAllBytes(
        (Resolve-Path -LiteralPath $EvidencePath).Path))
$normalized = $raw.Replace("`r`n", "`n")
$sha = [System.Security.Cryptography.SHA256]::Create()
$hash = ([System.BitConverter]::ToString(
        $sha.ComputeHash($latin1.GetBytes($normalized)))).Replace('-', '')
$hash = $hash.ToLowerInvariant()

$main = New-Object System.Collections.Generic.List[string]
$named = New-Object System.Collections.Generic.List[string]
$expected = New-Object System.Collections.Generic.List[string]
$notRun = New-Object System.Collections.Generic.List[string]

foreach ($enum in $evidence.constants) {
    foreach ($constant in $enum.members) {
        $label = "$($enum.name).$($constant.name)"
        if ($constant.type -eq 'LPStr') {
            $main.Add("    PS ""$label"", $($constant.name)")
            $codes = @([int[]][char[]][string]$constant.value)
            $expected.Add((@($label) + $codes) -join ' ')
        } else {
            $main.Add("    PN ""$label"", $($constant.name)")
            $expected.Add("$label $($constant.value)")
        }
    }
}

$owners = @()
foreach ($module in $evidence.declarations) {
    $owners += [pscustomobject]@{ Name = $module.name
        Members = $module.members }
}
foreach ($class in $evidence.classes) {
    $owners += [pscustomobject]@{ Name = $class.name
        Members = $class.defaultInterface.members }
}
foreach ($owner in $owners) {
    foreach ($member in $owner.Members) {
        $use = Get-Use -Module $owner.Name -Member $member
        if ($use.Code.StartsWith('!')) {
            $named.Add("    $($use.Code.Substring(1))")
            $notRun.Add($use.Label)
        } else {
            $main.Add("    $($use.Code)")
            $main.Add("    R ""$($use.Label)""")
            $expected.Add($use.Label)
        }
    }
}
foreach ($label in $notRun) { $expected.Add("named only: $label") }

$program = New-Object System.Collections.Generic.List[string]
$program.Add("' Generated by scripts/New-VbaSurfaceProbe.ps1; do not edit.")
$program.Add("' Source: $($EvidencePath.Replace('\', '/'))")
$program.Add("' SHA256: $hash")
$program.Add("' Every member of the VBA library (REQ-0069 to REQ-0094).")
$program.Add('Option Explicit')
$program.Add('')
$program.Add('Sub PN(ByVal label As String, ByVal value As Variant)')
$program.Add('    Print label & " " & CStr(value)')
$program.Add('End Sub')
$program.Add('')
$program.Add('Sub PS(ByVal label As String, ByVal value As String)')
$program.Add('    Dim i As Long, t As String')
$program.Add('    t = label')
$program.Add('    For i = 1 To Len(value)')
$program.Add('        t = t & " " & CStr(AscW(Mid$(value, i, 1)))')
$program.Add('    Next')
$program.Add('    Print t')
$program.Add('End Sub')
$program.Add('')
$program.Add('Sub R(ByVal label As String)')
$program.Add('    Dim n As Long')
$program.Add('    n = Err.Number')
$program.Add('    If n = 35 Or n = 438 Then')
$program.Add('        Print label & " missing"')
$program.Add('    Else')
$program.Add('        Print label')
$program.Add('    End If')
$program.Add('    Err.Clear')
$program.Add('End Sub')
$program.Add('')
$program.Add("' Named for the compiler only: these change the machine.")
$program.Add('Sub NeverCalled()')
$program.Add('    Dim v As Variant')
$program.AddRange($named)
$program.Add('End Sub')
$program.Add('')
$program.Add('Sub Main()')
$program.Add('    Dim v As Variant, x As Variant, o As Object')
$program.Add('    Dim c As New Collection, cf(2) As Double')
$program.Add('    Dim n As Long, s As String')
$program.Add('    cf(0) = -100: cf(1) = 60: cf(2) = 60')
$program.Add('    s = "s"')
$program.Add('    On Error Resume Next')
$program.AddRange($main)
foreach ($label in $notRun) {
    $program.Add("    Print ""named only: $label""")
}
$program.Add('End Sub')

foreach ($line in $program) {
    if ($line.Length -gt 80) { throw "line longer than 80 columns: $line" }
}
$utf8 = New-Object System.Text.UTF8Encoding($false)
$text = ($program -join "`r`n") + "`r`n"
[System.IO.File]::WriteAllText($CorpusPath, $text, $utf8)
[System.IO.File]::WriteAllText($NativePath, $text, $utf8)
$expectedPath = [System.IO.Path]::ChangeExtension($CorpusPath, '.expected')
[System.IO.File]::WriteAllText($expectedPath,
    (($expected -join "`r`n") + "`r`n"), $utf8)
