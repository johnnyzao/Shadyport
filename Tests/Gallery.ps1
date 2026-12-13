[CmdletBinding()]
param(
    [string]$Executable,
    [string]$EngineRoot=$env:UE_ROOT,
    [string]$ExportDirectory,
    [string]$CaptureDirectory,
    [switch]$Range,
    [switch]$Perspective,
    [switch]$Accessories,
    [switch]$Track,
    [switch]$Fleet,
    [switch]$DebugGame,
    [ValidateRange(640,3840)][int]$Width=1280,
    [ValidateRange(480,2160)][int]$Height=800,
    [ValidateSet(74,84,94,104)][int]$RangeFov=84,
    [ValidateSet(10,30,60,120)][int]$Fps=60,
    [switch]$FixedStep,
    [switch]$WithAudio
)
$ErrorActionPreference='Stop'
if ($Fleet) { $Track=$true }
if ($Range -and $Track) { throw 'Choose either Range or Track.' }
if ($Fleet -and ($WithAudio -or $CaptureDirectory)) { throw 'Fleet verifies driving and contact without recording.' }
if ($Perspective -and (!$Range -or $Accessories -or $WithAudio)) { throw 'Use Perspective with Range only.' }
if ($Accessories -and (!$Range -or $WithAudio)) { throw 'Use Accessories with Range, without audio capture.' }
if ($FixedStep -and ((!$Range -and !$Track) -or $WithAudio)) { throw 'FixedStep is a silent Doca simulation. Capture audio in real time.' }
if ($DebugGame -and $Executable) { throw 'DebugGame uses the project editor.' }
$root=Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'Output.ps1')
$dockBinary=$null
if ($DebugGame -and ($Range -or $Track)) {
    $manifest=Join-Path $root 'Binaries/Win64/UnrealEditor-Win64-DebugGame.modules'
    $filename=(Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json).Modules.Fuga
    $dockBinary=Get-Item -LiteralPath (Join-Path $root "Binaries/Win64/$filename")
    $startHash=(Get-FileHash -LiteralPath $dockBinary.FullName).Hash
}
function Save-FugaDockTestHash {
    if ($dockBinary -and ($output -match ('InternalLoadLibrary.*'+[regex]::Escape($dockBinary.Name))) -and
            ((Get-FileHash -LiteralPath $dockBinary.FullName).Hash -eq $startHash)) {
        # A different session may edit Source while the game is under test.
        # Only attest the actual unchanged binary loaded by this run.
        $dock=if ($Track) {'08'} else {'07'}
        Set-Content -LiteralPath (Join-Path $root "Saved/Doca$dock-tested.sha256") -Value $startHash -Encoding ascii
    }
}
$prefix=''
if (!$Executable) {
    $project=Join-Path $root 'Fuga.uproject'
    if (!$EngineRoot) {
        $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
        $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
    }
    $Executable=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    if ($DebugGame) { $Executable=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame-Cmd.exe' }
    $prefix='"'+$project+'" '
}
$run=New-Item -ItemType Directory -Path (Join-Path $root ('output/gallery-'+[guid]::NewGuid().ToString('N')))
$process=$null
try {
    $log=Join-Path $run.FullName 'run.log'
    $flags='-game -GalleryTest -RenderOffscreen -windowed -ResX=1152 -ResY=720 -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -NoSound -forcelogflush -ExecCmds="t.MaxFPS 60"'
    if ($prefix) {
        # Do not compete with the player's editor or another offscreen test on port 8000.
        $flags+=if ($Fleet) { ' -ModelContextProtocolPort=18376' } elseif ($Track) { ' -ModelContextProtocolPort=18373' } elseif ($Range) { ' -ModelContextProtocolPort=18372' } else { ' -ModelContextProtocolPort=18371' }
    }
    if ($Range) { $flags='/Game/Fuga/Maps/Treino '+$flags.Replace('-GalleryTest','-FugaRangeTest') }
    if ($Perspective) { $flags+=' -FugaRangePerspective' }
    if ($DebugGame) { $flags+=' -Multiprocess' }
    if ($Accessories) { $flags+=' -FugaKitTest -MultiprocessSaveConfig' }
    if ($DebugGame -and !$Range -and !$Track) {
        # The wardrobe test saves and reads back its private GalleryTest.ini.
        # Multiprocess silently drops writes unless the process opts in.
        $flags+=' -MultiprocessSaveConfig'
    }
    if ($Range) {
        $flags=$flags.Replace('-ResX=1152 -ResY=720',"-ResX=$Width -ResY=$Height -RangeFov=$RangeFov")
        $flags=$flags.Replace('t.MaxFPS 60','DisableAllScreenMessages,t.MaxFPS 60')
    }
    if ($Track) {
        $flags='/Game/Fuga/Maps/Mostruario '+$flags.Replace('-GalleryTest','-FugaTrackTest')
        $flags=$flags.Replace('t.MaxFPS 60','DisableAllScreenMessages,t.MaxFPS 60')
        $flags=$flags.Replace('-ResX=1152 -ResY=720',"-ResX=$Width -ResY=$Height")
    }
    if ($Fleet) {
        $flags=$flags.Replace('/Game/Fuga/Maps/Mostruario','/Game/Fuga/Maps/Treino?Pista').Replace('-FugaTrackTest','-FugaFleetTest')
    }
    $flags=$flags.Replace('t.MaxFPS 60',"t.MaxFPS $Fps")
    if ($FixedStep) {
        # Exercise the same interaction window at exact game deltas, independently
        # of GPU throughput. This does not measure rendered frames per wall second.
        $flags="-UseFixedTimeStep -FPS=$Fps "+$flags.Replace("t.MaxFPS $Fps",'t.MaxFPS 0')
    }
    if ($WithAudio) { $flags=$flags.Replace(' -NoSound ', ' -AudioMixer ') }
    if (($Track -or $Range) -and $WithAudio -and $CaptureDirectory) {
        # RenderOffscreen never gains focus. Override just this test process.
        $flags+=' -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0 -ini:GameUserSettings:[Fuga.MatchSettings]:MasterVolume=100'
    }
    $flags+=' -UserDir="'+(Join-Path $run.FullName 'player')+'"'
    if ($ExportDirectory) {
        $flags+=' -FleetExport="'+(Resolve-FugaTestOutput $ExportDirectory)+'"'
    }
    if ($CaptureDirectory) {
        $folder=Resolve-FugaTestOutput $CaptureDirectory
        $flags+=' -GalleryShots="'+$folder+'"'
    }
    $process=Start-Process -FilePath $Executable -ArgumentList ($prefix+$flags+' -abslog="'+$log+'"') -WorkingDirectory $root -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(540000)) {throw 'Gallery timeout'}
    $output=Get-Content -LiteralPath $log -Encoding utf8
    if ($Fleet) {
        $output | Select-String 'FUGA_FLEET_TEST|Fatal error|: Error:' | ForEach-Object {$_.Line}
        if ($process.ExitCode -ne 0 -or !($output -match 'FUGA_FLEET_TEST PASS') -or
            @($output -match 'FUGA_FLEET_TEST (drift|wall|pair)=').Count -ne 12 -or
            ($output -match 'FUGA_FLEET_TEST FAIL|Fatal error|Ensure condition failed|: Error:')) {
            throw "Fleet failed ($($process.ExitCode))"
        }
        return
    }
    if ($Track) {
        $output | Select-String 'FUGA_TRACK|InternalLoadLibrary.*UnrealEditor-Fuga-|Audio Buffer Underrun|Error:|Fatal error|Failed to find|Warning: Failed to load|Ensure condition|Game class is|LoadMap:' | Select-Object -Last 42 | ForEach-Object {$_.Line}
        if ($WithAudio -and $CaptureDirectory -and
            (!($output -match 'FUGA_TRACK_TEST mix samples=') -or ($output -match 'peak=0\.000$'))) {
            throw 'The recorded track mix is missing or silent.'
        }
        if ($process.ExitCode -ne 0 -or !($output -match 'FUGA_TRACK_TEST PASS step=9') -or
            !($output -match 'FUGA_TRACK_TEST wall stop.*burnt=0') -or !($output -match 'FUGA_TRACK_TEST radial burnt=1') -or
            !($output -match 'FUGA_TRACK_TEST parked cars=2 speed=0/0 presets=0') -or
            @($output -match 'FUGA_TRACK_TEST lateral=').Count -ne 6 -or
            !($output -match 'FUGA_TRACK_TEST duel.*burnt=0') -or
            ($FixedStep -and !($output -match "FUGA_TRACK_TEST sampled_fps=$Fps\.00 ")) -or
            !($output -match 'FUGA_TRACK ready lanes=9') -or ($WithAudio -and !($output -match 'FUGA_TRACK ready lanes=9 audio=1')) -or
            ($output -match 'FUGA_TRACK_TEST FAIL|Fatal error|Ensure condition failed|: Error:')) {
            throw "Track failed ($($process.ExitCode))"
        }
        Save-FugaDockTestHash
        return
    }
    $output | Select-String 'GALLERY_TEST|FUGA_ESTALEIRO|FUGA_RANGE|FUGA_GALLERY|Error:|Fatal error|Failed to find|Warning: Failed to load|Ensure condition|Game class is|LoadMap:' | Select-Object -Last 25 | ForEach-Object {$_.Line}
    if ($Range) {
        if ($CaptureDirectory) {
            $output | Where-Object { $_ -match 'FUGA_RANGE|Audio Buffer Underrun|InternalLoadLibrary.*UnrealEditor-Fuga.*dll' } |
                Set-Content -Encoding utf8 -LiteralPath (Join-Path $folder 'range-test.log')
        }
        if ($FixedStep -and !($output -match "FUGA_RANGE_TEST PASS .*sampled_fps=$Fps\.00 ")) {
            throw "Doca did not run at the requested fixed simulation rate of $Fps Hz."
        }
        if ($Perspective) {
            if ($process.ExitCode -ne 0 -or !($output -match 'FUGA_RANGE_TEST PASS step=42') -or
                @($output -match 'FUGA_RANGE_PERSPECTIVE model=[1-7] direct=1 ads=1 restored=1').Count -ne 7 -or
                ($output -match 'FUGA_RANGE_TEST FAIL|Fatal error|Ensure condition failed|: Error:')) {
                throw 'Range perspective test failed.'
            }
            return
        }
        if ($Accessories) {
            if ($process.ExitCode -ne 0 -or !($output -match 'FUGA_RANGE_TEST PASS step=42') -or
                @($output -match 'FUGA_RANGE_STYLE ok=').Count -ne 7 -or
                ($output -match 'FUGA_RANGE_TEST FAIL|Fatal error|Ensure condition failed|: Error:')) {
                throw 'Accessory test failed'
            }
            return
        }
        if ($WithAudio -and $CaptureDirectory -and
            (($output -match 'FUGA_RANGE_TEST mix samples=').Count -ne 13 -or
             ($output -match 'FUGA_RANGE_AB ').Count -ne 12 -or
             !(Test-Path -LiteralPath (Join-Path $folder 'range.wav')))) {
            throw 'The Doca comparison is incomplete.'
        }
        if ($WithAudio -and $CaptureDirectory) {
            # An underrun can leave a non-silent but truncated WAV even after a successful input test.
            & python -B (Join-Path $PSScriptRoot 'measure_range.py') $folder
            if ($LASTEXITCODE -ne 0) { throw 'Doca mix failed. Check captured duration, silence, peaks and LUFS.' }
        }
        if ($process.ExitCode -ne 0 -or !($output -match 'FUGA_RANGE_TEST PASS') -or
            !($output -match 'FUGA_RANGE ready models=7 tiles=5 world=Treino fps_rules=2') -or
            ($output -match 'FUGA_RANGE_MODEL ok=').Count -ne 7 -or
            ($output -match 'FUGA_RANGE_CLICK model=').Count -ne 7 -or
            ($output -match 'FUGA_RANGE_ACCURACY model=[1-7] posture=(standing|crouch|slow-aim|walk) events=[23] max_delta=').Count -ne 28 -or
            !($output -match 'FUGA_RANGE_FAN empty_center=1 side_hits=2 trails=7 cost=1') -or
            ($output -match 'FUGA_RANGE_ADS model=').Count -ne 7 -or
            !($output -match 'FUGA_RANGE_COMPARE model=1 .*attempts=7 .*muted=1 blind=1') -or
            !($output -match 'FUGA_RANGE_COMPARE model=3 .*attempts=1 plates=3 muted=1 blind=1') -or
            ($output -match 'FUGA_RANGE_TEST FAIL|Fatal error|Ensure condition failed|: Error:')) {
            throw "Range failed ($($process.ExitCode))"
        }
        Save-FugaDockTestHash
        return
    }
    # The wardrobe loads Bruma textures at runtime. A fallback can hide an incomplete cook.
    $missing=$output -match '(Failed to find object|Failed to load|Couldn.t find file for package).*/Game/Fuga/(Art/Bruma|Pessoas/Retrato)/'
    if ($missing) { throw ("Missing wardrobe assets in the gallery: " + ($missing -join [Environment]::NewLine)) }
    if ($output -match 'Material /Game/Fuga/Art/Palette/.*missing usage flag InstancedStaticMeshes') {
        throw 'A pavilion material was replaced with the default material.'
    }
    if (!($output -match 'GALLERY_TEST menu art=loaded')) { throw 'Menu background not loaded.' }
    if ($process.ExitCode -ne 0 -or !($output -match 'GALLERY_TEST PASS') -or ($output -match 'GALLERY_TEST FAIL|Fatal error|Ensure condition failed|\bSet new viewmode: Wireframe|: Error:')) {
        throw "Gallery failed ($($process.ExitCode))"
    }
} finally {
    if ($process -and !$process.HasExited) { $process.Kill(); $process.WaitForExit() }
    $cleanup=(Resolve-Path -LiteralPath $run.FullName).Path
    if ([IO.Path]::GetDirectoryName($cleanup) -eq (Resolve-Path -LiteralPath (Join-Path $root 'output')).Path -and
        [IO.Path]::GetFileName($cleanup) -match '^gallery-[0-9a-f]{32}$') {
        Remove-Item -LiteralPath $cleanup -Recurse -Force
    }
}
