[CmdletBinding()]
param(
    [ValidateSet('Check','Build','Map','Play','Gallery','Varanda','Test','Editor','Live','Solo','Host','Join','Pair','Package')]
    [string]$Action='Check',
    [string]$EngineRoot=$env:UE_ROOT,
    [string]$Address='127.0.0.1',
    [ValidateRange(1,65535)][int]$Port=7777,
    [ValidatePattern('^[a-zA-Z0-9_-]{1,10}$')][string]$Nickname,
    [switch]$Training,
    [switch]$Menu,
    [switch]$Base,
    [switch]$Simulation,
    [ValidateRange(0,2)][int]$SimulationProfile=1,
    [switch]$CityServer,
    [switch]$Inventory,
    [switch]$Wardrobe,
    [switch]$Range,
    [ValidateRange(1,10)][int]$RangeModel=1,
    [switch]$Track,
    [ValidateRange(1,4)][int]$FleetCar,
    [switch]$FromSource,
    [ValidateSet('Rules','Smoke','Game','Network','All')][string]$Suite='Smoke'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Fuga.uproject'
$modes='Play','Gallery','Solo','Varanda','Pair','Host','Join'
$portable=Test-Path -LiteralPath (Join-Path $PSScriptRoot 'Fuga/Binaries/Win64/Fuga.exe')
if ($portable) {
    if ($Action -notin $modes -or $FromSource) { throw 'Use Play, Gallery, Solo, Varanda, Pair, Host or Join.' }
    $root=$PSScriptRoot
    $windows=$root
} else {
    $version=(Get-Content -Raw -Encoding utf8 -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $dest=Join-Path $root 'Builds/FUGA'
    $windows=Join-Path $dest 'Windows'
}
$map=Join-Path $root 'Content/Fuga/Maps/Baia.umap'
$game=Join-Path $windows 'Fuga/Binaries/Win64/Fuga.exe'
if ($FromSource -and $Action -notin $modes) { throw 'FromSource requires a game mode.' }
if ($Menu -and ($Action -ne 'Live' -or $Training -or $Base -or $Simulation -or $CityServer -or $Inventory -or
    $Wardrobe -or $Range -or $Track -or $PSBoundParameters.ContainsKey('RangeModel'))) { throw 'Use Live -Menu without another location.' }
if ($PSBoundParameters.ContainsKey('SimulationProfile') -and !$Simulation) { throw 'SimulationProfile requires Live -Simulation.' }
if ($Simulation -and ($Action -ne 'Live' -or $Training -or $Inventory -or $Wardrobe -or $Track -or $Range -or $Base -or $CityServer)) { throw 'Use Live -Simulation without another location.' }
if (($Base -or $CityServer) -and ($Action -ne 'Live' -or $Training -or $Inventory -or $Wardrobe -or $Track -or $Range -or ($Base -and $CityServer))) { throw 'Use Live -Base or Live -CityServer.' }
if ($Wardrobe -and ($Action -ne 'Live' -or $Training -or $Inventory -or $Track -or $Range)) { throw 'Wardrobe requires Live without another location.' }
if ($PSBoundParameters.ContainsKey('FleetCar') -and !$Track) { throw 'FleetCar requires Live -Track.' }
if ($Track -and ($Action -ne 'Live' -or $Range -or $Training -or $Inventory)) { throw 'Track requires Live without Range, Training or Inventory.' }
if ($Range -and ($Action -ne 'Live' -or $Training -or $Inventory)) { throw 'Range requires Live without Training or Inventory.' }
if ($Inventory -and ($Action -ne 'Live' -or $Training)) { throw 'Inventory requires Live without Training.' }
if ($Training -and $Action -notin 'Solo','Live') { throw 'Training requires Solo or Live.' }
if ($PSBoundParameters.ContainsKey('Suite') -and $Action -ne 'Test') { throw 'Suite requires Test.' }
if ($Action -eq 'Test') {
    if (!$PSBoundParameters.ContainsKey('Port')) { $Port=17847 }
    & (Join-Path $PSScriptRoot 'Test-Fuga.ps1') -Executable $game -Suite $Suite -Port $Port
    return
}
$usePackage=($Action -in $modes) -and !$FromSource
if ($usePackage -and !(Test-Path -LiteralPath $game)) {
    throw 'Missing Windows build. Run .\Tools\Fuga.ps1 Package or use -FromSource for development.'
}
if ($Action -eq 'Package' -and (Get-Process -Name Fuga -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $game })) {
    throw 'Close the running FUGA build before packaging.'
}
if (!$usePackage) {
    if (-not $EngineRoot) {
        $location=Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version" -ErrorAction SilentlyContinue
        $EngineRoot=$location.InstalledDirectory
        if (-not $EngineRoot) { $EngineRoot=Join-Path $env:ProgramFiles "Epic Games/UE_$version" }
    }
    $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.exe'
    $build=Join-Path $EngineRoot 'Engine/Build/BatchFiles/Build.bat'
    $uat=Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat'
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs=if(Test-Path -LiteralPath $vswhere) { & $vswhere -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -latest -property installationPath }
    $sdk=Get-ChildItem -Path "${env:ProgramFiles(x86)}\Windows Kits\10\Include\*\um\Windows.h" -ErrorAction SilentlyContinue
    $framework=Get-ChildItem -Path "${env:ProgramFiles(x86)}\Windows Kits\NETFXSDK\*\Include\um\mscoree.h" -ErrorAction SilentlyContinue
    if ($Action -eq 'Check') {
        [PSCustomObject]@{Version=$version;Editor=(Test-Path -LiteralPath $editor);MSVC=[bool]$vs;WindowsSDK=[bool]$sdk;FrameworkSDK=[bool]$framework;Map=(Test-Path -LiteralPath $map);Package=(Test-Path -LiteralPath $game);Root=$EngineRoot}
        return
    }
    if (!(Test-Path -LiteralPath $editor)) { throw "Unreal Engine $version missing at $EngineRoot. Use -EngineRoot to override." }
    if (!$vs -or !$sdk) { throw 'MSVC x64 and Windows SDK required.' }
    if (!$framework) { throw 'The Unreal Editor build requires the .NET Framework SDK (4.8 recommended).' }
}
function Build-FugaEditor {
    & $build FugaEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE) {throw "UnrealBuildTool: $LASTEXITCODE"}
    # The Niagara template stays in the developer's engine installation.
    $effect=Join-Path $root 'Content/Fuga/Effects/NS_Ricochet.uasset'
    if (!(Test-Path -LiteralPath $effect)) {
        $commandlet=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
        $script=Join-Path $PSScriptRoot 'effects.py'
        $opts='"'+$project+'" -run=pythonscript -script="'+$script+'" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding'
        $run=Start-Process -FilePath $commandlet -ArgumentList $opts -WorkingDirectory $root -Wait -WindowStyle Hidden -PassThru
        if ($run.ExitCode -ne 0 -or !(Test-Path -LiteralPath $effect)) {
            throw 'Niagara setup failed. See Saved/Logs/Fuga.log.'
        }
    }
}
function New-FugaMap {
    $script=Join-Path $PSScriptRoot 'build_baia.py'
    $marker=Join-Path $root 'Saved/Baia.ok'
    if (Test-Path -LiteralPath $marker) {Remove-Item -LiteralPath $marker}
    $commandlet=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    $opts='"' + $project + '" -run=pythonscript -script="' + $script + '" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding'
    $process=Start-Process -FilePath $commandlet -ArgumentList $opts -WorkingDirectory $root -PassThru -WindowStyle Hidden
    $process.WaitForExit()
    if($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $marker) -or !(Test-Path -LiteralPath $map)){
        throw 'Map generation failed. See Saved/Logs/Fuga.log.'
    }
    Remove-Item -LiteralPath $marker
}
function Start-FugaGame([string]$Travel,[int]$Left) {
    $app=if($usePackage){$game}else{$editor}
    $prefix=if($usePackage){''}else{'"' + $project + '" '}
    $opts=$prefix + $Travel + ' -game -windowed -ResX=900 -ResY=600 -WinX=' + $Left + ' -WinY=70 -nosplash -NoSteam'
    if ($Action -eq 'Varanda') { $opts+=' -FugaVaranda' }
    if ($Training) { $opts+=' -FugaTraining' }
    Start-Process -FilePath $app -ArgumentList $opts -WorkingDirectory $root -PassThru -WindowStyle Normal
}
if($Action -eq 'Join' -and $Address -notmatch '^[a-zA-Z0-9.-]+(:[0-9]{1,5})?$'){throw 'Invalid host.'}
if ($Action -eq 'Join') {
    if ($Address -notmatch ':') { $Address+=":$Port" }
    else {
        $embeddedPort=[int]($Address.Split(':')[1])
        if ($embeddedPort -lt 1 -or $embeddedPort -gt 65535) { throw 'Invalid port.' }
    }
}
if ($Action -in 'Pair','Host' -and (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue)) {
    throw "UDP $Port is in use."
}
$nameOption=if ($Nickname) { "?FugaName=$Nickname" } else { '' }
if ($Action -eq 'Live') {
    if (!($Simulation -or $Menu -or $Base -or $CityServer -or $Track -or $Range -or $Wardrobe -or $Inventory -or $Training)) {
        $Menu=$true
    }
    # The Campo de Treino shortcut can be used again during a session. Keep
    # its state and do not open a second game on the same live port. Explicit
    # model launches, the track, offscreen runs and the Facetas room are separate.
    if ($Range -and !$PSBoundParameters.ContainsKey('RangeModel')) {
        $dockWindow=Get-CimInstance Win32_Process -Filter "Name='UnrealEditor-Win64-DebugGame.exe'" |
            Where-Object { $_.CommandLine -like "*$project*" -and
                $_.CommandLine -match '/Game/Fuga/Maps/Treino(?:\?Model=[0-6])?\s' -and
                $_.CommandLine -match ' -LiveCoding\b' -and $_.CommandLine -match ' -ModelContextProtocolPort=18375\b' } |
            Sort-Object CreationDate -Descending | Select-Object -First 1
        if ($dockWindow) {
            $running=Get-Process -Id $dockWindow.ProcessId -ErrorAction SilentlyContinue
            if ($running) {
                $loaded=$running.Modules | Where-Object { $_.ModuleName -like 'UnrealEditor-Fuga*-Win64-DebugGame.dll' } |
                    Select-Object -First 1 -ExpandProperty ModuleName
                if ($loaded -and $running.MainWindowHandle) {
                    $focused=(New-Object -ComObject WScript.Shell).AppActivate([int]$running.Id)
                    Write-Output "Doca 07 Live   PID $($running.Id)   $loaded   focus=$focused"
                } else {
                    Write-Output "Doca 07 Live   PID $($running.Id)   starting"
                }
                return
            }
        }
    }
    # A packaged build does not refresh the editor DLL. Rebuild only when stale.
    $module=Get-Item -LiteralPath (Join-Path $root 'Binaries/Win64/UnrealEditor-Fuga.dll') -ErrorAction SilentlyContinue
    $devManifest=Join-Path $root 'Binaries/Win64/UnrealEditor.modules'
    if (Test-Path -LiteralPath $devManifest) {
        $devName=(Get-Content -Raw -LiteralPath $devManifest | ConvertFrom-Json).Modules.Fuga
        if ($devName -and [IO.Path]::GetFileName($devName) -eq $devName) {
            $module=Get-Item -LiteralPath (Join-Path $root "Binaries/Win64/$devName") -ErrorAction SilentlyContinue
        }
    }
    # A separate DebugGame module can be tested while the player's Development session stays open.
    $liveDebug=$false
    if ($Simulation -or $Menu -or $Base -or $CityServer -or $Track -or $Range -or $Wardrobe -or $Inventory -or $Training) {
        # The editor resolves the DLL from its manifest. A numbered development
        # build can coexist with a previous module held by another game window.
        $debugManifest=Join-Path $root 'Binaries/Win64/UnrealEditor-Win64-DebugGame.modules'
        $debugModule=$null
        if (Test-Path -LiteralPath $debugManifest) {
            $debugName=(Get-Content -Raw -LiteralPath $debugManifest | ConvertFrom-Json).Modules.Fuga
            if ($debugName -and [IO.Path]::GetFileName($debugName) -eq $debugName) {
                $debugModule=Get-Item -LiteralPath (Join-Path $root "Binaries/Win64/$debugName") -ErrorAction SilentlyContinue
            }
        }
        if ($debugModule -and (!$module -or $debugModule.LastWriteTimeUtc -gt $module.LastWriteTimeUtc)) {
            $module=$debugModule
            $liveDebug=$true
        }
    }
    $newer=Get-ChildItem -LiteralPath (Join-Path $root 'Source') -Recurse -File |
        Where-Object { $_.Extension -in '.cpp','.h','.inl','.cs' -and (!$module -or $_.LastWriteTimeUtc -gt $module.LastWriteTimeUtc) } |
        Select-Object -First 1
    if (!$module -or $newer) {
        $active=Get-CimInstance Win32_Process -Filter "Name LIKE 'UnrealEditor%.exe'" |
            Where-Object { $_.CommandLine -like "*$project*" }
        $dock=if ($Simulation) {'09'} elseif ($Track) {'08'} else {'07'}
        $tested=Join-Path $root "Saved/Doca$dock-tested.sha256"
        if ($active -and ($Simulation -or $Range -or $Track) -and $liveDebug -and (Test-Path -LiteralPath $tested) -and
            ((Get-Content -Raw -LiteralPath $tested).Trim() -eq (Get-FileHash -LiteralPath $module.FullName).Hash)) {
            Write-Warning "Source has newer edits. Opening the last tested Doca $dock module ($($module.Name)) without restarting any running games."
        } elseif ($active -and ($Menu -or $Base -or $CityServer) -and $module -and
            !(Get-ChildItem -LiteralPath (Join-Path $root 'Source/Fuga') -Recurse -File |
                Where-Object { $_.Name -match '^Fuga(Bahia|Base|City|Port|Game|Gallery|GalleryUI|Connection|Settings|HUD|HUDViews|Chart|Rules|Menu)\.(cpp|h)$' -and $_.LastWriteTimeUtc -gt $module.LastWriteTimeUtc })) {
            Write-Warning "Other source files changed. Opening the latest compiled Baia module ($($module.Name)) without restarting any running games."
        } elseif ($active) {
            Write-Warning 'FUGA Live is open. Close it before relaunching to refresh the editor module.'
            return
        } else {
            Build-FugaEditor
            $liveDebug=$false
        }
    }
    if (!(Test-Path -LiteralPath $map)) { New-FugaMap }
    if (($Simulation -or $Menu -or $Base -or $Inventory -or $Wardrobe) -and !(Test-Path -LiteralPath (Join-Path $root 'Content/Fuga/Maps/Mostruario.umap'))) {
        throw 'Missing Mostruario.umap. Restore the gallery map before starting Live.'
    }
    $options='"' + $project + '" '
    if ($CityServer) {
        if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "UDP $Port is in use." }
        $serverExe=if ($liveDebug) { 'UnrealEditor-Win64-DebugGame-Cmd.exe' } else { 'UnrealEditor-Cmd.exe' }
        $serverPath=Join-Path $EngineRoot "Engine/Binaries/Win64/$serverExe"
        $options+="/Game/Fuga/Maps/Baia -server -port=$Port -MULTIHOME=127.0.0.1 -nullrhi -NoSound -NoLiveCoding -NoSteam -unattended -NoAnalytics -ModelContextProtocolPort=18591"
        $city=Start-Process -FilePath $serverPath -ArgumentList $options -WorkingDirectory $root -WindowStyle Hidden -PassThru
        Write-Output "Baía local 127.0.0.1:$Port   PID $($city.Id)"
        return
    } elseif ($Simulation) {
        if ($liveDebug) { $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame.exe' }
        $controlPort=if ($SimulationProfile -eq 0) {18748} else {18592}
        $options+="/Game/Fuga/Maps/Baia?Simulacao?Profile=$SimulationProfile -multiprocess -LiveCoding -ModelContextProtocolPort=$controlPort"
    } elseif ($Menu) {
        if ($liveDebug) { $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame.exe' }
        $options+='/Game/Fuga/Maps/Mostruario -LiveCoding -ModelContextProtocolPort=18593'
    } elseif ($Base) {
        if ($liveDebug) { $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame.exe' }
        $options+='/Game/Fuga/Maps/Mostruario?Base -LiveCoding -ModelContextProtocolPort=18590'
    } elseif ($Range -or $Track) {
        if (!(Test-Path -LiteralPath (Join-Path $root 'Content/Fuga/Maps/Treino.umap'))) { throw 'Missing Treino.umap' }
        $options+='/Game/Fuga/Maps/Treino'
        if ($Range -and $PSBoundParameters.ContainsKey('RangeModel')) { $options+='?Model='+($RangeModel-1) }
        if ($Track) {
            $options+='?Pista'
            if ($FleetCar) { $options+="?Frota=$FleetCar" }
        }
        if ($liveDebug) { $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame.exe' }
        if ($Range -and $RangeModel -ge 8) { $options+=' -ModelContextProtocolPort=18675' }
        elseif ($Range -and $liveDebug) { $options+=' -ModelContextProtocolPort=18375' }
        if ($Track) { $options+=' -ModelContextProtocolPort=18374' }
        $options+=' -LiveCoding'
    } elseif ($Inventory -or $Wardrobe) {
        if ($liveDebug) { $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame.exe' }
        $options+='/Game/Fuga/Maps/Mostruario -LiveCoding'
        if ($Wardrobe) { $options+=' -FugaWardrobe -ModelContextProtocolPort=18378' }
        else { $options+=' -FugaInventory -ModelContextProtocolPort=18379' }
    } else {
        if ($liveDebug) { $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame.exe' }
        $options+='/Game/Fuga/Maps/Baia -LiveCoding -FugaTraining -FugaAtelier -ModelContextProtocolPort=18487'
    }
    if ($Simulation -or $Menu -or $Base -or $Training -or $Inventory -or $Range -or $Track -or $Wardrobe) { $options+=' -game -windowed -ResX=1280 -ResY=800 -ExecCmds="t.MaxFPS 60"' }
    Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $root -WindowStyle Normal
    return
}
if (!$usePackage) { Build-FugaEditor }
if ($Action -eq 'Build') { return }
if (!$usePackage -and ($Action -eq 'Map' -or !(Test-Path -LiteralPath $map))) { New-FugaMap }
$gallery=Join-Path $root 'Content/Fuga/Maps/Mostruario.umap'
if (!$usePackage -and $Action -in 'Play','Gallery','Package' -and !(Test-Path -LiteralPath $gallery)) {
    $generator=Join-Path $PSScriptRoot 'build_gallery.py'
    $commandlet=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    $opts='"'+$project+'" -run=pythonscript -script="'+$generator+'" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding'
    $run=Start-Process -FilePath $commandlet -ArgumentList $opts -WorkingDirectory $root -Wait -PassThru -WindowStyle Hidden
    if ($run.ExitCode -ne 0 -or !(Test-Path -LiteralPath $gallery)) { throw 'Gallery generation failed.' }
}
switch ($Action) {
    'Play' { Start-FugaGame '/Game/Fuga/Maps/Mostruario' 10 }
    'Varanda' { Start-FugaGame '/Game/Fuga/Maps/Baia' 10 }
    'Gallery' { Start-FugaGame '/Game/Fuga/Maps/Mostruario -FugaInventory' 10 }
    'Editor' { Start-Process -FilePath $editor -ArgumentList ('"' + $project + '"') -WorkingDirectory $root }
    'Solo' { Start-FugaGame "/Game/Fuga/Maps/Baia$nameOption" 10 }
    'Host' { Start-FugaGame "/Game/Fuga/Maps/Baia?listen$nameOption -port=$Port" 10 }
    'Join' { Start-FugaGame "$Address$nameOption" 930 }
    'Pair' {
        $server=Start-FugaGame "/Game/Fuga/Maps/Baia?listen$nameOption -port=$Port -MULTIHOME=127.0.0.1" 10
        $ready=$false
        for ($i=0; $i -lt 180; $i++) {
            Start-Sleep -Seconds 1
            if ($server.HasExited) { throw 'Local server stopped during startup.' }
            if (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $server.Id -ErrorAction SilentlyContinue) { $ready=$true;break }
        }
        if (!$ready) { throw "No server on UDP $Port. Check the host log and use Join once ready." }
        Start-FugaGame "127.0.0.1:$Port" 930
    }
    'Package' {
        & $uat -WaitForUATMutex BuildCookRun "-project=$project" -nop4 -platform=Win64 -clientconfig=Development -build -cook -map=/Game/Fuga/Maps/Baia+/Game/Fuga/Maps/Mostruario+/Game/Fuga/Maps/Treino -stage -pak -archive "-archivedirectory=$dest" -unattended -utf8output
        if($LASTEXITCODE) { throw "RunUAT: $LASTEXITCODE" }
        if (!(Test-Path -LiteralPath $game)) { throw "Missing $game after packaging." }
        Copy-Item -LiteralPath $PSCommandPath -Destination (Join-Path $dest 'Windows/Fuga.ps1')
        Copy-Item -LiteralPath (Join-Path $root 'Docs/Equipa.md') -Destination (Join-Path $dest 'Windows/Equipa.md')
    }
}
