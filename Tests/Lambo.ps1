param([string]$EngineRoot='E:\EpicGames\UE_5.9',[switch]$DebugGame,[switch]$Inspect,[switch]$Reference,[switch]$CloseUp,[switch]$RegentReference,[switch]$Panels,[switch]$Cabin,[switch]$Tyres)
$ErrorActionPreference='Stop'
$root=(Get-Item (Join-Path $PSScriptRoot '..')).FullName
if ($Reference -and $RegentReference) { throw 'Choose a single reference car' }
if (($Panels -or $Cabin) -and ($Reference -or $RegentReference -or $CloseUp -or ($Panels -and $Cabin))) { throw 'Use -Panels or -Cabin by itself' }
if ($Tyres -and ($Reference -or $RegentReference -or $CloseUp -or $Panels -or $Cabin)) {throw 'Use -Tyres by itself'}
if ($Panels -or $Cabin -or $Tyres) { $Inspect=$true }
if ($Reference -or $RegentReference -or $CloseUp) { $Inspect=$true }
$job='lambo-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff')
$out=New-Item -ItemType Directory -Path (Join-Path $root "output/$job")
$exe=if($DebugGame){'UnrealEditor-Win64-DebugGame-Cmd.exe'}else{'UnrealEditor-Cmd.exe'}
$log=Join-Path $out.FullName 'game.log'
$flags='"'+$root+'\Shadyport.uproject" /Game/Shadyport/Maps/Patio?Admin?Parque?Profile=1 -game -ShadyportWalkthrough -LamboCheck -LamboShots='+$job
if ($Inspect) { $flags=$flags.Replace('-LamboCheck -LamboShots=', '-LamboInspect=') }
if ($CloseUp) { $flags+=' -FleetCloseUp' }
if ($Reference) { $flags+=' -LamboReference' }
if ($RegentReference) { $flags+=' -RegentReference' }
if ($Panels) { $flags+=' -LamboPanels' }
if ($Tyres) { $flags+=' -LamboTyres' }
if ($Cabin) { $flags+=' -LamboCabin' }
$flags+=' -ModelContextProtocolPort=18628 -RenderOffscreen -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 -ResX=1280 -ResY=720 -windowed -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -NoSteam -unattended -NoCrashDialog -Multiprocess -forcelogflush -ExecCmds="t.MaxFPS 45"'
$flags+=' -UserDir="'+$out.FullName+'\Profile" -abslog="'+$log+'"'
$proc=Start-Process -FilePath (Join-Path $EngineRoot "Engine/Binaries/Win64/$exe") -ArgumentList $flags -WindowStyle Hidden -PassThru
Write-Output $log
if (!$proc.WaitForExit(180000)) {
    $proc.Kill()
    throw 'Lambo check timed out'
}
Select-String -Path $log -Pattern 'LAMBO_CHECK|LAMBO_PARTS|SHADYPORT_FLEET selected=lambo' | ForEach-Object Line
if ($Inspect) {
    $slug=if ($Reference) {'mare'} elseif ($RegentReference) {'regente'} else {'lambo'}
    if (!(Select-String -Path $log -SimpleMatch "SHADYPORT_FLEET selected=$slug wheels=4" -Quiet)) {throw "Missing $slug in the yard"}
    $expected=if ($CloseUp) {10} else {4}
    if ($proc.ExitCode -ne 0 -or (Get-ChildItem $out.FullName -Filter 'angle*.png').Count -ne $expected) {throw 'Missing Lambo inspection images'}
    return
}
if ($proc.ExitCode -ne 0 -or !(Select-String -Path $log -SimpleMatch 'LAMBO_CHECK PASS' -Quiet)) {throw 'Lambo check failed'}
