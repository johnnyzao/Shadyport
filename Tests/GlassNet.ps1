[CmdletBinding()]
param([string]$EngineRoot=$env:UE_ROOT,[int]$Port=17982,[ValidateRange(0,200)][int]$LagMs=0,[switch]$Windshield,[switch]$AllPanes,[switch]$DebugGame)
if ($AllPanes -and $Windshield) { throw 'Choose either -AllPanes or -Windshield.' }
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Shadyport.uproject'
if (!$EngineRoot) {
    $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$binary=if ($DebugGame) { 'UnrealEditor-Win64-DebugGame-Cmd.exe' } else { 'UnrealEditor-Cmd.exe' }
$exe=Join-Path $EngineRoot "Engine/Binaries/Win64/$binary"
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing Unreal executable $exe" }
$mutex=[Threading.Mutex]::new($false,'Local\FUGA-Unreal-20261213')
$held=$false
$jobs=@{}
function Start-DamagePeer([string]$role,[string]$travel) {
    $log=Join-Path $dir "$role.log"
    $options='-ShadyportGlassNet -ShadyportDamageNet -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -multiprocess -NoSaveConfig -NoAssetRegistryCacheWrite'
    $options+=' -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+(Join-Path $dir $role)+'" -abslog="'+$log+'"'
    if ($Windshield) { $options+=' -ShadyportWindshield' }
    if ($AllPanes) { $options+=' -ShadyportAllPanes' }
    if ($LagMs) { $options+=" -PktLag=$LagMs" }
    $arguments='"'+$project+'" '+$travel+' '+$options
    $jobs[$role]=Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList $arguments -WindowStyle Hidden -PassThru
}
try {
    try { $held=$mutex.WaitOne(900000) } catch [Threading.AbandonedMutexException] { $held=$true }
    if (!$held) { throw 'Unreal queue timeout' }
    if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "Port $Port busy" }
    $dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/glass-net-'+[guid]::NewGuid().ToString('N')))).FullName
    Write-Output $dir
    Start-DamagePeer server "/Game/Shadyport/Maps/Baia -server -nullrhi -port=$Port -MULTIHOME=127.0.0.1"
    $end=(Get-Date).AddSeconds(180)
    do {
        Start-Sleep -Seconds 1
        if ($jobs.server.HasExited -or (Get-Date) -gt $end) { throw 'Server startup failed' }
    } until (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.server.Id -ErrorAction SilentlyContinue)
    foreach ($role in 'first','second') {
        $profile=if ($role -eq 'second') {1} else {0}
        Start-DamagePeer $role ('127.0.0.1:'+$Port+'?Profile='+$profile+' -game -RenderOffscreen -windowed -ResX=1280 -ResY=720 -ExecCmds="t.MaxFPS 45"')
    }
    $end=(Get-Date).AddSeconds(170)
    do {
        Start-Sleep -Seconds 1
        $done=0
        foreach ($role in $jobs.Keys) {
            $log=Join-Path $dir "$role.log"
            if ($jobs[$role].HasExited) { throw "$role exited" }
            if (!(Test-Path -LiteralPath $log)) { continue }
            $lines=Select-String -LiteralPath $log -Pattern 'GLASS_CLIENT FAIL|GLASS_SERVER FAIL|Fatal error|Assertion failed|GLASS_NET PASS|Ensure condition failed'
            if ($lines -match 'FAIL|Fatal|Assertion|Ensure') { throw "$role failed" }
            if ($lines -match 'GLASS_NET PASS') { ++$done }
        }
        if ((Get-Date) -gt $end) { throw 'Damage test timeout' }
    } until ($done -eq 3)
    foreach ($role in 'first','second') {
        $steps=Select-String -Path "$dir/$role.log" -Pattern 'GLASS_CLIENT OK'
        if ($AllPanes) {
            $index=0
            $inventory=15,63,13,63,255,63
            for ($model=0; $model -lt $inventory.Count; $model++) {
                $masks=@(0)
                for ($bit=1; $bit -le 128; $bit*=2) {
                    if ($inventory[$model] -band $bit) { $masks+=($masks[-1] -bor $bit) }
                }
                $masks+=0
                for ($stage=0; $stage -lt $masks.Count; $stage++) {
                    if ($index -ge $steps.Count -or $steps[$index].Line -notmatch "model=$model step=$stage mask=$($masks[$stage]) triangles=(\d+) ") {
                        throw "$role missing model $model stage $stage"
                    }
                    $count=[int]$Matches[1]
                    if (!$stage) { $intact=$count }
                    elseif ($masks[$stage] -and $count -ge $previous) { throw "$role model $model stage $stage no mesh loss" }
                    elseif (!$masks[$stage] -and $count -ne $intact) { throw "$role model $model incomplete repair" }
                    $previous=$count
                    $index++
                }
            }
            if ($index -ne 45 -or $steps.Count -ne $index) { throw "$role unexpected steps" }
        } elseif ($steps.Count -ne 18) { throw "$role incomplete" }
    }
    if ($AllPanes) { Write-Output "PASS 6 models, 33 panes, $index stages per client, 2 clients" }
    else { Write-Output 'PASS 6 models, 3 stages, 2 clients' }
} finally {
    foreach ($p in $jobs.Values) { if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() } }
    if ($held) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
