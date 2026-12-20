[CmdletBinding()]
param([string]$EngineRoot=$env:UE_ROOT,[int]$Port=18064,[ValidateRange(0,200)][int]$LagMs=0,[switch]$KeepCaptures)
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
$passed=$false
$jobs=@{}
function Start-TyrePeer([string]$role,[string]$travel) {
    $log=Join-Path $dir "$role.log"
    $options='-ShadyportDamageNet -ShadyportTyreNet -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -multiprocess -NoSaveConfig -NoAssetRegistryCacheWrite'
    if ($role -eq 'late') { $options+=' -ShadyportTyreLate' }
    if ($LagMs) { $options+=" -PktLag=$LagMs" }
    $options+=' -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+(Join-Path $dir $role)+'" -abslog="'+$log+'"'
    $arguments='"'+$project+'" '+$travel+' '+$options
    $jobs[$role]=& (Join-Path $PSScriptRoot '../Tools/Invoke-ShadyportEditor.ps1') -FilePath $exe -ArgumentList $arguments
}
function Wait-TyreLine([string]$role,[string]$pattern,[int]$seconds) {
    $end=(Get-Date).AddSeconds($seconds)
    while ($true) {
        Start-Sleep -Seconds 1
        foreach ($peer in @($jobs.Keys)) {
            $bad=Select-String -LiteralPath (Join-Path $dir "$peer.log") -Pattern 'TYRE_NET FAIL|Fatal error|Assertion failed|Ensure condition failed' -ErrorAction SilentlyContinue
            if ($bad) { throw "$peer failed: $($bad[0].Line)" }
            if ($jobs[$peer].HasExited) { throw "$peer exited" }
        }
        $found=Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern $pattern -ErrorAction SilentlyContinue
        if ($found) { return $found[-1] }
        if ((Get-Date) -gt $end) { throw "$role did not log $pattern" }
    }
}
try {
    try { $held=$mutex.WaitOne(900000) } catch [Threading.AbandonedMutexException] { $held=$true }
    if (!$held) { throw 'Unreal queue timeout' }
    if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "Port $Port busy" }
    $dir=(New-Item -ItemType Directory -Force -Path (Join-Path $root ('output/tyre-net-'+[guid]::NewGuid().ToString('N')))).FullName
    Start-TyrePeer server "/Game/Shadyport/Maps/TestZone?Admin?Parque -server -nullrhi -port=$Port -MULTIHOME=127.0.0.1"
    $end=(Get-Date).AddSeconds(240)
    do {
        Start-Sleep -Seconds 1
        if ($jobs.server.HasExited -or (Get-Date) -gt $end) { throw 'Server startup failed' }
    } until (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.server.Id -ErrorAction SilentlyContinue)
    $client='127.0.0.1:'+$Port+'?Profile={0} -game -RenderOffscreen -windowed -ResX=1280 -ResY=720 -ExecCmds="t.MaxFPS 45"'
    Start-TyrePeer first ($client -f 0)
    $expected=(Wait-TyreLine server 'TYRE_SERVER LATE hits=(\d+)' 600).Matches[0].Groups[1].Value
    $steps=@(Select-String -LiteralPath (Join-Path $dir 'first.log') -Pattern 'TYRE_CLIENT OK')
    $drives=@(Select-String -LiteralPath (Join-Path $dir 'first.log') -Pattern 'TYRE_DRIVE client OK')
    $models=9
    foreach ($model in 0..($models-1)) {
        foreach ($step in 0..4) {
            if (@($steps | Where-Object { $_.Line -match "model=$model step=$step\b" }).Count -ne 1) { throw "Missing or duplicate model=$model step=$step" }
        }
        foreach ($run in 0..5) {
            if (@($drives | Where-Object { $_.Line -match "model=$model run=$run\b" }).Count -ne 1) { throw "Missing or duplicate model=$model run=$run" }
        }
    }
    if ($steps.Count -ne 5*$models -or $drives.Count -ne 6*$models) { throw "Incomplete: $($steps.Count) steps, $($drives.Count) drives" }
    # This client joins after the damage, so it only knows what replication tells it.
    Start-TyrePeer late ($client -f 1)
    $late=(Wait-TyreLine late 'TYRE_LATE hits=(\d+) .*' 180).Matches[0]
    if ($late.Groups[1].Value -ne $expected -or $late.Value -notmatch 'armoured=1 first=1 fourth=0') { throw "Late client: $($late.Value)" }
    Select-String -LiteralPath (Join-Path $dir 'server.log') -Pattern 'TYRE_DRIVE server.*' | ForEach-Object { $_.Matches[0].Value }
    Select-String -LiteralPath (Join-Path $dir 'first.log') -Pattern 'TYRE_CLIENT OK.*' | ForEach-Object { $_.Matches[0].Value }
    Write-Output $late.Value
    Write-Output "PASS $models models, $($steps.Count) tyre steps, $($drives.Count) drives, late client, requested lag $LagMs ms"
    $passed=$true
} catch {
    foreach ($role in @($jobs.Keys)) {
        Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern 'TYRE_|Error:|Fatal|Join request|Join succeeded' -ErrorAction SilentlyContinue |
            Select-Object -Last 8 -ExpandProperty Line
    }
    throw
} finally {
    foreach ($p in $jobs.Values) { if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() } }
    if ($dir -and (Split-Path -Leaf $dir) -match '^tyre-net-[a-f0-9]{32}$') {
        if ($KeepCaptures) { Write-Output $dir } else { Remove-Item -LiteralPath $dir -Recurse -Force }
    }
    if ($held) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
