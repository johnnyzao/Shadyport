[CmdletBinding()]
param([string]$EngineRoot=$env:UE_ROOT,[int]$Port=19221,[ValidateRange(0,200)][int]$LagMs=0,[switch]$LowGraphics,[ValidateRange(10,120)][int]$ObserverFPS=120,
    [ValidateRange(0,11)][int]$FleetOffset=0,[switch]$Packaged,[switch]$HeadlessObserver,[switch]$AllModels,[ipaddress]$ServerAddress="127.0.0.1",[string]$JoinRun)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Shadyport.uproject'
if (!$EngineRoot) { $EngineRoot=Join-Path $HOME 'Epic Games/UE_5.9' }
$editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/fleet-sync-'+[guid]::NewGuid().ToString('N')))).FullName
Write-Output "Logs $dir"
$jobs=@{}
$joining=[bool]$JoinRun
$lan=!([ipaddress]::IsLoopback($ServerAddress))
if ($ServerAddress.AddressFamily -ne "InterNetwork" -or $ServerAddress.IPAddressToString -eq "0.0.0.0") {throw "Use a specific IPv4 address"}
if ($HeadlessObserver -and ($lan -or $LowGraphics -or $ObserverFPS -ne 120)) {throw "Headless comparison requires normal local graphics"}
if ($joining -and !$lan) {throw "Specify the host LAN address"}
if ($lan) {
    if ($LowGraphics -or $ObserverFPS -ne 120) {throw "LAN performance runs require normal graphics and symmetric clients"}
    $AllModels=$true
    if ($joining) {
        $JoinRun=(Resolve-Path -LiteralPath $JoinRun).Path
        if ((Split-Path $JoinRun -Leaf) -notmatch "^fleet-sync-[a-f0-9]{32}$") {throw "Invalid run folder"}
        $hostInfo=Get-Content -Raw -LiteralPath "$JoinRun/host.json" | ConvertFrom-Json
        if ($hostInfo.pc -eq $env:COMPUTERNAME -or $hostInfo.port -ne $Port -or $hostInfo.ip -ne $ServerAddress.IPAddressToString -or $hostInfo.lag -ne $LagMs) {throw "Host, port or delay mismatch"}
        if (Test-Path "$JoinRun/second.joined") {throw "Run already joined"}
    }
}
if ($Packaged) {
    if ($lan) {throw "Packaged performance runs use local peers"}
    $editor=(Resolve-Path (Join-Path $root "Builds/Shadyport/Windows/Shadyport/Binaries/Win64/Shadyport.exe")).Path
    $packageHash=(Get-FileHash -LiteralPath $editor -Algorithm SHA256).Hash
    Write-Output "Windows Development $editor SHA256 $packageHash"
    Set-Content -LiteralPath "$dir/executable.sha256" -Value $packageHash
}
# ShadyportFleetSync.inl: two cars per garage model, 16 steps each, three final steps and the pairs.
$models=12
$slots=2*$models
$expected=$slots*(16*$models+3+8*$(if ($AllModels) {$models} else {1}))
function Start-FleetPeer([string]$role,[string]$travel){
    $log=Join-Path $dir "$role.log"
    $options='-FleetSync -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -multiprocess -NoSaveConfig -NoAssetRegistryCacheWrite'
    $options+=' -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+(Join-Path $dir $role)+'" -abslog="'+$log+'"'
    if ($LowGraphics -and $role -ne "server") {
        $options+=" -NoRayTracing -ini:Engine:[SystemSettings]:r.ShadowQuality=0,[SystemSettings]:r.DynamicGlobalIlluminationMethod=0,[SystemSettings]:r.ReflectionMethod=0,[SystemSettings]:r.AntiAliasingMethod=0"
    }
    if ($AllModels) {$options+=" -FleetAllFPS -FleetOffset=$FleetOffset"}
    if (!$Packaged) {$options+=" -forcelogflush"}
    if ($joining) {$options+=' -FleetAckDir="'+$JoinRun+'"'}
    if ($LagMs) { $options+=" -PktLag=$LagMs" }
    $arguments=$travel+' '+$options
    if (!$Packaged) {$arguments='"'+$project+'" '+$arguments}
    $jobs[$role]=& (Join-Path $root 'Tools/Invoke-ShadyportEditor.ps1') -FilePath $editor -ArgumentList $arguments
    if ($Packaged) {
        $proc=$jobs[$role]
        $deadline=(Get-Date).AddSeconds(30)
        do {
            $proc.Refresh()
            if ($proc.HasExited) {throw "$role exited at startup with code $($proc.ExitCode)"}
            $loaded=$proc.Path
            if (!$loaded) {Start-Sleep -Milliseconds 100}
        } until ($loaded -or (Get-Date) -gt $deadline)
        if ($loaded -ne $editor -or (Get-FileHash -LiteralPath $editor).Hash -ne $packageHash) {
            throw "Unexpected packaged binary for $role ($loaded vs $editor)"
        }
        Write-Output "$role Shadyport.exe PID $($jobs[$role].Id)"
        return
    }
    $module=($jobs[$role].Modules | Where-Object ModuleName -like 'UnrealEditor-Shadyport*.dll').ModuleName
    Write-Output "$role $module"
    if (!$module -or (!$joining -and $role -ne 'server' -and $module -ne $script:buildName)) {throw 'Module mismatch'}
    $script:buildName=$module
    if ($lan -and $role -ne "first") {
        $hash=(Get-FileHash -LiteralPath "$root/Binaries/Win64/$module").Hash
        if ($joining) {
            if ($hostInfo.hash -ne $hash) {throw "Different game binaries"}
        } else {
            @{pc=$env:COMPUTERNAME;ip=$ServerAddress.IPAddressToString;port=$Port;lag=$LagMs;hash=$hash} | ConvertTo-Json | Set-Content "$dir/host.json"
        }
    }
}
try {
    if (!$joining -and (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue)) { throw "Port $Port busy" }
    # Keep the three launches on one module, then release the queue during play.
    $launchGate=[Threading.Mutex]::new($false,'Local\ShadyportEditorStartup')
    if (!$Packaged) {
        try { $null=$launchGate.WaitOne() } catch [Threading.AbandonedMutexException] {}
    }
    try {
    if (!$joining) {
    $hostTravel=if ($Packaged) {"/Game/Shadyport/Maps/TestZone?listen?Alpha?MaxPlayers=4 -FleetListenHost"} else {"/Game/Shadyport/Maps/TestZone?Alpha -server"}
    Start-FleetPeer server "$hostTravel -nullrhi -port=$Port -MULTIHOME=$ServerAddress"
    $end=(Get-Date).AddSeconds(180)
    do {
        Start-Sleep -Seconds 1
        if ($jobs.server.HasExited -or (Get-Date) -gt $end) { throw 'Server startup failed' }
    } until (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.server.Id -ErrorAction SilentlyContinue)
    }
    $clients=if ($joining) {"second"} elseif ($lan) {"first"} else {"first","second"}
    foreach ($role in $clients) {
        if ($HeadlessObserver -and $role -eq "second") {
            Start-FleetPeer second ($ServerAddress.IPAddressToString+':'+$Port+'?Profile=1 -game -nullrhi -FleetHeadless -ExecCmds="t.MaxFPS 60"')
            continue
        }
        $profile=if ($role -eq 'second') {1} else {0}
        # Optional diagnostic for two clients sharing one GPU. Default is symmetric.
        $fps=if ($role -eq "second") {$ObserverFPS} else {120}
        Start-FleetPeer $role ($ServerAddress.IPAddressToString+':'+$Port+'?Profile='+$profile+' -game -RenderOffscreen -windowed -ResX=1280 -ResY=720 -ExecCmds="t.MaxFPS '+$fps+'"')
    }
    } finally { if (!$Packaged) {$launchGate.ReleaseMutex()}; $launchGate.Dispose() }
    $end=(Get-Date).AddSeconds($(if ($AllModels) {1500} else {420}))
    do {
        Start-Sleep -Seconds 2
        $done=0
        foreach ($role in $jobs.Keys) {
            if ($jobs[$role].HasExited) {throw "$role exited"}
            $events=Select-String -LiteralPath "$dir/$role.log" -Pattern 'FLEET_SYNC (FAIL|DONE)|Fatal error|Assertion failed'
            if ($events -match "FAIL|Fatal|Assertion") {
                if ($events -match "Fatal|Assertion") { $null=$jobs[$role].WaitForExit(30000) }
                throw "$role failed $events"
            }
            if ($events -match 'DONE') {++$done}
        }
        if ((Get-Date) -gt $end) {throw 'Fleet sync timeout'}
    } until ($done -eq $jobs.Count)
    if ($joining) {
        # Transfer only the test records, once rendering and measurement have finished.
        Select-String -LiteralPath "$dir/second.log" -Pattern "FLEET_(STATE|SHAPE|FRAME|IDLE|SYNC) " | ForEach-Object {$_.Line} | Set-Content "$JoinRun/second.tmp"
        Rename-Item -LiteralPath "$JoinRun/second.tmp" -NewName "second.log"
        Write-Output "Results delivered to host for comparison"
        return
    }
    if ($lan) {
        while (!(Test-Path "$dir/second.log")) {
            if ((Get-Date) -gt $end) {throw "Missing remote results"}
            Start-Sleep -Seconds 1
        }
    }
    $state=@{}
    $mesh=@{}
    foreach ($role in "first","second","server") {
        $state[$role]=@(Select-String -LiteralPath "$dir/$role.log" -Pattern 'FLEET_STATE .*' | ForEach-Object {$_.Matches[0].Value})
        if ($state[$role].Count -ne $expected) {throw "$role incomplete"}
        if ($HeadlessObserver -and $role -eq "second") {
            if (!(Select-String -Quiet -LiteralPath "$dir/second.log" -Pattern "FLEET_OBSERVER rendering=0")) {throw "Unverified NullRHI observer"}
            continue
        }
        if ($role -ne 'server') {
            $mesh[$role]=@(Select-String -LiteralPath "$dir/$role.log" -Pattern 'FLEET_SHAPE .*' | ForEach-Object {$_.Matches[0].Value})
            if ($mesh[$role].Count -ne $expected) {throw "$role missing meshes"}
        }
    }
    for ($i=0;$i -lt $expected;++$i) {
        foreach ($role in "first","second") {
            if ($state[$role][$i] -cne $state.server[$i]) {throw "Mismatch $role $($state[$role][$i]) server $($state.server[$i])"}
        }
        if ($mesh.first[$i].EndsWith('=00000000')) {throw "Missing rendered mesh at index $i"}
        if (!$HeadlessObserver -and $mesh.first[$i] -cne $mesh.second[$i]) {throw "Mesh mismatch $($mesh.first[$i]) $($mesh.second[$i])"}
    }
    for ($slot=0;$slot -lt $slots;++$slot) {
        $original=($mesh.first[$slot] -split "mesh=")[1]
        if ($mesh.first[$slots*(16*$models+1)+$slot].EndsWith("=$original") -or !$mesh.first[$slots*(16*$models+2)+$slot].EndsWith("=$original")) {
            throw "Unexpected collision or repair geometry in slot $slot"
        }
    }
    if ($AllModels) {& (Join-Path $PSScriptRoot "Measure-FleetFrames.ps1") -Run $dir -FleetOffset $FleetOffset -HeadlessObserver:$HeadlessObserver}
    Write-Output "PASS $LagMs ms, $expected server states matched both clients. Mesh checks on $($mesh.Count) rendering client(s)."
} finally {
    foreach ($p in $jobs.Values) {if (!$p.HasExited) {$p.Kill();$p.WaitForExit()}}
}
