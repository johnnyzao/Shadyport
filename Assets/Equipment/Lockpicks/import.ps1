# Imports the three tools or the sounds of the unlock gesture: import.ps1 models, import.ps1 sounds
param([ValidateSet('models','sounds')][string]$Only='models')
$ErrorActionPreference='Stop'
$root=(Get-Item (Join-Path $PSScriptRoot '../../..')).FullName
$engine=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$out="$root/output/unlock-sounds"
New-Item -ItemType Directory -Force $out | Out-Null
$code=0
foreach($step in @(@('models',"$PSScriptRoot/import_lockpicks.py",@('-NoSound','-AllowCommandletRendering')),@('sounds',"$root/Tools/Audio/import_support.py",@('-NullRHI','-ShadyportUnlock')))){
    if($step[0] -ne $Only){continue}
    $log="$out/import-$($step[0]).log"
    $opts=@("$root/Shadyport.uproject",'-unattended','-nosplash','-nop4','-NoLiveCoding','-NoAnalytics','-multiprocess',"-abslog=$log",'-run=pythonscript',"-script=$($step[1])")+$step[2]
    $p=& "$root/Tools/Invoke-ShadyportEditor.ps1" -FilePath "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $opts -WindowStyle Hidden
    if(!$p.WaitForExit(280000)){$p.Kill();throw 'timeout'}
    Select-String -Path $log -Pattern 'LOCKPICKS|LogPython|Traceback|MaterialEditor.*Error|Failed to compile' | Select-Object -Last 14 | ForEach-Object Line
    if($p.ExitCode){$code=$p.ExitCode}
}
exit $code
