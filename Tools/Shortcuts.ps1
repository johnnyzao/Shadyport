[CmdletBinding()]
param([string]$EngineRoot, [switch]$Technical)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$target = Join-Path $env:SystemRoot 'System32/WindowsPowerShell/v1.0/powershell.exe'
$engineOption = ''
$icon = $target
if ($EngineRoot) {
    $EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).ProviderPath
    $icon = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.exe'
    if (!(Test-Path -LiteralPath $icon -PathType Leaf)) { throw "Missing UnrealEditor.exe at $EngineRoot." }
    $engineOption = ' -EngineRoot "{0}"' -f $EngineRoot
}
$brand = Join-Path $root 'Build/Windows/Application.ico'
if (Test-Path -LiteralPath $brand -PathType Leaf) { $icon = $brand }
$shell = New-Object -ComObject WScript.Shell
function New-ShadyportShortcut([string]$Folder, [string]$Name, [string]$Script, [string]$Mode) {
    $launcher = Join-Path $PSScriptRoot $Script
    if (!(Test-Path -LiteralPath $launcher -PathType Leaf)) { throw "Missing launcher $launcher" }
    $path = Join-Path $Folder "$Name.lnk"
    $shortcut = $shell.CreateShortcut($path)
    $shortcut.TargetPath = $target
    $shortcut.WorkingDirectory = $root
    $shortcut.Arguments = ('-NoProfile -ExecutionPolicy Bypass -File "{0}" {1}' -f $launcher, $Mode).TrimEnd() + $engineOption
    $shortcut.Description = if ($Mode -eq 'Live -Menu') { 'Abre o menu do Shadyport em desenvolvimento' } else { $Name }
    $shortcut.IconLocation = "$icon,0"
    $shortcut.WindowStyle = 7
    $shortcut.Save()
    Get-Item -LiteralPath $path
}

New-ShadyportShortcut $root 'Play Shadyport' 'Shadyport.ps1' 'Live -Menu'
if ($Technical) {
    $folder = Join-Path $PSScriptRoot 'Shortcuts'
    [void][IO.Directory]::CreateDirectory($folder)
    $modes = [ordered]@{
        'Live' = 'Live -Base'
        'TestZone' = 'Live -TestZone'
        'TestZone B' = 'Live -TestZone -CarryLayers'
        'Wardrobe' = 'Live -Wardrobe'
    }
    foreach ($entry in $modes.GetEnumerator()) {
        New-ShadyportShortcut $folder "Shadyport $($entry.Key)" 'Shadyport.ps1' $entry.Value
    }
}
