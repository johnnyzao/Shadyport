param([string]$EngineRoot=$env:UE_ROOT)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$EngineRoot) {
    $version=(Get-Content -Raw (Join-Path $root 'Shadyport.uproject') | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$run=New-Item -ItemType Directory -Path (Join-Path $root ('output/fleet-lineup-'+[guid]::NewGuid().ToString('N')))
$log=Join-Path $run.FullName 'lineup.log'
Write-Host $log
$options=@(
    ('"'+$root+'/Shadyport.uproject"'), '/Game/Shadyport/Maps/Baia', '-FleetLineup', '-game',
    '-RenderOffscreen', '-windowed', '-ResX=1366', '-ResY=768', '-Multiprocess',
    '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384', '-NoLiveCoding', '-NoSteam',
    '-NoSound', '-unattended', '-NoCrashDialog', '-NoAnalytics', '-nosplash', '-nop4',
    ('-UserDir="'+$run.FullName+'"'), ('-abslog="'+$log+'"'), '-ExecCmds="t.MaxFPS 60,quit"'
)
$p=& (Join-Path $root 'Tools/Invoke-ShadyportEditor.ps1') -FilePath (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.exe') -ArgumentList $options
if (!$p.WaitForExit(180000)) { throw "FleetLineup timeout, PID $($p.Id). See $log" }
$lines=Get-Content -LiteralPath $log
$ids=@(foreach ($line in $lines) {
    if ($line -match 'FLEET_ROW (\d+) ') { [int]$Matches[1] }
})
if ($p.ExitCode -ne 0 -or ($ids -join ',') -ne '1,2,3,4,5,0,6,7,8,9' -or
    ($lines -match 'Fatal error|SHADYPORT_FLEET invalid chassis|EXCEPTION_ACCESS_VIOLATION')) {
    throw "FleetLineup failed (exit $($p.ExitCode), models $ids). See $log"
}
Write-Output "FleetLineup PASS ($ids)"
