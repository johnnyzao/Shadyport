# The Nightline in Unreal, with the same probes as the Auroch. python Tools/RunTest.py -n 2 -- Tests/Nightline.ps1
param([string]$Mode='All',[string]$EngineRoot='E:/EpicGames/UE_5.9',[int]$Port=18653)
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Auroch.ps1') -Car nightline -Mode $Mode -EngineRoot $EngineRoot -Port $Port
exit $LASTEXITCODE
