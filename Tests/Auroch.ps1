[CmdletBinding()]
param(
    [string]$EngineRoot = 'E:/EpicGames/UE_5.9',
    [ValidateSet('All','Compare','Details','Panels','Tyres','Drive','Steer','Admin','Bay','Marina','Far','Hatch','Colours','Network','Sides','Cargo')]
    [string]$Mode = 'All',
    [ValidateSet('auroch','tartan','stern','nightline','kouki','sopra','rennard','proxity','ironhorn')][string]$Car = 'auroch',
    [switch]$Lab,
    [ValidateRange(1025,65535)][int]$Port = 18653
)
$ErrorActionPreference = 'Stop'
$root = (Get-Item (Join-Path $PSScriptRoot '..')).FullName
[string[]]$extra = if ($Lab) { @('--lab') } else { @() }
python -B (Join-Path $PSScriptRoot 'auroch_unreal.py') --engine-root $EngineRoot --mode $Mode.ToLowerInvariant() --port $Port --car $Car @extra
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
