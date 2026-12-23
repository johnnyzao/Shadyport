# Imports the four sounds of the loot drag.
$ErrorActionPreference='Stop'
$root=(Get-Item (Join-Path $PSScriptRoot '../../../..')).FullName
$engine=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$out="$root/output/loot-drag-sounds"
New-Item -ItemType Directory -Force $out | Out-Null
$log="$out/import.log"
$opts=@("$root/Shadyport.uproject",'-unattended','-nosplash','-nop4','-NoLiveCoding','-NoAnalytics','-multiprocess',"-abslog=$log",'-run=pythonscript',"-script=$root/Tools/Audio/import_support.py",'-NullRHI','-ShadyportLootDrag')
$p=& "$root/Tools/Invoke-ShadyportEditor.ps1" -FilePath "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $opts -WindowStyle Hidden
if(!$p.WaitForExit(280000)){$p.Kill();throw 'timeout'}
Select-String -Path $log -Pattern 'LogPython|Traceback' | Select-Object -Last 14 | ForEach-Object Line
exit $p.ExitCode
