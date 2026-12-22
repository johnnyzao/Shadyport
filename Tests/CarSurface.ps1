<# Look at and measure a dressed car. Run through the queue:
python Tools/RunTest.py -n 1 -- Tests/CarSurface.ps1 -Car auroch -Coat 3
-Coat 0..4 is white, black, grey, midnight blue, red. -Worn breaks the glass and the tyres of one side. -Doors runs the side door test, which only covers the Lambo. The other cars use the modes Panels, Drive and Sides of Tests/Auroch.ps1.
-Compare measures eight parked cars undressed and dressed, twice each, from the same place (use -n 4, nothing else may be running). Pictures and log: output/car-<name>. #>
param([Parameter(Mandatory)][string]$Car,[int]$Coat=0,[switch]$Worn,[switch]$Doors,[switch]$Compare,
    [ValidateSet('TestZone','PortoGaia','Marina')][string]$Map='TestZone')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ids=@{lambo=7;auroch=10;tartan=11;stern=12;nightline=13;kouki=14;sopra=15;rennard=16;proxity=17;ironhorn=18}
if (!$ids.ContainsKey($Car)) { throw "Unknown car $Car" }
function Invoke-Car([string]$Name,[string]$Extra,[int]$Fps) {
    $out=New-Item -ItemType Directory -Force "$root\output\car-$Name"; $log="$($out.FullName)\game.log"
    $place=if ($Map -eq 'TestZone') {'TestZone?Admin?Parque?Profile=1'} else {"$Map`?Profile=1"}
    $job=if ($Doors) {'-DoorTestExit'} else {"-ShadyportWalkthrough -InspectCar=$($ids[$Car]) -LamboInspect=car-$Name"}
    $cmd="t.MaxFPS $Fps"; if ($Doors) {$cmd+=',Shadyport.TestSideDoors'}
    $f="`"$root\Shadyport.uproject`" /Game/Shadyport/Maps/$place -game $job $Extra -ModelContextProtocolPort=$(18730+$ids[$Car]) -RenderOffscreen -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 -ResX=1280 -ResY=720 -windowed -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -NoSteam -unattended -NoCrashDialog -Multiprocess -forcelogflush -ExecCmds=`"$cmd`" -UserDir=`"$($out.FullName)\Profile`" -abslog=`"$log`""
    $p=& "$root\Tools\Invoke-ShadyportEditor.ps1" -FilePath 'E:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' -ArgumentList $f
    if (!$p.WaitForExit(170000)) { $p.Kill(); throw "$Name timeout" }
    "$Name exit $($p.ExitCode)"
    Select-String $log -Pattern 'LAMBO_ROW|LAMBO_WORN|DOOR_TEST|Fatal|Assertion' | ForEach-Object Line | Select-Object -Last 8
    if ($p.ExitCode) { throw "$Name failed" }
}
if (!$Compare) {
    $extra="-CarCoat=$Coat"; if ($Worn) {$extra+=' -LamboWorn'}
    Invoke-Car "$Car-$Map-$Coat$(if ($Worn) {'-worn'})$(if ($Doors) {'-doors'})" $extra 45
    return
}
$fleet="$root\Content\Shadyport\Fleet"; $plain="$root\Assets\Vehicles\$Car\Plain"; $keep="$root\output\car-$Car-installed"
$names=Get-ChildItem "$plain\*.fvc" | ForEach-Object Name
if (!$names) { throw "No undressed files in $plain" }
New-Item -ItemType Directory -Force $keep | Out-Null
$names | ForEach-Object { Copy-Item "$fleet\$_" $keep -Force }
try {
    foreach ($n in 1..4) {
        $kind=('plain','dressed')[($n+1)%2]; $from=if ($kind -eq 'plain') {$plain} else {$keep}
        $names | ForEach-Object { Copy-Item "$from\$_" $fleet -Force }
        Invoke-Car "$Car-$Map-compare-$n-$kind" '-LamboRow=8 -FIXEDSEED' 0
    }
} finally { $names | ForEach-Object { Copy-Item "$keep\$_" $fleet -Force } }
