[CmdletBinding()]
param(
    [string]$EngineRoot = 'E:/EpicGames/UE_5.9',
    [ValidateSet('All','Compare','Details','Panels','Tyres','Drive','Admin','Bay','Network')]
    [string]$Mode = 'All',
    [switch]$Lab,
    [ValidateRange(1025,65535)][int]$Port = 18653
)
$ErrorActionPreference = 'Stop'
$root = (Get-Item (Join-Path $PSScriptRoot '..')).FullName
[string[]]$extra = if ($Lab) { @('--lab') } else { @() }
python -B (Join-Path $PSScriptRoot 'urus_unreal.py') --engine-root $EngineRoot --mode $Mode.ToLowerInvariant() --port $Port @extra
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
