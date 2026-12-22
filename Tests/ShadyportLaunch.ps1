$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Output.ps1')
$fixture = Resolve-ShadyportTestOutput ('shadyport-launch ' + [guid]::NewGuid().ToString('N'))
$project = Join-Path $fixture 'Shadyport.uproject'
$tools = Join-Path $fixture 'Tools'
$engine = Join-Path $fixture 'Engine local'
$launcher = Join-Path $tools 'Shadyport.ps1'
$installer = Join-Path $tools 'Shortcuts.ps1'
$now = [datetime]::UtcNow

function Confirm([bool]$Condition, [string]$Message) {
    if (!$Condition) { throw $Message }
}

function New-FixtureFile([string]$Path, [string]$Content = '', [int]$AgeMinutes = 0) {
    $itemPath = Join-Path $fixture $Path
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $itemPath))
    Set-Content -LiteralPath $itemPath -Value $Content -Encoding Ascii
    (Get-Item -LiteralPath $itemPath).LastWriteTimeUtc = $now.AddMinutes(-$AgeMinutes)
}

try {
    [void][IO.Directory]::CreateDirectory($tools)
    foreach ($name in 'Bulk.py', 'Shadyport.ps1', 'Shortcuts.ps1', 'Wait-ShadyportModule.ps1', 'Invoke-ShadyportEditor.ps1','Test-ShadyportObjects.ps1') {
        Copy-Item -LiteralPath (Join-Path "$PSScriptRoot/../Tools" $name) -Destination $tools
    }
    # Keep both contenders on the same isolated mutex, away from real sessions.
    $runner=Join-Path $tools 'Invoke-ShadyportEditor.ps1'
    $gateName='ShadyportEditorStartup'
    $copy=[IO.File]::ReadAllText($runner)
    [IO.File]::WriteAllText($runner,$copy.Replace($gateName,($gateName+[guid]::NewGuid().ToString('N'))))
    New-FixtureFile 'Shadyport.uproject' '{"EngineAssociation":"5.9"}'
    New-FixtureFile 'Content/Shadyport/Maps/PortoGaia.umap'
    New-FixtureFile 'Content/Shadyport/Maps/Menu.umap'
    New-FixtureFile 'Engine local/Engine/Binaries/Win64/UnrealEditor.exe'
    New-FixtureFile 'Engine local/Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame.exe'
    New-FixtureFile 'vswhere.ps1' 'Write-Output "Fixture VS"'
    New-FixtureFile 'Binaries/Win64/UnrealEditor-Shadyport.dll' -AgeMinutes 30
    New-FixtureFile 'Binaries/Win64/UnrealEditor-Shadyport-selected-Win64-DebugGame.dll' -AgeMinutes 20
    New-FixtureFile 'Binaries/Win64/UnrealEditor-Shadyport-newer-Win64-DebugGame.dll'
    New-FixtureFile 'Binaries/Win64/UnrealEditor-Win64-DebugGame.modules' `
        '{"Modules":{"Shadyport":"UnrealEditor-Shadyport-selected-Win64-DebugGame.dll"}}'
    New-FixtureFile 'Source/Shadyport/Audio/ShadyportSfx.cpp' -AgeMinutes 10
    New-FixtureFile 'Source/Shadyport/UI/ShadyportMenu.cpp' -AgeMinutes 40
    $objects='Intermediate/Build/Win64/x64/UnrealEditor/Development/Shadyport'
    $header=Join-Path $fixture 'Source/Shadyport/ShadyportCar.h'
    New-FixtureFile 'Source/Shadyport/ShadyportCar.h' 'first layout' 25
    $inputs=@()
    foreach ($unit in 'ShadyportCar','ShadyportPlayableFleet') {
        New-FixtureFile "Source/Shadyport/$unit.cpp" '' 25
        $deps=@{Data=@{Source=(Join-Path $fixture "Source/Shadyport/$unit.cpp");Includes=@($header)}}
        New-FixtureFile "$objects/$unit.cpp.dep.json" ($deps | ConvertTo-Json -Depth 4)
        New-FixtureFile "$objects/$unit.cpp.obj" 'object' 20
        $inputs+='"'+(Join-Path $fixture "$objects/$unit.cpp.obj")+'"'
    }
    foreach ($suffix in '','-7493') {
        Set-Content -LiteralPath (Join-Path $fixture "$objects/UnrealEditor-Shadyport$suffix.dll.rsp") -Value $inputs -Encoding Ascii
    }

    $shortcut = & $installer -EngineRoot $engine
    $shell = New-Object -ComObject WScript.Shell
    $link = $shell.CreateShortcut($shortcut.FullName)
    Confirm ($shortcut.Name -eq 'Play Shadyport.lnk') 'Shortcut name differs.'
    Confirm ($link.TargetPath -eq (Join-Path $env:SystemRoot 'System32/WindowsPowerShell/v1.0/powershell.exe')) 'Shortcut target differs.'
    Confirm ($link.WorkingDirectory -eq $fixture) 'Shortcut working directory differs.'
    Confirm ($link.Arguments -eq ('-NoProfile -ExecutionPolicy Bypass -File "{0}" Live -Menu -EngineRoot "{1}"' -f $launcher, $engine)) 'Shortcut arguments differ.'
    $shortcut = & $installer
    $link = $shell.CreateShortcut($shortcut.FullName)
    Confirm ($link.Arguments -eq ('-NoProfile -ExecutionPolicy Bypass -File "{0}" Live -Menu' -f $launcher)) 'Shortcut should autodetect the engine without an explicit root.'

    Confirm (!(Test-Path -LiteralPath "$tools/Shortcuts")) 'Technical shortcuts should be optional.'
    New-FixtureFile 'Content/Shadyport/Maps/TestZone.umap'
    New-FixtureFile 'Binaries/Win64/UnrealEditor-Shadyport-7493.dll' -AgeMinutes 5
    New-FixtureFile 'Binaries/Win64/UnrealEditor.modules' '{"Modules":{"Shadyport":"UnrealEditor-Shadyport-7493.dll"}}'
    $all = @(& $installer -EngineRoot $engine -Technical)
    Confirm ($all.Count -eq 5 -and @(Get-ChildItem -LiteralPath "$tools/Shortcuts" -Filter '*.lnk').Count -eq 4) 'Wrong shortcut count.'
    Confirm (Test-Path -LiteralPath "$tools/Shortcuts/Shadyport Wardrobe.lnk") 'Missing wardrobe shortcut.'
    $testzoneLink = $shell.CreateShortcut("$tools/Shortcuts/Shadyport TestZone.lnk")
    Confirm ($testzoneLink.Arguments -like '*Live -TestZone -EngineRoot *') 'Wrong TestZone shortcut.'
    Confirm (@(Get-ChildItem -LiteralPath $fixture -Filter '*.lnk').Count -eq 1) 'Extra root shortcuts.'

    # Stub environment checks and the active local server. No Unreal executable is run.
    $runs = [Collections.Generic.List[object]]::new()
    function Join-Path($Path, $ChildPath) {
        if ($ChildPath -eq 'Microsoft Visual Studio/Installer/vswhere.exe') { return "$fixture\vswhere.ps1" }
        Microsoft.PowerShell.Management\Join-Path -Path $Path -ChildPath $ChildPath
    }
    function Get-ChildItem($LiteralPath, $Path, [switch]$Recurse, [switch]$File, $ErrorAction) {
        if ($Path -match '[\\/](?:Windows\.h|mscoree\.h)$') { return 'Fixture SDK' }
        Microsoft.PowerShell.Management\Get-ChildItem -LiteralPath $LiteralPath -Recurse:$Recurse -File:$File
    }
    function Get-CimInstance($ClassName, $Filter) {
        if ($Filter -match 'dotnet') {
            if ($buildState.Pending) {
                return [pscustomobject]@{ CommandLine = "dotnet UnrealBuildTool.dll ShadyportEditor Win64 Development -Project=$($project.Replace('\','/'))" }
            }
            return
        }
        [pscustomobject]@{ CommandLine = "UnrealEditor-Cmd.exe `"$project`" /Game/Shadyport/Maps/PortoGaia -server -port=7777" }
    }
    function Start-Process($FilePath, $ArgumentList, $WorkingDirectory, $WindowStyle, [switch]$PassThru) {
        $ArgumentList=$ArgumentList -join ' '
        Confirm (Test-Path -LiteralPath $FilePath -PathType Leaf) "Unexpected executable: $FilePath"
        $runs.Add(@{ FilePath = $FilePath; Arguments = $ArgumentList; WorkingDirectory = $WorkingDirectory })
        $proc=[pscustomobject]@{HasExited=$false;Modules=@();Polls=0}
        $proc | Add-Member ScriptMethod Refresh {
            $this.Polls++
            if ($this.Polls -gt 1) {
                $name=(Get-Content -Raw "$fixture/Binaries/Win64/UnrealEditor.modules" | ConvertFrom-Json).Modules.Shadyport
                $this.Modules=@([pscustomobject]@{FileName=(Get-Item "$fixture/Binaries/Win64/$name").FullName})
            }
        }
        return $proc
    }

    $buildState=@{Pending=$false}
    function Start-Sleep($Seconds,$Milliseconds) {
        if ($Milliseconds) { $buildState.Polls++; return }
        Confirm ($buildState.Pending -and $runs.Count -eq 4) 'Unexpected wait or early launch.'
        $buildState.Pending=$false
        New-FixtureFile 'Binaries/Win64/UnrealEditor.modules' '{"Modules":{"Shadyport":"UnrealEditor-Shadyport.dll"}}'
    }
    New-FixtureFile 'Saved/LiveTestResolution.ini' '1920x1080'
    & $launcher Live -Menu -EngineRoot $engine -WarningVariable menuWarnings -WarningAction SilentlyContinue
    Confirm ($runs.Count -eq 1) 'Expected one Menu launch alongside the server.'
    $launch = $runs[0]
    Confirm ((Split-Path -Leaf $launch.FilePath) -eq 'UnrealEditor.exe') 'Expected Development.'
    Confirm ($launch.WorkingDirectory -eq $fixture) 'Wrong Unreal working directory.'
    $expected = '"{0}" /Game/Shadyport/Maps/Menu -LiveCoding -ModelContextProtocolPort=18593 -game' -f $project
    Confirm ($launch.Arguments -eq $expected) "Unexpected Menu arguments: $($launch.Arguments)"

    & $launcher Live -Base -EngineRoot $engine -WarningAction SilentlyContinue
    Confirm ($runs.Count -eq 2 -and $runs[1].Arguments -match '/Menu\?game=/Script/Shadyport\.ShadyportHomeMode -LiveCoding -ModelContextProtocolPort=18590 -game') 'Base shortcut behaviour changed.'

    foreach ($invalid in @(@{ Action = 'Live'; Base = $true }, @{ Action = 'Live'; CityServer = $true }, @{ Action = 'Play' })) {
        $failure = $null
        try { & $launcher @invalid -Menu -EngineRoot $engine } catch { $failure = $_ }
        Confirm ($failure.Exception.Message -eq 'Use Live -Menu without another location.') 'Expected the Menu choice to be rejected.'
    }
    Confirm ($runs.Count -eq 2) 'An incompatible choice launched a process.'

    New-FixtureFile 'Source/Shadyport/UI/ShadyportMenu.cpp'
    & $launcher Live -Menu -EngineRoot $engine -WarningVariable staleWarnings -WarningAction SilentlyContinue
    Confirm ($runs.Count -eq 3 -and "$staleWarnings" -match 'existing module UnrealEditor-Shadyport-7493\.dll') 'Busy sessions kept the last verified build from opening.'
    $runs.RemoveAt(2)
    $buildState.Polls--

    New-FixtureFile 'Source/Shadyport/UI/ShadyportMenu.cpp' -AgeMinutes 40
    Remove-Item -LiteralPath (Join-Path $fixture 'Content/Shadyport/Maps/Menu.umap')
    $failure = $null
    try { & $launcher Live -Menu -EngineRoot $engine -WarningAction SilentlyContinue } catch { $failure = $_ }
    Confirm ($failure.Exception.Message -match '^Missing Menu\.umap' -and $runs.Count -eq 2) 'Expected the menu map to be required.'
    New-FixtureFile 'Content/Shadyport/Maps/Menu.umap'
    New-FixtureFile 'Source/Shadyport/Audio/ShadyportSfx.cpp' -AgeMinutes 40
    & $launcher Live -TestZone -EngineRoot $engine
    Confirm ($runs[2].Arguments -match '/TestZone\?Admin\?Parque\?Profile=1\?Kit -LiveCoding -ModelContextProtocolPort=18592 -game -ResX=1920 -ResY=1080$') 'Wrong TestZone launch.'
    & $launcher Live -Wardrobe -EngineRoot $engine
    Confirm ($runs.Count -eq 4 -and $runs[3].Arguments -match '-ShadyportWardrobe') 'Wrong wardrobe launch.'
    foreach ($run in $runs) {
        Confirm ($run.WorkingDirectory -eq $fixture -and $run.Arguments.StartsWith(('"{0}" ' -f $project))) 'Live must use the Play Shadyport project.'
        Confirm ($run.Arguments -notmatch ' -UserDir| -SaveToUserDir|\?ShadyportName=| -NoShadyportBooking| -ini:| -GameUserSettingsINI=') 'Live must inherit the player profile.'
        Confirm ((Split-Path -Leaf $run.FilePath) -eq 'UnrealEditor.exe' -and $run.Arguments -notmatch ' -debug') 'Expected only Development launches.'
    }
    New-FixtureFile 'Binaries/Win64/UnrealEditor.modules' '{"Modules":{"Shadyport":"UnrealEditor-Shadyport-newer-Win64-DebugGame.dll"}}'
    $failure = $null
    try { & $launcher Live -Menu -EngineRoot $engine } catch { $failure = $_ }
    Confirm ($runs.Count -eq 4 -and $failure.Exception.Message -match 'requires Development') 'DebugGame manifest was not blocked.'
    New-FixtureFile 'Binaries/Win64/UnrealEditor-Shadyport.dll' 'ready'
    $manifest=Join-Path $fixture 'Binaries/Win64/UnrealEditor.modules'
    Remove-Item -LiteralPath $manifest
    foreach ($invalid in $null,'{','{}','{"Modules":{"Shadyport":"UnrealEditor-Shadyport-123.dll"}}') {
        if ($invalid) { New-FixtureFile 'Binaries/Win64/UnrealEditor.modules' $invalid }
        $failure=$null
        try { & $launcher Live -Menu -EngineRoot $engine } catch { $failure=$_ }
        Confirm ($runs.Count -eq 4 -and $failure.Exception.Message -match 'needs a rebuild') 'Invalid module allowed a launch.'
    }
    Remove-Item -LiteralPath $manifest
    $buildState.Pending=$true
    & $launcher Live -Menu -EngineRoot $engine
    Confirm (!$buildState.Pending -and $runs.Count -eq 5) 'Launch did not resume after compilation.'
    Confirm ($buildState.Polls -eq 5) 'Did not wait for each process to load its module.'
    # Reproduce a relink where Car.cpp picked up the new layout but Fleet.cpp did not.
    New-FixtureFile 'Source/Shadyport/ShadyportCar.h' 'new layout' 15
    New-FixtureFile "$objects/ShadyportCar.cpp.obj" 'updated' 10
    $failure=$null
    try { & (Join-Path $tools 'Wait-ShadyportModule.ps1') } catch { $failure=$_ }
    Confirm ($failure.Exception.Message -match 'ShadyportPlayableFleet.cpp.obj predates') 'Mixed class layouts passed validation.'
    New-FixtureFile "$objects/ShadyportPlayableFleet.cpp.obj" 'updated' 10
    $null=& (Join-Path $tools 'Wait-ShadyportModule.ps1')
    # Two independent processes contend for the real gate. The first build
    # modifies a source once, so its retry must precede the next build.
    New-FixtureFile 'fake-build.cmd' @'
