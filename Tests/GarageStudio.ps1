param([string]$EngineRoot=$env:UE_ROOT)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$EngineRoot) {
    $version=(Get-Content -Raw (Join-Path $root 'Shadyport.uproject') | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$run=New-Item -ItemType Directory -Path (Join-Path $root ('output/studio-test-'+[guid]::NewGuid().ToString('N')))
$log=Join-Path $run.FullName 'studio.log'
Write-Host $log
# PrintGarage bypasses stored thumbnails, forcing the same Pose path as a cache miss.
$options=@(
    ('"'+$root+'/Shadyport.uproject"'), '/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit', '-game',
    '-RenderOffscreen', '-windowed', '-ResX=1280', '-ResY=720', '-Multiprocess',
    '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384', '-NoLiveCoding', '-NoSteam',
    '-NoSound', '-unattended', '-NoCrashDialog', '-NoAnalytics', '-nosplash', '-nop4',
    ('-UserDir="'+$run.FullName+'"'), ('-abslog="'+$log+'"'), '-seconds=60', '-ExecCmds="t.MaxFPS 60,Shadyport.PrintGarage"'
)
$p=& (Join-Path $root 'Tools/Invoke-ShadyportEditor.ps1') -FilePath (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.exe') -ArgumentList $options
if (!$p.WaitForExit(240000)) { throw "Garage studio timeout, PID $($p.Id). See $log" }
$lines=Get-Content -LiteralPath $log
$saved=$lines | Select-String 'Garage prints saved in .*[/\\](garage-[0-9a-f]{32})' | Select-Object -Last 1
if ($p.ExitCode -ne 0 -or !$saved -or ($lines -match 'Garage print failed|Fatal error|Assertion failed|Ensure condition failed')) {
    throw "Garage studio failed (exit $($p.ExitCode)). See $log"
}
$folder=Join-Path $root ('output/'+$saved.Matches[0].Groups[1].Value)
foreach ($id in 8..19) { # car<ID+1>, from the Lambo on
    $image=Get-Item -LiteralPath (Join-Path $folder "car$id.bgra")
    if ($image.Length -ne 768*480*4) { throw "Incomplete portrait $id in $folder" }
}
$hashes=8..19 | ForEach-Object { (Get-FileHash -LiteralPath (Join-Path $folder "car$_.bgra")).Hash }
if (@($hashes | Select-Object -Unique).Count -ne 12) { throw 'Two garage cars produced identical portraits.' }
Write-Output "Garage studio PASS (12 distinct portraits): $folder"
