$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Output.ps1')
$fixture = Resolve-ShadyportTestOutput ('fuga-launch ' + [guid]::NewGuid().ToString('N'))
$project = Join-Path $fixture 'Shadyport.uproject'
$tools = Join-Path $fixture 'Tools'
$engine = Join-Path $fixture 'Engine local'
$launcher = Join-Path $tools 'Shadyport.ps1'
$installer = Join-Path $tools 'Atalhos.ps1'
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
    foreach ($name in 'Shadyport.ps1', 'Atalhos.ps1') {
        Copy-Item -LiteralPath (Join-Path "$PSScriptRoot/../Tools" $name) -Destination $tools
    }
    New-FixtureFile 'Shadyport.uproject' '{"EngineAssociation":"5.9"}'
    New-FixtureFile 'Content/Shadyport/Maps/Baia.umap'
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

    Confirm (!(Test-Path -LiteralPath "$tools/Atalhos")) 'Technical shortcuts should be optional.'
    New-FixtureFile 'Tools/Caldeira/Caldeira.ps1'
    $all = @(& $installer -EngineRoot $engine -Tecnicos)
    Confirm ($all.Count -eq 8 -and @(Get-ChildItem -LiteralPath "$tools/Atalhos" -Filter '*.lnk').Count -eq 7) 'Wrong shortcut count.'
    Confirm (Test-Path -LiteralPath "$tools/Atalhos/Shadyport Vestuário.lnk") 'Missing wardrobe shortcut.'
    $bay = $shell.CreateShortcut("$tools/Atalhos/Shadyport - Caldeira na Baia.lnk")
    Confirm ($bay.Arguments -like '*Live -Simulation -SimulationProfile 0 *') 'Wrong Caldeira profile.'
    Confirm (@(Get-ChildItem -LiteralPath $fixture -Filter '*.lnk').Count -eq 1) 'Extra root shortcuts.'

    # Stub environment checks and the active local server. No Unreal executable is run.
    $runs = [Collections.Generic.List[object]]::new()
    function Join-Path($Path, $ChildPath) {
        if ($ChildPath -eq 'Microsoft Visual Studio/Installer/vswhere.exe') { return "$fixture\vswhere.ps1" }
        Microsoft.PowerShell.Management\Join-Path -Path $Path -ChildPath $ChildPath
    }
    function Get-ChildItem($LiteralPath, $Path, [switch]$Recurse, [switch]$File, $ErrorAction) {
        if ($Path -match '\\(?:Windows\.h|mscoree\.h)$') { return 'Fixture SDK' }
        Microsoft.PowerShell.Management\Get-ChildItem -LiteralPath $LiteralPath -Recurse:$Recurse -File:$File
    }
    function Get-CimInstance($ClassName, $Filter) {
        [pscustomobject]@{ CommandLine = "UnrealEditor-Cmd.exe `"$project`" /Game/Shadyport/Maps/Baia -server -port=7777" }
    }
    function Start-Process($FilePath, $ArgumentList, $WorkingDirectory, $WindowStyle) {
        Confirm (Test-Path -LiteralPath $FilePath -PathType Leaf) "Unexpected executable: $FilePath"
        $runs.Add(@{ FilePath = $FilePath; Arguments = $ArgumentList; WorkingDirectory = $WorkingDirectory })
    }

    & $launcher Live -Menu -EngineRoot $engine -WarningVariable menuWarnings -WarningAction SilentlyContinue
    Confirm ($runs.Count -eq 1) 'Expected one Menu launch alongside the server.'
    Confirm (($menuWarnings -join ' ') -match 'UnrealEditor-Shadyport-selected-Win64-DebugGame\.dll') 'Expected the DebugGame DLL named in the manifest.'
    $launch = $runs[0]
    Confirm ((Split-Path -Leaf $launch.FilePath) -eq 'UnrealEditor-Win64-DebugGame.exe') 'Expected the DebugGame executable.'
    Confirm ($launch.WorkingDirectory -eq $fixture) 'Wrong Unreal working directory.'
    $expected = '"{0}" /Game/Shadyport/Maps/Menu -LiveCoding -ModelContextProtocolPort=18593 -game -ExecCmds="t.MaxFPS 60"' -f $project
    Confirm ($launch.Arguments -eq $expected) "Unexpected Menu arguments: $($launch.Arguments)"

    & $launcher Live -Base -EngineRoot $engine -WarningAction SilentlyContinue
    Confirm ($runs.Count -eq 2 -and $runs[1].Arguments -match '/Menu\?Base -LiveCoding -ModelContextProtocolPort=18590 -game') 'Base shortcut behaviour changed.'

    foreach ($invalid in @(@{ Action = 'Live'; Base = $true }, @{ Action = 'Live'; CityServer = $true }, @{ Action = 'Play' })) {
        $failure = $null
        try { & $launcher @invalid -Menu -EngineRoot $engine } catch { $failure = $_ }
        Confirm ($failure.Exception.Message -eq 'Use Live -Menu without another location.') 'Expected the Menu choice to be rejected.'
    }
    Confirm ($runs.Count -eq 2) 'An incompatible choice launched a process.'

    New-FixtureFile 'Source/Shadyport/UI/ShadyportMenu.cpp'
    & $launcher Live -Menu -EngineRoot $engine -WarningVariable staleWarnings -WarningAction SilentlyContinue
    Confirm ($runs.Count -eq 2 -and ($staleWarnings -join ' ') -match 'Close it before relaunching') 'A stale menu source inside a subfolder was not detected.'

    New-FixtureFile 'Source/Shadyport/UI/ShadyportMenu.cpp' -AgeMinutes 40
    Remove-Item -LiteralPath (Join-Path $fixture 'Content/Shadyport/Maps/Menu.umap')
    $failure = $null
    try { & $launcher Live -Menu -EngineRoot $engine -WarningAction SilentlyContinue } catch { $failure = $_ }
    Confirm ($failure.Exception.Message -match '^Missing Menu\.umap' -and $runs.Count -eq 2) 'Expected the menu map to be required.'
    New-FixtureFile 'Content/Shadyport/Maps/Menu.umap'
    New-FixtureFile 'Source/Shadyport/Audio/ShadyportSfx.cpp' -AgeMinutes 40
    & $launcher Live -Simulation -SimulationProfile 0 -EngineRoot $engine
    Confirm ($runs.Count -eq 3 -and $runs[2].Arguments -match 'Simulacao\?Profile=0 .*Port=18748 ') 'Wrong Caldeira launch.'
    & $launcher Live -Simulation -EngineRoot $engine
    Confirm ($runs.Count -eq 4 -and $runs[3].Arguments -match 'Simulacao\?Profile=1 .*Port=18592 ') 'Simulation default changed.'
    Write-Output 'Shadyport launcher PASS'
} finally {
    $resolved = (Resolve-Path -LiteralPath $fixture).ProviderPath
    $output = (Resolve-Path -LiteralPath "$PSScriptRoot/../output").ProviderPath
    if ((Split-Path -Parent $resolved) -eq $output) { Remove-Item -LiteralPath $resolved -Recurse -Force }
}
