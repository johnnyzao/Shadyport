# Enters TestZone and opens a room in one process and joins it from another.
# Use -Mismatch to check that a guest with another version is told so.
# Use -ExpectVersion to check the version number inside the tested game.
# Use -Executable with the packaged Shadyport/Binaries/Win64/Shadyport.exe to test the delivery itself.
[CmdletBinding()]
param([string]$EngineRoot=$env:UE_ROOT,[int]$Port=17994,[ValidateRange(0,200)][int]$LagMs=0,
    [ValidateSet('Development','DebugGame')][string]$Configuration='Development',[switch]$KeepShots,[switch]$TeamsOnly,[switch]$Cars,[switch]$Sales,[string]$Executable,[switch]$Mismatch,[string]$ExpectVersion)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Shadyport.uproject'
if (!$EngineRoot -and !$Executable) {
    $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
if ($Executable) { $exe=(Resolve-Path -LiteralPath $Executable).Path; $prefix='' }
else {
    $name='UnrealEditor-Cmd.exe'
    $exe=Join-Path $EngineRoot "Engine/Binaries/Win64/$name"
    $prefix='"'+$project+'" '
}
$mutex=[Threading.Mutex]::new($false,'Local\FUGA-Unreal-20261213')
$held=$false
$jobs=[ordered]@{}
$passed=$false
function Start-AlphaPeer([string]$role) {
    $log=Join-Path $dir "$role.log"
    $options="-game -NoShadyportBooking -ShadyportAlphaNet=$role -ShadyportAlphaPort=$Port -ShadyportAlphaShots=`"$dir`" -RenderOffscreen -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 -windowed -ResX=1280 -ResY=720 -ExecCmds=`"t.MaxFPS 45`""
    $options+=' -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -multiprocess -NoAssetRegistryCacheWrite'
    $options+=' -ModelContextProtocolPort='+($Port+10+$jobs.Count)+' -UserDir="'+(Join-Path $dir $role)+'" -abslog="'+$log+'"'
    if ($role -eq 'host') { $options+=" -port=$Port" }
    if ($Mismatch -and $role -eq 'guest') { $options+=' -ini:Game:[/Script/EngineSettings.GeneralProjectSettings]:ProjectVersion=9.9.9' }
    if ($LagMs) { $options+=" -PktLag=$LagMs" }
    $map='/Game/Shadyport/Maps/Menu'
    if ($TeamsOnly -or $Cars -or $Sales) {
        if ($Sales) { $options+=' -TestRoomSales' }
        if ($Cars) { $options+=' -TestRoomCars' }
        $map='/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit'
        $options+=' -TestRoomTeams'
        if ($role -eq 'guest') { $options=$options.Replace('-ResY=720','-ResY=800 -ForceRes') }
    }
    $jobs[$role]=& (Join-Path $PSScriptRoot '../Tools/Invoke-ShadyportEditor.ps1') -FilePath $exe -ArgumentList ($prefix+$map+' '+$options)
}
function Wait-AlphaLine([string]$role,[string]$pattern,[int]$seconds) {
    $end=(Get-Date).AddSeconds($seconds)
    while ((Get-Date) -lt $end) {
        Start-Sleep -Milliseconds 500
        foreach ($peer in @($jobs.Keys)) {
            $log=Join-Path $dir "$peer.log"
            if (!(Test-Path -LiteralPath $log)) { continue }
            $bad=Select-String -LiteralPath $log -Pattern 'ALPHA_NET FAIL|Fatal error|Assertion failed|Ensure condition failed' | Select-Object -First 1
            if ($bad) { throw "$peer $($bad.Line)" }
        }
        $log=Join-Path $dir "$role.log"
        if ((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern $pattern -Quiet)) { return }
        if ($jobs[$role].HasExited) { throw "$role exited before $pattern" }
    }
    throw "$role timed out before $pattern"
}
try {
    try { $held=$mutex.WaitOne(900000) } catch [Threading.AbandonedMutexException] { $held=$true }
    if (!$held) { throw 'Unreal queue timeout' }
    if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "Port $Port busy" }
    $dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/alpha-net-'+[guid]::NewGuid().ToString('N')))).FullName
    Start-AlphaPeer host
    Wait-AlphaLine host "ALPHA_NET room port=$Port" 240
    if ($Executable) {
        $configLine = Select-String -LiteralPath (Join-Path $dir 'host.log') -Pattern 'LogInit: Build Configuration:' | Select-Object -First 1
        if (!$configLine -or $configLine.Line -notmatch 'LogInit: Build Configuration:\s+Development\s*$') {
            throw "Alpha requires a confirmed Development build. Found: $($configLine.Line)"
        }
        Write-Output 'PASS packaged Alpha configuration: Development'
    }
    if ($ExpectVersion -and !(Select-String -LiteralPath (Join-Path $dir 'host.log') -SimpleMatch "Set ProjectVersion to $ExpectVersion." -Quiet)) {
        throw "The game does not have version $ExpectVersion."
    }
    Start-AlphaPeer guest
    if ($Mismatch) {
        Wait-AlphaLine guest 'SHADYPORT_CONNECTION VERSION' 120
        Start-Sleep -Seconds 1
        Write-Output 'PASS a guest with another version is refused and told why'
        return
    }
    Wait-AlphaLine host 'ALPHA_NET DONE' 300
    Wait-AlphaLine guest 'ALPHA_NET DONE' 90
    foreach ($role in $jobs.Keys) {
        Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern 'ALPHA_NET (OK|entries).*' | ForEach-Object { $_.Matches[0].Value }
    }
    Write-Output "PASS TestZone room, requested lag $LagMs ms"
    $passed=$true
    if ($KeepShots) { Write-Output "SHOTS $dir" }
} catch {
    foreach ($role in $jobs.Keys) {
        Select-String -LiteralPath (Join-Path $dir "$role.log") -Pattern 'ALPHA_NET|SHADYPORT_ALPHA|SHADYPORT_CONNECTION|Fatal|Assertion|Ensure|NetworkFailure|TravelFailure' -ErrorAction SilentlyContinue |
            Select-Object -Last 14 | ForEach-Object { "$role $($_.Line)" }
    }
    throw
} finally {
    foreach ($p in $jobs.Values) { if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() } }
    if ($dir -and (Split-Path -Parent $dir) -eq (Join-Path $root 'output') -and (Split-Path -Leaf $dir) -match '^alpha-net-[a-f0-9]{32}$') {
        if ($Sales) { Write-Output "Sale evidence $dir" }
        elseif ($KeepShots) { Get-ChildItem -LiteralPath $dir | Where-Object Extension -ne '.png' | Remove-Item -Recurse -Force }
        else { Remove-Item -LiteralPath $dir -Recurse -Force }
    }
    if ($held) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
