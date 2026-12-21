# python Tools/RunTest.py -n 2 -- Tests/DuffelDrop.ps1
param([int]$Port=18437,[string]$EngineRoot=$env:UE_ROOT)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$EngineRoot) {
    $EngineRoot=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
}
$exe=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/duffel-net-'+[guid]::NewGuid().ToString('N')))).FullName
Write-Output $dir
$jobs=@{}
function Start-DuffelPeer([string]$role,[string]$url) {
    $argsList=@(
        ('"'+(Join-Path $root 'Shadyport.uproject')+'"'),$url,'-game','-RenderOffscreen','-windowed','-ResX=1280','-ResY=720',
        '-ShadyportDamageNet','-ShadyportDropNet','-NoSound','-nosplash','-nop4','-NoLiveCoding','-unattended','-NoSteam',
        '-NoAnalytics','-NoCrashDialog','-forcelogflush','-multiprocess','-NoSaveConfig','-NoAssetRegistryCacheWrite',
        '-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384','-ExecCmds="t.MaxFPS 30"',
        ('-ModelContextProtocolPort='+($Port+10+$jobs.Count)),('-UserDir="'+(Join-Path $dir $role)+'"'),
        ('-DropFolder="'+$dir+'"'),('-abslog="'+(Join-Path $dir "$role.log")+'"')
    )
    $jobs[$role]= & "$root/Tools/Invoke-ShadyportEditor.ps1" -FilePath $exe -ArgumentList $argsList -WindowStyle Hidden
}
function Wait-DuffelCondition([scriptblock]$condition) {
    $end=(Get-Date).AddSeconds(480)
    while (!(& $condition)) {
        foreach ($role in $jobs.Keys) { if ($jobs[$role].HasExited) { throw "$role exited" } }
        if ((Get-Date) -gt $end) { throw "Timeout waiting for $condition" }
        Start-Sleep -Seconds 2
    }
}
try {
    if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "Port $Port busy" }
    Start-DuffelPeer host "/Game/Shadyport/Maps/TestZone?listen?Alpha?Profile=0 -port=$Port -MULTIHOME=127.0.0.1"
    Wait-DuffelCondition { Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $jobs.host.Id -ErrorAction SilentlyContinue }
    Start-DuffelPeer client "127.0.0.1:${Port}?Profile=1"
    Wait-DuffelCondition {
        (Test-Path "$dir/client.log") -and (Select-String "$dir/client.log" -Pattern 'DROP_NET collected kits=3' -Quiet) -and
        (Select-String "$dir/host.log" -Pattern 'DROP_NET server kits=0' -Quiet)
    }
    foreach ($role in $jobs.Keys) {
        $log=Get-Content "$dir/$role.log" -Raw
        $log -split "`n" | Select-String 'DROP_NET'
        if ($log -match 'M_CashStack.*(missing usage flag|Default Material will be used)|Failed to compile Material.*M_CashStack') {
            throw "Cash stack material failed in $role.log"
        }
        if ($log -match 'Fatal error|Assertion failed|Ensure condition failed' -or $log -notmatch 'Build Configuration: Development') { throw "Check $role.log" }
    }
    if (!(Test-Path "$dir/duffel.png")) { throw 'Missing client image' }
    foreach ($pattern in 'death=1','server kits=3 mesh=SM_Duffel_Drop','client mesh=SM_Duffel_Drop slots=4 reach=1','cash=SM_CashStack instances=18','opened kits=3') {
        if (!(Select-String "$dir/*.log" -Pattern "DROP_NET $pattern" -Quiet)) { throw "Missing $pattern" }
    }
    Write-Output 'PASS Duffel drop replicated and three kits transferred'
} finally {
    foreach ($job in $jobs.Values) { if (!$job.HasExited) { $job.Kill(); $job.WaitForExit() } }
}
