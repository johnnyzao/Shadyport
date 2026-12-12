[CmdletBinding()]
param([string]$EngineRoot, [switch]$Tecnicos)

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
$shell = New-Object -ComObject WScript.Shell
function New-FugaShortcut([string]$Folder, [string]$Name, [string]$Script, [string]$Mode) {
    $launcher = Join-Path $PSScriptRoot $Script
    if (!(Test-Path -LiteralPath $launcher -PathType Leaf)) { throw "Missing launcher $launcher" }
    $path = Join-Path $Folder "$Name.lnk"
    $shortcut = $shell.CreateShortcut($path)
    $shortcut.TargetPath = $target
    $shortcut.WorkingDirectory = $root
    $shortcut.Arguments = ('-NoProfile -ExecutionPolicy Bypass -File "{0}" {1}' -f $launcher, $Mode).TrimEnd() + $engineOption
    $shortcut.Description = if ($Mode -eq 'Live -Menu') { 'Abre o menu do FUGA em desenvolvimento' } else { $Name }
    $shortcut.IconLocation = "$icon,0"
    $shortcut.WindowStyle = 7
    $shortcut.Save()
    Get-Item -LiteralPath $path
}

New-FugaShortcut $root 'Jogar FUGA' 'Fuga.ps1' 'Live -Menu'
if ($Tecnicos) {
    $folder = Join-Path $PSScriptRoot 'Atalhos'
    [void][IO.Directory]::CreateDirectory($folder)
    $modes = [ordered]@{
        'Live' = 'Live -Base'
        'Editor' = 'Live'
        'Campo de Treino' = 'Live -Range'
        'Facetas' = 'Live -Range -RangeModel 9'
        'Mostruário' = 'Live -Inventory'
        'Pista de Testes' = 'Live -Track'
        'Provador' = 'Live -Wardrobe'
        'Simulação' = 'Live -Simulation'
        'Treino de equipas' = 'Live -Training'
        '- Caldeira na Baia' = 'Live -Simulation -SimulationProfile 0'
    }
    foreach ($entry in $modes.GetEnumerator()) {
        New-FugaShortcut $folder "FUGA $($entry.Key)" 'Fuga.ps1' $entry.Value
    }
    New-FugaShortcut $folder 'FUGA Caldeira' 'Caldeira/Caldeira.ps1' 'Jogar'
    New-FugaShortcut $folder 'FUGA Foz' 'Foz.ps1' ''
}