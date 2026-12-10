<#
.SYNOPSIS
Packs the VS Code extension of WFC (tools/vscode-wfc) into a .vsix file.

.DESCRIPTION
The extension has no build step and no dependencies, so its .vsix is only a
zip file of the extension with two description files. Writing it here needs
neither Node.js nor vsce. The name, version and engine come from the
extension's package.json.

.PARAMETER Path
The .vsix file to write.

.EXAMPLE
pwsh scripts/New-VsCodePackage.ps1 -Path out/wfc-vscode.vsix
code --install-extension out/wfc-vscode.vsix
#>
[CmdletBinding(SupportsShouldProcess)]
param([Parameter(Mandatory)][string]$Path)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -AssemblyName System.IO.Compression

$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root 'tools/vscode-wfc'
$package = Get-Content -Raw -LiteralPath (Join-Path $source 'package.json') |
    ConvertFrom-Json

function ConvertTo-XmlText([string]$Text) {
    return [Security.SecurityElement]::Escape($Text)
}

$types = @(
    '<?xml version="1.0" encoding="utf-8"?>'
    '<Types xmlns="http://schemas.openxmlformats.org/package/2006/' +
        'content-types">'
    '<Default Extension=".json" ContentType="application/json"/>'
    '<Default Extension=".js" ContentType="application/javascript"/>'
    '<Default Extension=".css" ContentType="text/css"/>'
    '<Default Extension=".md" ContentType="text/markdown"/>'
    '<Default Extension=".txt" ContentType="text/plain"/>'
    '<Default Extension=".vsixmanifest" ContentType="text/xml"/>'
    '</Types>'
) -join "`n"

$asset = 'Microsoft.VisualStudio'
$manifest = @(
    '<?xml version="1.0" encoding="utf-8"?>'
    '<PackageManifest Version="2.0.0" ' +
        'xmlns="http://schemas.microsoft.com/developer/vsx-schema/2011">'
    '<Metadata>'
    "<Identity Language=`"en-US`" Id=`"$(ConvertTo-XmlText $package.name)`" " +
        "Version=`"$(ConvertTo-XmlText $package.version)`" " +
        "Publisher=`"$(ConvertTo-XmlText $package.publisher)`"/>"
    "<DisplayName>$(ConvertTo-XmlText $package.displayName)</DisplayName>"
    "<Description>$(ConvertTo-XmlText $package.description)</Description>"
    "<Categories>$(ConvertTo-XmlText ($package.categories -join ','))" +
        '</Categories>'
    '<Properties>'
    "<Property Id=`"$asset.Code.Engine`" " +
        "Value=`"$(ConvertTo-XmlText $package.engines.vscode)`"/>"
    '</Properties>'
    '<License>extension/LICENSE.txt</License>'
    '</Metadata>'
    "<Installation><InstallationTarget Id=`"$asset.Code`"/></Installation>"
    '<Dependencies/>'
    '<Assets>'
    "<Asset Type=`"$asset.Code.Manifest`" Path=`"extension/package.json`" " +
        'Addressable="true"/>'
    "<Asset Type=`"$asset.Services.Content.Details`" " +
        'Path="extension/README.md" Addressable="true"/>'
    "<Asset Type=`"$asset.Services.Content.License`" " +
        'Path="extension/LICENSE.txt" Addressable="true"/>'
    '</Assets>'
    '</PackageManifest>'
) -join "`n"

$utf8 = New-Object Text.UTF8Encoding $false
$entries = [ordered]@{
    '[Content_Types].xml' = $utf8.GetBytes($types)
    'extension.vsixmanifest' = $utf8.GetBytes($manifest)
    'extension/LICENSE.txt' = [IO.File]::ReadAllBytes(
        (Join-Path $root 'LICENSE'))
}
foreach ($file in Get-ChildItem -LiteralPath $source -Recurse -File |
        Where-Object Name -NotLike '*.test.js' | Sort-Object FullName) {
    $name = $file.FullName.Substring($source.Length + 1).Replace('\', '/')
    $entries["extension/$name"] = [IO.File]::ReadAllBytes($file.FullName)
}

$target = $PSCmdlet.GetUnresolvedProviderPathFromPSPath($Path)
if (-not $PSCmdlet.ShouldProcess($target, 'Write the VS Code package')) {
    return
}
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) |
    Out-Null
$stream = [IO.File]::Create($target)
try {
    $archive = New-Object IO.Compression.ZipArchive(
        $stream, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($name in $entries.Keys) {
            $entry = $archive.CreateEntry($name)
            $writer = $entry.Open()
            try {
                $writer.Write($entries[$name], 0, $entries[$name].Length)
            } finally {
                $writer.Dispose()
            }
        }
    } finally {
        $archive.Dispose()
    }
} finally {
    $stream.Dispose()
}
