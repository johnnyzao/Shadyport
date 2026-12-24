[CmdletBinding()]
param(
    [ValidateSet('Check','Build','Map','Play','Test','Editor','Live','Balcony','Solo','Host','Join','Pair','Package')]
    [string]$Action='Check',
    [string]$EngineRoot=$env:UE_ROOT,
    [string]$Address='127.0.0.1',
    [ValidateRange(1,65535)][int]$Port=7777,
    [ValidatePattern('^[a-zA-Z0-9_-]{1,10}$')][string]$Nickname,
    [switch]$Menu,
    [switch]$TestZone,
    [switch]$DriveRamps,
    [switch]$CarryLayers,
    [switch]$Fit12,
    [switch]$Auroch,
    [switch]$BikePair,
    [switch]$DoorLineup,
    [switch]$Training,
    [switch]$Base,
    [switch]$CityServer,
    [switch]$Wardrobe,
    [switch]$FromSource,
    [switch]$Alpha,
    [switch]$LowMem,
    [ValidateSet('Rules','Smoke','Game','Network','All')][string]$Suite='Smoke'
)
$ErrorActionPreference='Stop'
if ($Fit12 -and ($Action -ne 'Live' -or !$TestZone -or $Training -or $CityServer)) {
    throw 'Use Live -TestZone -Fit12.'
}
if ($CarryLayers -and ($Action -ne 'Live' -or !$TestZone -or $Training)) {
    throw 'Use Live -TestZone -CarryLayers.'
}
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'Shadyport.uproject'
$modes='Play','Solo','Pair','Host','Join'
$portable=Test-Path -LiteralPath (Join-Path $PSScriptRoot 'Shadyport/Binaries/Win64/Shadyport.exe')
$legacyTestZone=$Training -or $Action -eq 'Balcony'
if ($legacyTestZone) {
    if ($Action -notin 'Balcony','Live','Solo' -or $Menu -or $Base -or $Wardrobe -or $CityServer) { throw 'Use Live -TestZone on its own.' }
    if ($portable) { $Action='Solo' }
    else { $Action='Live'; $TestZone=$true; $FromSource=$false }
}
if ($Alpha -and $Action -notin 'Host','Join','Pair') { throw 'Use -Alpha with Host, Join or Pair.' }
if ($portable) {
    if ($Action -notin $modes -or $FromSource) { throw 'Use Play, Solo, Host, Join or Pair.' }
    $root=$PSScriptRoot
    $windows=$root
} else {
    $version=(Get-Content -Raw -Encoding utf8 -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $dest=Join-Path $root 'Builds/Shadyport'
    $windows=Join-Path $dest 'Windows'
}
$testzoneTravel='/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit'
if ($TestZone -and !$portable) {
    if (!(Test-Path -LiteralPath (Join-Path $root 'Content/Shadyport/Maps/TestZone.umap'))) { throw 'Missing TestZone.umap.' }
    $localEngine=Join-Path $HOME "Epic Games/UE_$version"
    if (!$EngineRoot -and (Test-Path "$localEngine/Engine/Binaries/Win64/UnrealEditor.exe")) { $EngineRoot=$localEngine }
}
$map=Join-Path $root 'Content/Shadyport/Maps/PortoGaia.umap'
$game=Join-Path $windows 'Shadyport/Binaries/Win64/Shadyport.exe'
if ($FromSource -and $Action -notin $modes) { throw 'FromSource requires a game mode.' }
if ($TestZone -and ($Action -ne 'Live' -or $Menu -or $Base -or $Wardrobe -or $CityServer)) { throw 'Use Live -TestZone on its own.' }
if ($Menu -and ($Action -ne 'Live' -or $Base -or $CityServer -or $Wardrobe)) { throw 'Use Live -Menu without another location.' }
if (($Base -or $CityServer) -and ($Action -ne 'Live' -or $Wardrobe -or ($Base -and $CityServer))) { throw 'Use Live -Base or Live -CityServer.' }
if ($Wardrobe -and ($Action -ne 'Live')) { throw 'Wardrobe requires Live without another location.' }
if ($PSBoundParameters.ContainsKey('Suite') -and $Action -ne 'Test') { throw 'Suite requires Test.' }
if ($Action -eq 'Test') {
    if (!$PSBoundParameters.ContainsKey('Port')) { $Port=17847 }
    & (Join-Path $PSScriptRoot 'Test-Shadyport.ps1') -Executable $game -Suite $Suite -Port $Port
    return
}
$usePackage=($Action -in $modes) -and !$FromSource
if ($usePackage -and !(Test-Path -LiteralPath $game)) {
    throw 'Missing Windows build. Run .\Tools\Shadyport.ps1 Package or use -FromSource for development.'
}
if ($Action -eq 'Package' -and (Get-Process -Name Shadyport -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $game })) {
    throw 'Close the running Shadyport build before packaging.'
}
if (!$usePackage) {
    if (-not $EngineRoot) {
        $location=Get-ItemProperty -LiteralPath "HKLM:/SOFTWARE/EpicGames/Unreal Engine/$version" -ErrorAction SilentlyContinue
        $EngineRoot=$location.InstalledDirectory
        if (!$EngineRoot) {
            $EngineRoot=Get-ItemPropertyValue -LiteralPath 'HKCU:/Software/Epic Games/Unreal Engine/Builds' -Name $version -ErrorAction SilentlyContinue
        }
        if (-not $EngineRoot) { $EngineRoot=Join-Path $env:ProgramFiles "Epic Games/UE_$version" }
    }
    $editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.exe'
    $uat=Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat'
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs=if(Test-Path -LiteralPath $vswhere) { & $vswhere -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -latest -property installationPath }
    if (!$vs -and (Test-Path -LiteralPath $vswhere)) {
        # Some Build Tools installations omit the component registration.
        $vs = & $vswhere -products '*' -all -property installationPath |
            Where-Object { Test-Path -Path (Join-Path $_ 'VC/Tools/MSVC/*/bin/Hostx64/x64/cl.exe') } |
            Select-Object -First 1
    }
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
function Build-ShadyportEditor {
    $build=Join-Path $EngineRoot "Engine/Build/BatchFiles/Build.bat"
    $buildArgs=@('ShadyportEditor','Win64','Development',"-Project=$project",'-WaitMutex','-NoHotReloadFromIDE')
    if ($Action -in 'Build','Package' -and (Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue)) {
        # A regular build can also try to delete hot-reload DLLs held by live sessions.
        do { $suffix=Get-Random -Minimum 1000 -Maximum 9999 }
        while (Test-Path "$root/Binaries/Win64/UnrealEditor-Shadyport-$suffix.dll")
        $buildArgs+="-ModuleWithSuffix=Shadyport,$suffix"
    }
    & $editorRunner -Build -FilePath $build -ArgumentList $buildArgs
    # The Niagara template stays in the developer's engine installation.
    $effect=Join-Path $root 'Content/Shadyport/Effects/NS_Ricochet.uasset'
    if (!(Test-Path -LiteralPath $effect)) {
        $commandlet=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
        $script=Join-Path $PSScriptRoot 'effects.py'
        $opts='"'+$project+'" -run=pythonscript -script="'+$script+'" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics'
        $run=& $editorRunner -FilePath $commandlet -ArgumentList $opts -Wait
        if ($run.ExitCode -ne 0 -or !(Test-Path -LiteralPath $effect)) {
            throw 'Niagara setup failed. See Saved/Logs/Shadyport.log.'
        }
    }
}
function New-ShadyportMap {
    $script=Join-Path $PSScriptRoot 'build_porto_gaia.py'
    $commandlet=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    foreach ($city in 'PortoGaia','Marina') {
        $level=Join-Path $root "Content/Shadyport/Maps/$city.umap"
        $log=Join-Path $root "Saved/Logs/Build-$city.log"
        if (Test-Path -LiteralPath $log) { Remove-Item -LiteralPath $log }
        $opts='"' + $project + '" -ExecutePythonScript="' + $script + '" -Cidade=' + $city + ' -abslog="' + $log + '" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics'
        $process=& $editorRunner -FilePath $commandlet -ArgumentList $opts
        $process.WaitForExit()
        if (!(Select-String -LiteralPath $log -Pattern 'PG_PRONTO' -Quiet) -or !(Test-Path -LiteralPath $level)) {
            throw "Map generation failed for $city. See $log."
        }
    }
}
function Start-ShadyportGame([string]$Travel,[int]$Left) {
    $app=if($usePackage){$game}else{$editor}
    $prefix=if($usePackage){''}else{'"' + $project + '" '}
    $opts=$prefix + $Travel + ' -game -nosplash -NoSteam'
    if ($LowMem) { $opts+=' -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384' }
    # Two windows side by side. Every other launch follows the window chosen in Definições.
    if ($Action -eq 'Pair') { $opts+=' -windowed -ResX=900 -ResY=600 -WinX=' + $Left + ' -WinY=70' }
    if (!$usePackage) { return & $editorRunner -FilePath $app -ArgumentList $opts -WindowStyle Normal }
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
$nameOption=if ($Nickname) { "?ShadyportName=$Nickname" } else { '' }
# An Alpha-Tester room is a listen game in the TestZone that equips everyone.
$room=if ($Alpha) { '/Game/Shadyport/Maps/TestZone?listen?Alpha?MaxPlayers=4' } else { '/Game/Shadyport/Maps/PortoGaia?listen' }
$joinOption=if ($Alpha) { '?Alpha' } else { '' }
$checkModule=Join-Path $PSScriptRoot 'Wait-ShadyportModule.ps1'
$editorRunner=Join-Path $PSScriptRoot 'Invoke-ShadyportEditor.ps1'
# The menu's guild page needs its local service (Docs/Guilds.md). The packaged copy has none.
if (!$portable -and !$CityServer -and $Action -in 'Live','Play','Solo','Host','Join','Pair') {
    & (Join-Path $PSScriptRoot 'GuildService.ps1')
}
if ($Action -eq 'Live') {
    if (!($TestZone -or $Menu -or $Base -or $CityServer -or $Wardrobe)) {
        $Menu=$true
    }
    # A packaged build does not refresh the editor DLL. Rebuild only when stale.
    $module=& $checkModule -AllowMissing
    # Always launch the Development module built by Build-ShadyportEditor.
    $newer=Get-ChildItem -LiteralPath (Join-Path $root 'Source') -Recurse -File |
        Where-Object { $_.Extension -in '.cpp','.h','.inl','.cs' -and (!$module -or $_.LastWriteTimeUtc -gt $module.LastWriteTimeUtc) } |
        Select-Object -First 1
    if (!$module -or $newer) {
        $active=Get-CimInstance Win32_Process -Filter "Name LIKE 'UnrealEditor%.exe'" |
            Where-Object { $_.CommandLine -like "*$project*" }
        # Other sessions may be testing or still editing. That never keeps the player out of the last verified build.
        $busy=[bool]$active
        if ($module -and !$busy) {
            $null=& python (Join-Path $PSScriptRoot 'Bulk.py') check --root $root --pid $PID
            $busy=$LASTEXITCODE -ne 0
        }
        if ($module -and $busy) {
            Write-Warning "Opening with the existing module $($module.Name) ($($module.LastWriteTime)). Newer source changes are not compiled."
        } elseif ($active) {
            throw 'Shadyport Live needs a rebuild. Close the active session before relaunching.'
        } else {
            Build-ShadyportEditor
            $null=& $checkModule
        }
    }
    if (!$TestZone -and !(Test-Path -LiteralPath $map)) { New-ShadyportMap }
    if (($TestZone -or $Menu -or $Base -or $Wardrobe) -and !(Test-Path -LiteralPath (Join-Path $root 'Content/Shadyport/Maps/Menu.umap'))) {
        throw 'Missing Menu.umap. Restore the gallery map before starting Live.'
    }
    $options='"' + $project + '" '
    if ($CityServer) {
        if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) { throw "UDP $Port is in use." }
        $serverPath=Join-Path $EngineRoot "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
        $options+="/Game/Shadyport/Maps/PortoGaia -server -port=$Port -MULTIHOME=127.0.0.1 -nullrhi -NoSound -NoLiveCoding -NoSteam -unattended -NoAnalytics -ModelContextProtocolPort=18591"
        $city=& $editorRunner -FilePath $serverPath -ArgumentList $options
        Write-Output "Porto/Gaia local 127.0.0.1:$Port   PID $($city.Id)"
        return
    } elseif ($TestZone) {
        $testzoneMcp=if ($CarryLayers) { 18596 } else { 18592 }
        $options+="$testzoneTravel$nameOption -LiveCoding -ModelContextProtocolPort=$testzoneMcp"
        if ($CarryLayers) { $options+=' -CarryLayers' }
        if ($Fit12) {
            $lab=Join-Path $root 'Private/Raven/FitLab'
            foreach ($file in 'Tactical.ready','FitLab.uplugin','Content/SK_Raven.uasset','Content/Groom_Raven_Wolfcut.uasset','Content/M_Raven_Cloth20.uasset') {
                if (!(Test-Path -LiteralPath (Join-Path $lab $file))) { throw "Missing private Fit12 file $file" }
            }
            $options+=' -Fit12 -PLUGIN="' + (Join-Path $lab 'FitLab.uplugin') + '" -EnablePlugins=FitLab,HairStrands -ini:Engine:[/Script/Engine.RendererSettings]:r.SkinCache.CompileShaders=True'
        }
        if ($Auroch) { $options+=" -TestAuroch" }
        if ($DriveRamps) { $options+=' -ExecCmds="Shadyport.DriveRamps"' }
        elseif ($BikePair) { $options+=' -BikePair -ExecCmds="Shadyport.DoorLineup"' }
        elseif ($DoorLineup) { $options+=' -DoorLineup -ExecCmds="Shadyport.DoorLineup"' }
    } elseif ($Menu) {
        $options+='/Game/Shadyport/Maps/Menu -LiveCoding -ModelContextProtocolPort=18593'
    } elseif ($Base) {
        $options+='/Game/Shadyport/Maps/Menu?game=/Script/Shadyport.ShadyportHomeMode -LiveCoding -ModelContextProtocolPort=18590'
    } elseif ($Wardrobe) {
        $options+='/Game/Shadyport/Maps/Menu -LiveCoding -ShadyportWardrobe -ModelContextProtocolPort=18378'
    } else {
        $options+='/Game/Shadyport/Maps/PortoGaia -LiveCoding -ModelContextProtocolPort=18487'
    }
    $options+=' -game'
    # Direct test windows share Play Shadyport's Saved profile. Only override the local test size.
    $sizeFile=Join-Path $root 'Saved/LiveTestResolution.ini'
    if (!$Menu -and (Test-Path -LiteralPath $sizeFile -PathType Leaf)) {
        $size=(Get-Content -LiteralPath $sizeFile -Raw).Trim()
        if ($size -notmatch '^([1-9][0-9]{2,4})x([1-9][0-9]{2,4})$') { throw 'Expected WIDTHxHEIGHT in Saved/LiveTestResolution.ini.' }
        $options+=" -ResX=$($Matches[1]) -ResY=$($Matches[2])"
    }
    if ($LowMem) { $options+=' -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384' }
    # Verify the final command and manifest after any rebuild, including Live Coding suffixes.
    $liveModule=(& $checkModule).Name
    if ((Split-Path -Leaf $editor) -ne 'UnrealEditor.exe' -or
        $options -match '(?:^|\s)-debug(?:game)?(?:\s|$)' -or $liveModule -match 'DebugGame') {
        throw 'Shadyport Live requires Development. DebugGame launch blocked.'
    }
    $null=& $editorRunner -FilePath $editor -ArgumentList $options -WindowStyle Normal
    return
}
if (!$usePackage) { Build-ShadyportEditor }
if ($Action -eq 'Build') { return }
if (!$usePackage -and ($Action -eq 'Map' -or !(Test-Path -LiteralPath $map))) { New-ShadyportMap }
$gallery=Join-Path $root 'Content/Shadyport/Maps/Menu.umap'
if (!$usePackage -and $Action -in 'Play','Package' -and !(Test-Path -LiteralPath $gallery)) {
    $generator=Join-Path $PSScriptRoot 'build_gallery.py'
    $commandlet=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    $opts='"'+$project+'" -run=pythonscript -script="'+$generator+'" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics'
    $run=& $editorRunner -FilePath $commandlet -ArgumentList $opts -Wait
    if ($run.ExitCode -ne 0 -or !(Test-Path -LiteralPath $gallery)) { throw 'Gallery generation failed.' }
}
switch ($Action) {
    'Play' { Start-ShadyportGame '/Game/Shadyport/Maps/Menu' 10 }
    'Editor' { $null=& $editorRunner -FilePath $editor -ArgumentList ('"' + $project + '"') -WindowStyle Normal }
    'Solo' { if ($legacyTestZone) { Start-ShadyportGame "$testzoneTravel$nameOption" 10 } else { Start-ShadyportGame "/Game/Shadyport/Maps/PortoGaia$nameOption" 10 } }
    'Host' { Start-ShadyportGame "$room$nameOption -port=$Port" 10 }
    'Join' { Start-ShadyportGame "$Address$joinOption$nameOption" 930 }
    'Pair' {
        $server=Start-ShadyportGame "$room$nameOption -port=$Port -MULTIHOME=127.0.0.1" 10
        $ready=$false
        for ($i=0; $i -lt 180; $i++) {
            Start-Sleep -Seconds 1
            if ($server.HasExited) { throw 'Local server stopped during startup.' }
            if (Get-NetUDPEndpoint -LocalPort $Port -OwningProcess $server.Id -ErrorAction SilentlyContinue) { $ready=$true;break }
        }
        if (!$ready) { throw "No server on UDP $Port. Check the host log and use Join once ready." }
        Start-ShadyportGame "127.0.0.1:$Port$joinOption" 930
    }
    'Package' {
        # Build-ShadyportEditor has just run. A second editor build would fail with a Live window open.
        & $uat -WaitForUATMutex BuildCookRun "-project=$project" -nop4 -platform=Win64 -clientconfig=Development "-ubtargs=-WaitMutex" -build -skipbuildeditor -cook -map=/Game/Shadyport/Maps/PortoGaia+/Game/Shadyport/Maps/Marina+/Game/Shadyport/Maps/Menu+/Game/Shadyport/Maps/MenuBasement+/Game/Shadyport/Maps/TestZone -stage -pak -archive "-archivedirectory=$dest" -unattended -utf8output
        if($LASTEXITCODE) { throw "RunUAT: $LASTEXITCODE" }
        if (!(Test-Path -LiteralPath $game)) { throw "Missing $game after packaging." }
        Copy-Item -LiteralPath $PSCommandPath -Destination (Join-Path $dest 'Windows/Shadyport.ps1')
        Copy-Item -LiteralPath (Join-Path $root 'Docs/Team.md') -Destination (Join-Path $dest 'Windows/Team.md')
    }
}
