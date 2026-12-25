[CmdletBinding()]
param([string]$EngineRoot=$env:UE_ROOT,[int]$Port=17982,[ValidateRange(0,200)][int]$LagMs=0,[switch]$KillFeed,[switch]$FeedRadius,[switch]$Knock,[switch]$Bleed,[switch]$Repair,[switch]$KeepLogs,[switch]$Vest,[ValidateRange(0,58)][int]$From=0,[ValidateRange(0,8)][int]$KillWeapon=0,[switch]$ReloadSwap,[switch]$ManualReloadSwap,[switch]$AllReloadSwaps,[switch]$PartialReloadSwap,
    [ValidateRange(0,100)][int]$LossPct=0,[switch]$DelayReloadSwaps)
if ($DelayReloadSwaps -and (!$AllReloadSwaps -or !$LossPct -or $PartialReloadSwap)) { throw 'Delayed swaps require all empty pairs with packet loss' }
if ($PartialReloadSwap) {
    $AllReloadSwaps=$true
}
if ($AllReloadSwaps) { $ReloadSwap=$true }
if ($ManualReloadSwap) { $ReloadSwap=$true }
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
function Start-DamagePeer([string]$role,[string]$travel) {
    $log=Join-Path $dir "$role.log"
    $options='-ShadyportDamageNet -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -multiprocess -NoSaveConfig -NoAssetRegistryCacheWrite'
    $options+=' -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+(Join-Path $dir $role)+'" -abslog="'+$log+'"'
    if ($Vest) { $options+=" -ShadyportVestNet" }
    if ($ReloadSwap) { $options+=' -ReloadSwapNet' }
    if ($ManualReloadSwap) { $options+=' -ManualReloadSwap' }
    if ($DelayReloadSwaps) { $options+=' -DelayReloadSwaps' }
    if ($AllReloadSwaps) { $options+=' -AllReloadSwaps' }
    if ($PartialReloadSwap) { $options+=' -PartialReloadSwap' }
    if ($From) { $options+=" -ShadyportNetFrom=$From" }
    if ($FeedRadius) { $options+=' -ShadyportFeedRadius' }
    if ($KillFeed) { $options+=" -ShadyportKillNet -KillWeapon=$KillWeapon" }
    if ($Bleed) { $options+=" -ShadyportKillBleed" }
    if ($Repair) { $options=$options.Replace('-ShadyportDamageNet','-ShadyportRepairNet') }
    if ($LagMs) { $options+=" -PktLag=$LagMs" }
    if ($LossPct) { $options+=" -PktLoss=$LossPct" }
    if ($LossPct -and $AllReloadSwaps -and !$PartialReloadSwap) { $options+=' -SwapLossCheck' }
    $arguments='"'+$project+'" '+$travel+' '+$options
    $jobs[$role]=& (Join-Path $PSScriptRoot '../Tools/Invoke-ShadyportEditor.ps1') -FilePath $exe -ArgumentList $arguments
}
try {
    try { $held=$mutex.WaitOne(900000) } catch [Threading.AbandonedMutexException] { $held=$true }
    if (!$held) { throw 'Unreal queue timeout' }
    if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "Port $Port busy" }
    $dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/damage-net-'+[guid]::NewGuid().ToString('N')))).FullName
    # -Knock and -Bleed use the Alpha-Tester room, where the kit's syringe knocks everyone before the elimination.
    $room=if ($Repair -or $Knock -or $Bleed) {'?Alpha'} else {'?Admin?Parque'}
    Start-DamagePeer server "/Game/Shadyport/Maps/TestZone$room -server -nullrhi -port=$Port -MULTIHOME=127.0.0.1"
    $end=(Get-Date).AddSeconds(180)
    do {
        Start-Sleep -Seconds 1
        if ($jobs.server.HasExited -or (Get-Date) -gt $end) { throw 'Server startup failed' }
    } until (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.server.Id -ErrorAction SilentlyContinue)
    $clients=@('first','second')
    if ($FeedRadius) { $clients+='observer' }
    foreach ($role in $clients) {
        $profile=if ($role -eq 'second') {1} else {0}
        Start-DamagePeer $role ('127.0.0.1:'+$Port+'?Profile='+$profile+' -game -RenderOffscreen -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 -windowed -ResX=960 -ResY=540 -ExecCmds="t.MaxFPS 45"')
    }
    if ($ReloadSwap) {
        $end=(Get-Date).AddSeconds(180)
        if ($AllReloadSwaps) { $end=(Get-Date).AddSeconds(540) }
        do {
            Start-Sleep -Seconds 1
            foreach ($role in $jobs.Keys) { if ($jobs[$role].HasExited) { throw "$role exited" } }
            $events=@(Get-ChildItem -LiteralPath $dir -Filter '*.log' | Select-String 'SWAP_NET ' | ForEach-Object { $_.Line })
            if ($events -match 'SWAP_NET FAIL' -or (Get-Date) -gt $end) { $events; throw 'Reload swap failed or timed out' }
        } until (($events -match 'SWAP_NET PASS').Count -eq 3)
        if ($AllReloadSwaps -and ($events -match 'SWAP_NET PASS .*pairs=28').Count -ne 3) { throw 'Incomplete weapon coverage' }
        if ($AllReloadSwaps -and $LossPct -and ($events -match 'SWAP_NET packets .*lost=[1-9]').Count -ne 3) {
            throw 'Missing packet loss evidence'
        }
        if ($PartialReloadSwap) {
            if (($events -match 'SWAP_NET partial_key').Count -ne 28 -or
                ($events -match 'SWAP_NET retained .*empty_only=0').Count -ne 84) { throw 'Incomplete partial magazine evidence' }
        } elseif ($AllReloadSwaps -and $LossPct) {
            if (($events -match 'SWAP_NET delivery').Count -ne 28 -or ($events -match 'SWAP_NET balance').Count -ne 56) {
                throw 'Missing delivery or ammunition evidence'
            }
            if ($DelayReloadSwaps -and ($events -match 'SWAP_NET debited').Count -ne 28) { throw 'Missing delayed requests' }
            if ($events -match 'SWAP_NET delivery .*late=1') { $events; throw 'Reload remained complete after switching' }
        } elseif ($AllReloadSwaps) {
            $auto=if ($ManualReloadSwap) {0} else {1}
            if (($events -match "SWAP_NET restart .*auto=$auto ").Count -ne 84 -or
                ($events -match 'SWAP_NET full case=').Count -ne 84 -or
                ($events -match 'SWAP_NET return_key').Count -ne (28*(1-$auto))) { throw 'Incomplete return evidence' }
        }
        if ($ManualReloadSwap -and $PartialReloadSwap) {
            if (($events -match 'SWAP_NET partial_return_key').Count -ne 28 -or
                ($events -match 'SWAP_NET second_r .*empty_only=0').Count -ne 84) { throw 'Incomplete second R evidence' }
        } elseif ($ManualReloadSwap -and $AllReloadSwaps) {
            if (($events -match 'SWAP_NET manual case=\d+ auto=0 empty=1 key=R').Count -ne 28) { throw 'Missing manual reload requests' }
        } elseif ($ManualReloadSwap -and (($events -match 'SWAP_NET manual_restart').Count -ne 3 -or
            ($events -match 'SWAP_NET empty .*pressed_r=1').Count -ne 1)) { throw 'Manual reload evidence missing' }
        $events
        return
    }
    if ($FeedRadius) {
        $end=(Get-Date).AddSeconds(180)
        do {
            Start-Sleep -Seconds 1
            foreach ($role in $jobs.Keys) { if ($jobs[$role].HasExited) { throw "$role exited" } }
            $sequences=@(foreach ($role in $clients) {
                $log=Join-Path $dir "$role.log"
                if (Test-Path -LiteralPath $log) {
                    Select-String -LiteralPath $log -Pattern 'FEED_RADIUS sequence=' | ForEach-Object { $_.Line }
                }
            })
            if ((Get-Date) -gt $end) { throw 'Kill feed radius timeout' }
        } until ($sequences.Count -ge 3)
        $sequences
        if (($sequences -match 'sequence=01234 assist=1').Count -ne 2 -or
            ($sequences -match 'sequence=0134 assist=1').Count -ne 1) { throw 'Incorrect kill feed recipients' }
        Write-Output 'PASS 150 m inclusive XY radius, distant killer and helper, victim, no duplicates'
        return
    }
    if ($Repair) {
        $end=(Get-Date).AddSeconds(180)
        do {
            Start-Sleep -Seconds 1
            foreach ($role in $jobs.Keys) { if ($jobs[$role].HasExited) { throw "$role exited" } }
            $events=@(Get-ChildItem -LiteralPath $dir -Filter '*.log' | Select-String 'REPAIR_NET (PASS|FAIL)')
            if ($events -match 'REPAIR_NET FAIL') { throw 'Repair network check failed' }
            if ((Get-Date) -gt $end) { throw 'Repair network check timed out' }
        } until (($events -match 'PASS server').Count -eq 2 -and ($events -match 'PASS observer').Count -eq 2 -and ($events -match 'PASS owner').Count -eq 1)
        $events.Line
        return
    }
    if ($KillFeed) {
        $end=(Get-Date).AddSeconds(170)
        do {
            Start-Sleep -Seconds 1
            $done=0
            foreach ($role in $jobs.Keys) {
                if ($jobs[$role].HasExited) { throw "$role exited" }
                $log=Join-Path $dir "$role.log"
                if (!(Test-Path -LiteralPath $log)) { continue }
                $expected=if ($role -eq 'server') {'SHADYPORT_KILLNET hp=0'} else {if ($Knock -and !$Bleed) {'SHADYPORT_KILLFEED drawn roles=0/1 head=1 .*rows=1'} else {'SHADYPORT_KILLFEED drawn roles=0/1 head=1 smoke=1 blind=1 rows=1'}}
                $events=Select-String -LiteralPath $log -Pattern 'SHADYPORT_KILLNET|SHADYPORT_KILLFEED|Fatal error|Assertion failed|Ensure condition failed'
                if ($events) {
                    if ($events.Count -ne 1 -or $events[0].Line -notmatch $expected) { throw "$role unexpected event $events" }
                    ++$done
                }
            }
            if ((Get-Date) -gt $end) { throw 'Kill feed timeout' }
        } until ($done -eq 3)
        Start-Sleep -Seconds 2
        if (($Knock -or $Bleed) -and !(Select-String -LiteralPath (Join-Path $dir 'server.log') -Pattern 'SHADYPORT_KILLDOWN knocked=1')) { throw 'The victim was never knocked' }
        if ($Knock -or $Bleed) {
            # Exactly one knock cue, only for the player who knocked, and before the kill cue.
            $heard=@{}
            foreach ($role in $clients) {
                $heard[$role]=@(Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern 'SHADYPORT_(KNOCK|KILL)_CUE' | ForEach-Object { $_.Matches[0].Groups[1].Value }) -join ','
            }
            if ($heard.first -ne 'KNOCK,KILL' -or $heard.second) { throw "Unexpected cues: first=$($heard.first) second=$($heard.second)" }
            Write-Output 'PASS one knock cue and one kill cue, only for the player who knocked'
        }
        Write-Output "PASS fatal headshot through smoke while blinded on both clients"
        return
    }
    $end=(Get-Date).AddSeconds(170)
    do {
        Start-Sleep -Seconds 1
        $done=0
        foreach ($role in $jobs.Keys) {
            $log=Join-Path $dir "$role.log"
            if ($jobs[$role].HasExited) { throw "$role exited" }
            if (!(Test-Path -LiteralPath $log)) { continue }
            $lines=Select-String -LiteralPath $log -Pattern 'SHADYPORT_NET FAIL|Fatal error|Assertion failed|SHADYPORT_NET DONE|Ensure condition failed'
            if ($lines -match 'FAIL|Fatal|Assertion|Ensure') { throw "$role failed" }
            if ($lines -match 'SHADYPORT_NET DONE') { ++$done }
        }
        if ((Get-Date) -gt $end) { throw 'Damage test timeout' }
    } until ($done -eq 3)
    $expectedCount=if ($Vest) {5} else {59-$From}
    $matrix=@{}
    foreach ($role in $jobs.Keys) {
        $rows=Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern 'SHADYPORT_NET OK role=(\w+) case=(\d+) value=(\d+)'
        if ($rows.Count -ne $expectedCount) { throw "Incomplete $role" }
        foreach ($row in $rows) {
            $g=$row.Matches[0].Groups
            $matrix.Add(($g[1].Value+'-'+$g[2].Value),[int]$g[3].Value)
        }
    }
    foreach ($i in $From..($From+$expectedCount-1)) {
        $v=$matrix["server-$i"]
        if ($null -eq $v -or $v -ne $matrix["attacker-$i"] -or $v -ne $matrix["victim-$i"]) { throw "Mismatch $i" }
    }
    if ($Vest) { Write-Output 'PASS 5/5 vest damage, HUD digits and head markers'; return }
    foreach ($peer in 'first','second') {
        $frames=@(Select-String -LiteralPath (Join-Path $dir "$peer.log") -Pattern 'SHADYPORT_REST role=(attacker|victim) up=(-?\d+\.\d+)')
        if ($frames.Count -ne 6) { throw "Expected three pose frames per obstruction on $peer, got $($frames.Count)" }
        Write-Output $frames[0].Line
        $side=$frames[0].Matches[0].Groups[1].Value
        $samples=foreach ($frame in $frames) {
            $fields=$frame.Matches[0].Groups
            if ($fields[1].Value -ne $side -or [double]$fields[2].Value -le -0.45) {
                throw "Folded weapon at rest on $peer at $($frame.Line)"
            }
            $fields[2].Value
        }
        Write-Output "REST $side $($samples -join ',')"
    }
    Write-Output "PASS $expectedCount/$expectedCount server = HUD = victim, requested lag $LagMs ms"
    Write-Output (($From..58 | ForEach-Object { $matrix["server-$_"] }) -join ',')
} catch {
    $KeepLogs=$true
    foreach ($role in $jobs.Keys) {
        Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern 'REPAIR_NET|SHADYPORT_FOLD|SHADYPORT_NET|Error:|Fatal|Failure|Join succeeded|Join request' -ErrorAction SilentlyContinue |
            Select-Object -Last 6 -ExpandProperty Line
    }
    throw
} finally {
    foreach ($p in $jobs.Values) { if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() } }
    if ($KeepLogs) { Write-Output "Logs $dir" }
    if (!$KeepLogs -and $dir -and (Split-Path -Parent $dir) -eq (Join-Path $root 'output') -and (Split-Path -Leaf $dir) -match '^damage-net-[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $dir -Recurse -Force
    }
    if ($held) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
