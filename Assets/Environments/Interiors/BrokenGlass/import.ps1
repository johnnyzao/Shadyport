# Creates M_BrokenGlass or imports the sounds of the broken display glass: import.ps1 material, import.ps1 sounds
param([ValidateSet('material','sounds')][string]$Only='material')
$ErrorActionPreference='Stop'
$root=(Get-Item (Join-Path $PSScriptRoot '../../../..')).FullName
$engine=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$out="$root/output/broken-glass"
New-Item -ItemType Directory -Force $out | Out-Null
$log="$out/import-$Only.log"
$step=if($Only -eq 'material'){@("-script=$PSScriptRoot/import_glass.py",'-NoSound','-AllowCommandletRendering')}else{@("-script=$root/Tools/Audio/import_support.py",'-NullRHI','-ShadyportGlass')}
$opts=@("$root/Shadyport.uproject",'-unattended','-nosplash','-nop4','-NoLiveCoding','-NoAnalytics','-multiprocess',"-abslog=$log",'-run=pythonscript')+$step
$p=& "$root/Tools/Invoke-ShadyportEditor.ps1" -FilePath "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $opts -WindowStyle Hidden
if(!$p.WaitForExit(280000)){$p.Kill();throw 'timeout'}
Select-String -Path $log -Pattern 'GLASS|LogPython|Traceback|Shader.*rror|Failed to compile' | Select-Object -Last 14 | ForEach-Object Line
exit $p.ExitCode
