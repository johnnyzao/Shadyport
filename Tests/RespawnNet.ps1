[CmdletBinding()]
param([string]$EngineRoot=$env:UE_ROOT,[string]$Project,[int]$Port=17986,[switch]$Listen,[switch]$Head,[ValidateRange(0,200)][int]$LagMs=0,[switch]$KeepLogs)
# A shot aimed with the reticle lands on a still victim 12 m away, before the shooter dies and after the respawn.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=if ($Project) {(Resolve-Path -LiteralPath $Project).Path} else {Join-Path $root 'Shadyport.uproject'}
if (!$EngineRoot) {
    $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$exe=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$mutex=[Threading.Mutex]::new($false,'Local\FUGA-Unreal-20261213')
$held=$false
$jobs=@{}
function Start-Peer([string]$role,[string]$travel) {
    $log=Join-Path $dir "$role.log"
    $options='-ShadyportDamageNet -ShadyportRespawnNet -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -multiprocess -NoSaveConfig -NoAssetRegistryCacheWrite'
    if ($Head) { $options+=' -ShadyportRespawnHead' }
    $options+=' -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+(Join-Path $dir $role)+'" -abslog="'+$log+'"'
    if ($LagMs) { $options+=" -PktLag=$LagMs" }
    $jobs[$role]=& (Join-Path $PSScriptRoot '../Tools/Invoke-ShadyportEditor.ps1') -FilePath $exe -ArgumentList ('"'+$project+'" '+$travel+' '+$options)
}
try {
    try { $held=$mutex.WaitOne(900000) } catch [Threading.AbandonedMutexException] { $held=$true }
    if (!$held) { throw 'Unreal queue timeout' }
    if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "Port $Port busy" }
    $dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/respawn-net-'+[guid]::NewGuid().ToString('N')))).FullName
    # -Listen: the attacker hosts an alpha TestZone room, as players do; otherwise a dedicated server.
    if ($Listen) { Start-Peer server "/Game/Shadyport/Maps/TestZone?listen?Alpha?Profile=0 -game -RenderOffscreen -windowed -ResX=960 -ResY=540 -port=$Port -MULTIHOME=127.0.0.1 -ExecCmds=`"t.MaxFPS 45`"" }
    else { Start-Peer server "/Game/Shadyport/Maps/TestZone?Admin?Parque -server -nullrhi -port=$Port -MULTIHOME=127.0.0.1" }
    $end=(Get-Date).AddSeconds(180)
    do {
        Start-Sleep -Seconds 1
        if ($jobs.server.HasExited -or (Get-Date) -gt $end) { throw 'Server startup failed' }
    } until (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.server.Id -ErrorAction SilentlyContinue)
    foreach ($role in @(if ($Listen) {'victim'} else {'attacker','victim'})) {
        $profile=if ($role -eq 'victim') {1} else {0}
        Start-Peer $role ('127.0.0.1:'+$Port+'?Profile='+$profile+' -game -RenderOffscreen -windowed -ResX=960 -ResY=540 -ExecCmds="t.MaxFPS 45"')
    }
    $end=(Get-Date).AddSeconds(200)
    do {
        Start-Sleep -Seconds 1
        foreach ($role in $jobs.Keys) { if ($jobs[$role].HasExited) { throw "$role exited" } }
        $bad=Select-String -LiteralPath (Get-ChildItem -LiteralPath $dir -Filter '*.log').FullName -Pattern 'Fatal error|Assertion failed|Ensure condition failed'
        if ($bad) { throw "Crash: $($bad[0].Line)" }
        if ((Get-Date) -gt $end) { throw 'Respawn test timeout' }
    } until (Select-String -LiteralPath (Join-Path $dir 'server.log') -Pattern 'SHADYPORT_RESPAWN role=server DONE' -Quiet)
    Start-Sleep -Seconds 1
    foreach ($role in @(if ($Listen) {'server'} else {'server','attacker'})) {
        Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern 'SHADYPORT_RESPAWN' | ForEach-Object { $_.Line -replace '^.*SHADYPORT_RESPAWN ','' }
    }
    $shots=@(Select-String -LiteralPath (Join-Path $dir 'server.log') -Pattern 'role=server life=(\d) shot=(\d) loss=(\d+)')
    if ($shots.Count -ne 4) { throw "Expected 4 shots, got $($shots.Count)" }
    $missed=@($shots | Where-Object { [int]$_.Matches[0].Groups[3].Value -le 0 })
    if ($missed) { throw "Missed: $(($missed | ForEach-Object { 'life='+$_.Matches[0].Groups[1].Value+' shot='+$_.Matches[0].Groups[2].Value }) -join ', ')" }
    # The camera the client shot from must be the one the server rebuilds (a knock's stand-up must not ride along).
    $attacker=Join-Path $dir $(if ($Listen) {'server.log'} else {'attacker.log'})
    $gaps=@(Select-String -LiteralPath $attacker -Pattern 'role=client life=(\d) shot=(\d) third=.* gap=([\d.]+)')
    if ($gaps.Count -ne 4) { throw "Expected 4 camera checks, got $($gaps.Count)" }
    $off=@($gaps | Where-Object { [double]$_.Matches[0].Groups[3].Value -gt 10 })
    if ($off) { throw "Camera off the server camera: $(($off | ForEach-Object { 'life='+$_.Matches[0].Groups[1].Value+' gap='+$_.Matches[0].Groups[3].Value }) -join ', ')" }
    Write-Output 'PASS 4/4 shots land under the reticle before and after the respawn, camera within 10 cm of the server camera'
} catch {
    $KeepLogs=$true
    throw
} finally {
    foreach ($p in $jobs.Values) { if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() } }
    if ($KeepLogs) { Write-Output "Logs $dir" }
    if (!$KeepLogs -and $dir -and (Split-Path -Parent $dir) -eq (Join-Path $root 'output') -and (Split-Path -Leaf $dir) -match '^respawn-net-[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $dir -Recurse -Force
    }
    if ($held) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
