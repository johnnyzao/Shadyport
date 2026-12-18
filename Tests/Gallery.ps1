[CmdletBinding()]
param(
    [string]$Executable,
    [string]$EngineRoot=$env:UE_ROOT,
    [string]$CaptureDirectory,
    [switch]$DebugGame,
    [ValidateSet(10,30,60,120)][int]$Fps=60
)
# Menu smoke test: menu art, Vestuário round trip and the wardrobe assets in the cook.
$ErrorActionPreference='Stop'
if ($DebugGame -and $Executable) { throw 'DebugGame uses the project editor.' }
$root=Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'Output.ps1')
$prefix=''
if (!$Executable) {
    $project=Join-Path $root 'Shadyport.uproject'
    if (!$EngineRoot) {
        $version=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
        $EngineRoot=(Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version").InstalledDirectory
    }
    $Executable=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    if ($DebugGame) { $Executable=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame-Cmd.exe' }
    $prefix='"'+$project+'" /Game/Shadyport/Maps/Menu '
}
$run=New-Item -ItemType Directory -Path (Join-Path $root ('output/gallery-'+[guid]::NewGuid().ToString('N')))
$process=$null
try {
    $log=Join-Path $run.FullName 'run.log'
    $flags="-game -GalleryTest -RenderOffscreen -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 -windowed -ResX=1152 -ResY=720 -nosplash -nop4 -NoLiveCoding -unattended -NoSteam -NoAnalytics -NoCrashDialog -NoSound -forcelogflush -ExecCmds=`"t.MaxFPS $Fps`""
    # Do not compete with the player's editor or another offscreen test on port 8000.
    if ($prefix) { $flags+=' -ModelContextProtocolPort=18371' }
    if ($DebugGame) { $flags+=' -Multiprocess' }
    $flags+=' -UserDir="'+(Join-Path $run.FullName 'player')+'"'
    if ($CaptureDirectory) { $flags+=' -GalleryShots="'+(Resolve-ShadyportTestOutput $CaptureDirectory)+'"' }
    $process=Start-Process -FilePath $Executable -ArgumentList ($prefix+$flags+' -abslog="'+$log+'"') -WorkingDirectory $root -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(300000)) {throw 'Gallery timeout'}
    $output=Get-Content -LiteralPath $log -Encoding utf8
    $output | Select-String 'GALLERY_TEST|SHADYPORT_GALLERY|Error:|Fatal error|Failed to find|Warning: Failed to load|Ensure condition|Game class is|LoadMap:' | Select-Object -Last 25 | ForEach-Object {$_.Line}
    # The wardrobe loads Bruma textures at runtime. A fallback can hide an incomplete cook.
    $missing=$output -match '(Failed to find object|Failed to load|Couldn.t find file for package).*/Game/Shadyport/Art/Bruma/'
    if ($missing) { throw ("Missing wardrobe assets in the menu: " + ($missing -join [Environment]::NewLine)) }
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