@echo off
if /i not "%2"=="-WaitMutex" exit /b 31
if "%1"=="fail" exit /b 32
echo begin %1>>"%~dp0sequence.txt"
if not exist "%~dp0edited" (
  echo edit>>"%~dp0Source\Shadyport\UI\ShadyportMenu.cpp"
  echo yes>"%~dp0edited"
)
powershell.exe -NoProfile -Command "Start-Sleep -Milliseconds 350"
echo end %1>>"%~dp0sequence.txt"
exit /b 0
'@
    $fake=Join-Path $fixture 'fake-build.cmd'
    $jobs=foreach ($label in 'A','B') {
        Start-Job -ArgumentList $runner,$fake,$label -ScriptBlock {
            param($runner,$fake,$label)
            & $runner -Build -FilePath $fake -ArgumentList @($label)
        }
    }
    try {
        $jobs | Wait-Job | Receive-Job -ErrorAction Stop
    } finally { $jobs | Remove-Job -Force }
    $sequence=(Get-Content (Join-Path $fixture 'sequence.txt')) -join ','
    Confirm ($sequence -in 'begin A,end A,begin A,end A,begin B,end B','begin B,end B,begin B,end B,begin A,end A') "Concurrent build sequence: $sequence"
    $failure=$null
    try { & $runner -Build -FilePath $fake -ArgumentList @('fail') } catch { $failure=$_ }
    Confirm ($failure.Exception.Message -match 'UnrealBuildTool: 32') 'Failed build was accepted.'
    $failure=$null
    try { & (Join-Path $tools 'Wait-ShadyportModule.ps1') } catch { $failure=$_ }
    Confirm ($failure.Exception.Message -match 'Unverified') 'Failed build left an eligible DLL.'
    & $runner -Build -FilePath $fake -ArgumentList @('recovery')
    $null=& (Join-Path $tools 'Wait-ShadyportModule.ps1')
    Write-Output 'Shadyport launcher PASS'
} finally {
    $resolved = (Resolve-Path -LiteralPath $fixture).ProviderPath
    $output = (Resolve-Path -LiteralPath "$PSScriptRoot/../output").ProviderPath
    if ((Split-Path -Parent $resolved) -eq $output) { Remove-Item -LiteralPath $resolved -Recurse -Force }
}
