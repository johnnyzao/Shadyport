[CmdletBinding()]
param(
    [switch]$DebugGame,[switch]$City,[switch]$Reload,
    [Parameter(Mandatory)][string]$CaptureDirectory,
    [int]$Width=1280,[int]$Height=720,
    [string]$EngineRoot=$env:UE_ROOT
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Fuga.uproject'
if (!$EngineRoot) {
    $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$exe=if ($DebugGame) {'UnrealEditor-Win64-DebugGame-Cmd.exe'} else {'UnrealEditor-Cmd.exe'}
. (Join-Path $PSScriptRoot 'Output.ps1')
$dest=Resolve-FugaTestOutput $CaptureDirectory
$run=New-Item -ItemType Directory -Path (Join-Path $root ('output/hud-'+[guid]::NewGuid().ToString('N')))
$probe=Join-Path $run.FullName 'input'
$log=Join-Path $run.FullName 'game.log'
function Wait-HUD([string]$Pattern,[int]$Seconds=20) {
    $end=(Get-Date).AddSeconds($Seconds)
    do {
        Start-Sleep -Milliseconds 250
        if ($game.HasExited) { throw "Editor exited before $Pattern" }
        if (Test-Path -LiteralPath $log) {
            $lines=Get-Content -LiteralPath $log -Tail 100
            if ($Pattern.StartsWith('FUGA_HUD ')) {
                $lines=$lines | Where-Object {$_ -match 'FUGA_HUD '} | Select-Object -Last 1
            }
            if ($lines -match 'Fatal error|Assertion failed') { throw 'Editor failure' }
            if ($lines -match $Pattern) { return }
        }
    } until ((Get-Date) -gt $end)
    throw "Timeout waiting for $Pattern"
}
function Send-HUD([string]$Command,[int]$Delay=650) {
    [System.IO.File]::WriteAllText($probe,$Command)
    Start-Sleep -Milliseconds $Delay
}
function Save-HUD([string]$Title) {
    Send-HUD "shot $Title"
    $end=(Get-Date).AddSeconds(15)
    while (!(Test-Path -LiteralPath "$probe.png")) {
        if ((Get-Date) -gt $end) { throw "No capture for $Title" }
        Start-Sleep -Milliseconds 200
    }
    Start-Sleep -Milliseconds 250
    if ((Get-Item -LiteralPath "$probe.png").Length -lt 10000) { throw "Empty capture $Title" }
    Move-Item -LiteralPath "$probe.png" -Destination (Join-Path $dest "$Title.png") -Force
}
try {
    $opts='"'+$project+'" /Game/Fuga/Maps/Baia -game -FugaTraining -FugaHUDProbe -FugaKeys -NoSound -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -forcelogflush -windowed -RenderOffscreen -ModelContextProtocolPort=18486 -ExecCmds="t.MaxFPS 45"'
    if ($City) { $opts=$opts.Replace('/Maps/Baia -game -FugaTraining','/Maps/Baia?Profile=0 -game') }
    $probeFlag=if ($City){'FugaBayProbe'} else {'FugaTeamProbe'}
    $opts+=" -Multiprocess -MultiprocessSaveConfig -NoAssetRegistryCacheWrite -ResX=$Width -ResY=$Height -$probeFlag=`"$probe`" -abslog=`"$log`" -UserDir=`"$($run.FullName)`""
    $game=Start-Process -FilePath (Join-Path $EngineRoot "Engine/Binaries/Win64/$exe") -ArgumentList $opts -WorkingDirectory $root -WindowStyle Hidden -PassThru
    if ($City) { Wait-HUD 'FUGA_HUD .*city=1' 150 }
    else { Wait-HUD 'FUGA_TEAM .*bots=5/5 .*ms=[1-9][0-9]{2,}' 150 }
    if ($Reload) {
        foreach ($view in 'terceira','primeira') {
            if ($view -eq 'primeira') { Send-HUD 'bruma perspective' }
            Save-HUD "normal-$view"
            Send-HUD 'bruma fire'
            Wait-HUD 'FUGA_HUD .*ammo=23 '
            # Allow the 250 ms input probe to consume reload before the screenshot command.
            Send-HUD 'bruma reload' 500
            Save-HUD "recarga-$view"
            Wait-HUD 'FUGA_HUD .*ammo=24 '
        }
        Send-HUD 'bruma swap'
        Wait-HUD 'FUGA_HUD .*ammo=10 design=1 '
        Send-HUD 'bruma fire'
        Wait-HUD 'FUGA_HUD .*ammo=9 design=1 '
        Save-HUD 'brasa-ativa'
        Send-HUD 'bruma swap'
        Wait-HUD 'FUGA_HUD .*ammo=24 design=0 '
        Save-HUD 'brasa-inativa'
        Write-Output "HUD reload PASS ${Width}x$Height"
        return
    }
    Save-HUD 'HUD'
    # The input probe cannot detect Slate silently dropping every glyph on Canvas.
    Add-Type -AssemblyName System.Drawing
    $frame=[System.Drawing.Bitmap]::new((Join-Path $dest 'HUD.png'))
    try {
        if ($frame.Width -ne $Width -or $frame.Height -ne $Height) { throw 'Unexpected viewport size' }
        $s=[Math]::Min($Width/1600.0,$Height/900.0)
        $ink=0
        $paper=0
        # Sample the district title as well as the secondary line, which now uses Névoa.
        for ($v=54;$v -lt 135;$v++) {
            for ($u=72;$u -lt 320;$u++) {
                $pixel=$frame.GetPixel([int]($Width-$u*$s),[int]($v*$s))
                if ($pixel.R -lt 98 -and $pixel.G -lt 125) { $ink++ }
                if ($pixel.R -gt 200 -and $pixel.G -gt 195) { $paper++ }
            }
        }
        if ($ink -lt 65 -or $paper -lt 65) { throw "Unreadable district or clock ($ink dark, $paper light)" }
        Write-Output "Bruma pixels $ink dark / $paper light"
    } finally { $frame.Dispose() }
    if ($City) { Send-HUD 'place safe' }
    else {
        Send-HUD 'safe 0'
        Wait-HUD 'startxy=9[0-9][0-9],0'
    }
    Save-HUD 'Varanda'
    Send-HUD 'bruma aim'
    Wait-HUD 'FUGA_HUD map=0 .*count=1 own=1'
    Save-HUD 'Ping'
    # The same two chart points cover a larger area in the city than in training.
    $east,$west=if ($City) {'-109..,5[67]...','-109..,1[78]...'} else {'4[1234]..,2[6789]..','4[1234]..,-9[45678]..'}
    Send-HUD 'map on'
    Wait-HUD 'FUGA_HUD map=1 tab=0 settings=0'
    Send-HUD 'bruma point'
    Wait-HUD "FUGA_HUD map=1 .*count=1 own=1 xy=$east ammo=24"
    Save-HUD 'Mapa'
    Send-HUD 'bruma point mouse'
    Wait-HUD 'FUGA_HUD map=1 .*count=0 own=0'
    Save-HUD 'Carta'
    Send-HUD 'bruma point west'
    Wait-HUD "FUGA_HUD map=1 .*count=1 own=1 xy=$west ammo=24"
    Send-HUD 'map off'
    Wait-HUD "FUGA_HUD map=0 .*count=1 own=1 xy=$west ammo=24"
    Save-HUD 'Marcador'
    Send-HUD 'tab on'
    Wait-HUD 'FUGA_HUD map=0 tab=1 settings=0'
    Save-HUD 'Classificacoes'
    Send-HUD 'settings open'
    Wait-HUD 'FUGA_HUD map=0 tab=0 settings=1'
    Save-HUD 'Definicoes'
    Send-HUD 'hudclick drag'
    Wait-HUD 'FUGA_CLICK action=drag controls=0 volume=30'
    Save-HUD 'Volume'
    Send-HUD 'hudclick volume'
    Wait-HUD 'FUGA_CLICK action=volume controls=0 volume=95'
    Send-HUD 'hudclick crosshair'
    Wait-HUD 'FUGA_CLICK action=crosshair controls=0 volume=95'
    Send-HUD 'hudclick controls'
    Wait-HUD 'FUGA_CLICK action=controls controls=1 volume=95'
    Save-HUD 'Controlos'
    Send-HUD 'hudclick ping'
    Wait-HUD 'FUGA_CLICK action=ping controls=1 volume=95'
    Send-HUD 'bruma side'
    Wait-HUD 'FUGA_HUD .*settings=1 .*bind=1'
    $saved=Get-ChildItem -LiteralPath $run.FullName -Recurse -Filter GameUserSettings.ini -File |
        Select-String -Pattern '^Ping=ThumbMouseButton$'
    if (!$saved) { throw 'The local mouse button preference was not saved' }
    Write-Output 'Ping button persisted in isolated profile'
    Send-HUD 'hudclick back'
    Wait-HUD 'FUGA_CLICK action=back controls=0 volume=95'
    Send-HUD 'tab off'
    Send-HUD 'settings close'
    Send-HUD 'bruma side again'
    Wait-HUD 'FUGA_HUD map=0 .*settings=0 count=1 own=1 .*bind=1'
    Send-HUD 'bruma side remove'
    Wait-HUD 'FUGA_HUD map=0 .*settings=0 count=0 own=0 .*bind=1'
    Send-HUD 'bruma swap'
    Wait-HUD 'FUGA_HUD .*ammo=10 design=1 bind=1'
    Save-HUD 'Troca'
    if ($City) {
        # The city starts with two occupied hotbar slots. Return from the compact weapon to the primary.
        Send-HUD 'bruma swap'
        Wait-HUD 'FUGA_HUD .*ammo=24 design=0 bind=1'
    } else {
        Send-HUD 'bruma design'
        Wait-HUD 'FUGA_HUD .*ammo=24 design=2 bind=1'
    }
    Save-HUD 'Selecao'
    $dll=Select-String -LiteralPath $log -Pattern 'InternalLoadLibrary.*UnrealEditor-Fuga.*dll' | Select-Object -First 1
    if ($dll) { Write-Output $dll.Line }
    if (Select-String -LiteralPath $log -Pattern 'Failed to load .*Barro/HUD|Failed to load font|Fatal error|Assertion failed') {
        throw 'Missing HUD resources or runtime error'
    }
    Write-Output "HUD PASS ${Width}x$Height"
} catch {
    if (Test-Path -LiteralPath $log) {
        Select-String -LiteralPath $log -Pattern 'Error:|Fatal|FUGA_HUD|FUGA_CLICK|Assertion failed|Failed to load font' |
            Select-Object -Last 5 -ExpandProperty Line
    }
    throw
} finally {
    if ($game -and !$game.HasExited) { $game.Kill(); $game.WaitForExit() }
    if ($run.Name -match '^hud-[0-9a-f]{32}$' -and $run.Parent.FullName -eq (Resolve-Path (Join-Path $root 'output')).Path) {
        Remove-Item -LiteralPath $run.FullName -Recurse -Force
    }
}
