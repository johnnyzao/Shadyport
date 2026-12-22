# Run-over checks in the TestZone. -Shots also captures the fall and the stand-up of the local player.
# -Project tests an isolated copy that is already built.
param([string]$EngineRoot=$env:UE_ROOT,[switch]$Shots,[string]$Project)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$EngineRoot) {
    $version=(Get-Content -Raw (Join-Path $root 'Shadyport.uproject') | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$copy=[bool]$Project
if (!$copy) { $Project=Join-Path $root 'Shadyport.uproject' }
$run=(New-Item -ItemType Directory -Path (Join-Path $root ('output/run-over-'+[guid]::NewGuid().ToString('N')))).FullName
$log=Join-Path $run 'run-over.log'
Write-Host $log
$commands=if ($Shots) { "t.MaxFPS 60,Shadyport.TestRunOverShots $($run.Replace('\','/'))" } else { 't.MaxFPS 60,Shadyport.TestRunOver,Shadyport.TestRunOverDrive' }
$view=if ($Shots) { @('-RenderOffscreen','-windowed','-ResX=960','-ResY=540','-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384') } else { @('-nullrhi') }
$options=@(('"'+$Project+'"'),'/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1','-game')+$view+@(
    '-Multiprocess','-NoLiveCoding','-NoSteam','-NoSound','-unattended','-NoCrashDialog','-NoAnalytics','-nosplash','-nop4','-forcelogflush',
    ('-UserDir="'+$run+'"'),('-abslog="'+$log+'"'),('-ExecCmds="'+$commands+'"'))
$end=if ($Shots) { 'SHADYPORT_RUNOVER_SHOTS (done|no local)' } else { 'SHADYPORT_RUNOVER_DRIVE (done|FAIL (no mark|spawn))' }
$exe=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$p=if ($copy) { Start-Process -FilePath $exe -ArgumentList $options -WindowStyle Hidden -PassThru }
else { & (Join-Path $root 'Tools/Invoke-ShadyportEditor.ps1') -FilePath $exe -ArgumentList $options }
try {
    $limit=(Get-Date).AddSeconds(180)
    while (!(Select-String -LiteralPath $log -Pattern $end -Quiet -ErrorAction SilentlyContinue)) {
        if ($p.HasExited) { throw "Unreal exited early ($($p.ExitCode)). See $log" }
        if ((Get-Date) -gt $limit) { throw "Run-over timeout. See $log" }
        Start-Sleep -Milliseconds 500
    }
} finally { if (!$p.HasExited) { Stop-Process -Id $p.Id -Force } }
$lines=@(Select-String -LiteralPath $log -Pattern 'SHADYPORT_RUNOVER|Fatal error|Assertion failed|Ensure condition failed').Line
$lines
if ($lines -cmatch 'FAIL|no local|Fatal error|Assertion failed|Ensure condition failed') { throw "Run-over checks failed. See $log" }
Write-Output "Run-over PASS: $log"
