$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
$ue=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$shots=Join-Path $root ('output/rua-wardrobe-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $shots | Out-Null
$log=Join-Path $shots 'wardrobe.log'
$argsUE=@(('"'+$root+'\Shadyport.uproject"'),'/Game/Shadyport/Maps/Menu','-game','-ShadyportWardrobe',('-StreetOutfitShots="'+$shots+'"'),'-RenderOffscreen','-unattended','-nosplash','-nop4','-NoSound','-NoLiveCoding','-NoAnalytics','-ResX=1280','-ResY=720','-windowed','-ForceRes','-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384',('-abslog="'+$log+'"'))
$p=Start-Process -FilePath "$ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $argsUE -WindowStyle Hidden -PassThru -WorkingDirectory $root
if(!$p.WaitForExit(360000)){ $p.Kill(); $p.WaitForExit(); throw 'Wardrobe check timeout' }
Select-String -Path $log -Pattern 'STREET_PROBE|SHADYPORT_WARDROBE|Build Configuration|Fatal error' | ForEach-Object {$_.Line}
if($p.ExitCode -or !(Select-String -Path $log -Pattern 'STREET_PROBE PASS' -Quiet)){throw "Failed $log"}
