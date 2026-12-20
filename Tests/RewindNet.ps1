[CmdletBinding()]
param([string]$EngineRoot=$env:UE_ROOT,[int]$Port=17992,[ValidateRange(0,500)][int]$LagMs=125,[switch]$KeepLogs)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Shadyport.uproject'
if (!$EngineRoot) {
    $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$exe=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$mutex=[Threading.Mutex]::new($false,'Local\FUGA-Unreal-20261213')
$held=$false
$jobs=@{}
try {
    try { $held=$mutex.WaitOne(900000) } catch [Threading.AbandonedMutexException] { $held=$true }
    if (!$held) { throw 'Unreal queue timeout' }
    if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "Port $Port busy" }
    $dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/rewind-net-'+[guid]::NewGuid().ToString('N')))).FullName
    function Start-RewindPeer([string]$role,[string]$travel,[bool]$server) {
        $log=Join-Path $dir "$role.log"
        $options='-ShadyportDamageNet -ShadyportRewindTest -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -multiprocess -NoSaveConfig -NoAssetRegistryCacheWrite'
        $options+=' -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+(Join-Path $dir $role)+'" -abslog="'+$log+'"'
        # Split the requested RTT between outgoing packets on both peers.
        $options+=" -PktLag=$([Math]::Round($LagMs/2))"
        $jobs[$role]=Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList ('"'+$project+'" '+$travel+' '+$options) -WindowStyle Hidden -PassThru
    }
    Start-RewindPeer server "/Game/Shadyport/Maps/Patio?Admin?Parque -server -nullrhi -port=$Port -MULTIHOME=127.0.0.1" $true
    $end=(Get-Date).AddSeconds(180)
    do { Start-Sleep 1; if ($jobs.server.HasExited -or (Get-Date) -gt $end) { throw 'Server startup failed' } } until (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.server.Id -ErrorAction SilentlyContinue)
    foreach ($role in 'first','second') {
        $profile=if ($role -eq 'second') {1} else {0}
        Start-RewindPeer $role ('127.0.0.1:'+$Port+'?Profile='+$profile+' -game -RenderOffscreen -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 -windowed -ResX=960 -ResY=540') $false
    }
    $end=(Get-Date).AddSeconds(170)
    do {
        Start-Sleep 1
        foreach ($role in $jobs.Keys) { if ($jobs[$role].HasExited) { throw "$role exited" } }
        $logs=@(Get-ChildItem -LiteralPath $dir -Filter '*.log')
        $events=@($logs | Select-String 'SHADYPORT_REWIND_TEST|SHADYPORT_TRAIL_TEST|Fatal error|Assertion failed|Ensure condition failed')
        if ($events -match 'FAIL|Fatal|Assertion|Ensure') { throw "Rewind network test failed: $($events.Line -join '; ')" }
        if ((Get-Date) -gt $end) { throw 'Rewind network test timed out' }
    } until (@($events.Line -match 'event=echo').Count -ge 2)
    $events.Line
    $peer=($events | Where-Object { $_.Line -match 'event=click' } | Select-Object -First 1).Path
    $trail=@(($events | Where-Object Path -eq $peer).Line -match 'event=')
    if ($trail.Count -ne 6) { throw 'Unexpected trail count' }
    foreach ($i in 0,3) {
        if ($trail[$i] -notmatch 'event=click frame=(\d+)') { throw 'Missing trigger' }
        $frame=$Matches[1]
        if ($trail[$i+1] -notmatch "event=show frame=$frame\b" -or $trail[$i+2] -notmatch 'event=echo') { throw 'Late or duplicate trail' }
    }
    if (!($events.Line -match 'clamp=1')) { throw 'Clamp failed' }
    if (@($events.Line -match 'loss=[1-9]').Count -ne 2) { throw 'Expected damage on both targets' }
    $shots=@($events.Line -match 'seconds=')
    if ($shots.Count -ne 2 -or $shots[0] -notmatch 'contacts=1 seated=0 glass=0 liveMiss=1' -or
        $shots[1] -notmatch 'contacts=1 seated=1 glass=[1-9] liveMiss=1') { throw 'Moving target miss or invalid control' }
    foreach ($shot in $shots) {
        if ($shot -notmatch 'seconds=([0-9.]+)' -or [double]$Matches[1] -le 0 -or [double]$Matches[1] -gt 0.225) { throw 'Invalid rewind age' }
    }
    Write-Output "PASS rewind network and local trail at $LagMs ms simulated lag"
} catch {
    $KeepLogs=$true
    if ($dir) { Get-ChildItem -LiteralPath $dir -Filter '*.log' -ErrorAction SilentlyContinue | Select-String 'SHADYPORT_REWIND_TEST|SHADYPORT_TRAIL_TEST|Error:|Fatal|Failure|Join succeeded|Join request' | Select-Object -Last 10 -ExpandProperty Line }
    throw
} finally {
    foreach ($p in $jobs.Values) { if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() } }
    if ($KeepLogs -and $dir) { Write-Output "Logs $dir" }
    if (!$KeepLogs -and $dir -and (Split-Path -Parent $dir) -eq (Join-Path $root 'output') -and (Split-Path -Leaf $dir) -match '^rewind-net-[a-f0-9]{32}$') { Remove-Item -LiteralPath $dir -Recurse -Force }
    if ($held) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
