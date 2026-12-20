$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$ue=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
& "$ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$root/Shadyport.uproject" -run=pythonscript "-script=$PSScriptRoot/import_outfit.py" -AllowCommandletRendering -RenderOffscreen -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -NoAssetRegistryCacheWrite -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 "-abslog=$PSScriptRoot/ue.log" *> "$PSScriptRoot/stdout.log"
exit $LASTEXITCODE
