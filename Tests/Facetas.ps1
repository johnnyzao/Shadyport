[CmdletBinding()]
param(
    [string]$EngineRoot=$env:UE_ROOT,
    [ValidateSet(74,84,94,104)][int]$Fov=84,
    [switch]$Reel,
    [switch]$WithAudio,
    [switch]$OfflineMix,
    [switch]$DebugGame,
    [int]$Width=1280,[int]$Height=800,
    [ValidateRange(1024,65535)][int]$McpPort=18679
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Fuga.uproject'
if (!$EngineRoot) {
    $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
}
$suffix=if ($DebugGame) {'-Win64-DebugGame'} else {''}
$editor=Join-Path $EngineRoot "Engine/Binaries/Win64/UnrealEditor$suffix-Cmd.exe"
$manifest=Join-Path $root "Binaries/Win64/UnrealEditor$suffix.modules"
$module=(Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json).Modules.Fuga
$dll=Join-Path $root "Binaries/Win64/$module"
$hash=(Get-FileHash -LiteralPath $dll).Hash
$dir=(New-Item -ItemType Directory -Path (Join-Path $root ('output/facetas/'+[guid]::NewGuid().ToString('N')))).FullName
$log=Join-Path $dir 'test.log'
$flags=@($project,'/Game/Fuga/Maps/Treino','-game','-FugaFacetTest','-RenderOffscreen','-windowed',
    "-ResX=$Width","-ResY=$Height","-RangeFov=$Fov",'-NoLiveCoding','-NoSound','-NoSteam','-NoCrashDialog',
    '-Multiprocess','-NoAnalytics','-nosplash','-nop4','-unattended','-forcelogflush',"-ModelContextProtocolPort=$McpPort",
    "-abslog=$log","-GalleryShots=$dir","-UserDir=$dir/player",'-ExecCmds="DisableAllScreenMessages,t.MaxFPS 60"')
if ($OfflineMix) { $WithAudio=$true }
if ($WithAudio -and $Reel) { throw 'Escolhe o ensaio de áudio ou a captura de imagem.' }
if ($WithAudio) {
    $flags=($flags -ne '-NoSound')+@('-AudioMixer','-FacetSound',
        '-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0','-ini:GameUserSettings:[Fuga.MatchSettings]:MasterVolume=100')
    if ($OfflineMix) { $flags+=@('-DeterministicAudio','-UseFixedTimeStep','-FPS=60') }
}
if ($Reel) { $flags+='-FacetReel' }
Write-Output "Facetas $module $hash $dir"
$process=Start-Process -FilePath $editor -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -PassThru
try {
    if (!$process.WaitForExit(300000)) {throw 'Tempo esgotado durante o ensaio de Facetas.'}
    $lines=Get-Content -LiteralPath $log
    $lines | Select-String 'FUGA_FACETAS|FUGA_RANGE_TEST|: Error:|Fatal error|Ensure condition failed|InternalLoadLibrary.*UnrealEditor-Fuga' | ForEach-Object Line
    $count=if ($Reel) {450} elseif ($WithAudio) {0} else {30}
    if ($WithAudio -and (!(Test-Path -LiteralPath (Join-Path $dir 'Facetas.wav')) -or !($lines -match 'FUGA_FACETAS mix .*body=1'))) {throw 'Não foi possível verificar a mistura de Facetas.'}
    if ($process.ExitCode -or !($lines -match 'FUGA_RANGE_TEST PASS') -or
        ($lines -match 'ready=0|: Error:|Fatal error|Ensure condition failed') -or
        !($lines -match ('InternalLoadLibrary.*'+[regex]::Escape($module))) -or
        ((Get-FileHash -LiteralPath $dll).Hash -ne $hash) -or
        @(Get-ChildItem -LiteralPath $dir -Filter '*.png').Count -ne $count) {throw "Falha em Facetas. Ver $log"}
    if ($WithAudio) {
        $underruns=@($lines -match 'Audio Buffer Underrun').Count
        if ($underruns) { Write-Warning "Interrupções no dispositivo de áudio ($underruns). A verificar a sequência gravada." }
        & python -B (Join-Path $PSScriptRoot 'test_facetas_sfx.py') --mix (Join-Path $dir 'Facetas.wav')
        if ($LASTEXITCODE) {throw "A mistura não reproduziu a sequência esperada. Ver $log"}
    }
} finally {
    if (!$process.HasExited) { $process.Kill(); $process.WaitForExit() }
}
