# Imports the vials, or photographs them with: import.ps1 shot
param([string]$Step='all')
$ErrorActionPreference='Stop'
$root=(Get-Item (Join-Path $PSScriptRoot '../../../..')).FullName
$engine=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$env:DRINK_STEP=$Step
$log="$root/output/drinkable-adrex-orvex/import-$Step.log"
$opts=@("$root/Shadyport.uproject",'-unattended','-nosplash','-nop4','-NoSound','-NoLiveCoding','-NoAnalytics','-multiprocess',"-abslog=$log",'-RenderOffscreen','-dpcvars=Editor.AsyncTextureCompilation=0','-EnablePlugins=GeometryScripting','-NoTextureStreaming','-AllowCommandletRendering','-run=pythonscript',"-script=$PSScriptRoot/import_drinks.py")
$p=& "$root/Tools/Invoke-ShadyportEditor.ps1" -FilePath "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $opts -WindowStyle Hidden
if(!$p.WaitForExit(420000)){$p.Kill();throw 'timeout'}
Select-String -Path $log -Pattern 'DRINKS|LogPython: Error|Traceback|MaterialEditor.*Error|Failed to compile' | Select-Object -Last 20 | ForEach-Object Line
exit $p.ExitCode
