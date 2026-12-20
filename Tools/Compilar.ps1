[CmdletBinding()]
param(
    [string]$Project,
    [string]$Target='ShadyportEditor',
    [ValidateSet('Development','DebugGame')][string]$Configuration='Development',
    [string]$EngineRoot=$env:UE_ROOT,
    [ValidateRange(1,4)][int]$Slots=2,
    [ValidateRange(1,16)][int]$Actions=6,
    [ValidateRange(0,64)][int]$SpareMemoryGB=8,
    [ValidateRange(0,30)][int]$StartGap=3,
    [string[]]$ExtraArgs=@()
)
# Build queue shared by every session. Different project copies compile side by side.
# Requests for the same copy never kill each other: those that arrive during a build
# wait, then share a single build that already includes everybody's saved changes.
$ErrorActionPreference='Stop'
$requested=[DateTime]::UtcNow.Ticks
if (!$Project) { $Project=Join-Path (Split-Path -Parent $PSScriptRoot) 'Shadyport.uproject' }
$Project=(Get-Item -LiteralPath $Project).FullName
if (!$EngineRoot) {
    $EngineRoot=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9' -ErrorAction SilentlyContinue).InstalledDirectory
}
if (!$EngineRoot) { throw 'Unreal Engine 5.9 not found. Use -EngineRoot.' }
$engine=(Get-Item -LiteralPath (Join-Path $EngineRoot 'Engine')).FullName
$ubt=Join-Path $engine 'Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll'
$dotnet=Get-ChildItem -Path (Join-Path $engine 'Binaries/ThirdParty/DotNet/*/win-x64/dotnet.exe') | Select-Object -Last 1
if (!$dotnet -or !(Test-Path -LiteralPath $ubt)) { throw "UnrealBuildTool missing in $engine." }

$sha=[Security.Cryptography.SHA1]::Create()
function Get-Key([string]$Text) {
    ([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($Text.ToLowerInvariant()))) -replace '-').Substring(0,16)
}
function Wait-Mutex([Threading.Mutex]$Mutex,[int]$Milliseconds) {
    # A killed session abandons its mutex. Windows hands it to the next one in line.
    try { $Mutex.WaitOne($Milliseconds) } catch [Threading.AbandonedMutexException] { $true }
}
function Wait-StartGap {
    # UnrealBuildTool opens one fixed trace file per machine as it starts, so two
    # simultaneous starts can crash. Spacing them out is enough.
    $gate=[Threading.Mutex]::new($false,"Local\Shadyport-Compilar-$(Get-Key $engine)-Start")
    while (!(Wait-Mutex $gate 5000)) { }
    try {
        $stamp=Join-Path ([IO.Path]::GetTempPath()) "Shadyport-Compilar-$(Get-Key $engine).start"
        $age=if (Test-Path -LiteralPath $stamp) { ([DateTime]::UtcNow-(Get-Item -LiteralPath $stamp).LastWriteTimeUtc).TotalSeconds } else { $StartGap }
        if ($age -ge 0 -and $age -lt $StartGap) { Start-Sleep -Milliseconds ([int](($StartGap-$age)*1000)) }
        Set-Content -LiteralPath $stamp -Value $PID
    } finally { $gate.ReleaseMutex(); $gate.Dispose() }
}
function Get-ForeignBuild {
    # Builds started outside this queue (Build.bat, Live Coding) or left behind by a killed session.
    Get-CimInstance Win32_Process -Filter "Name='dotnet.exe' OR Name='cmd.exe'" | Where-Object {
        $_.CommandLine -match 'UnrealBuildTool\.dll|Build\.bat' -and
        $_.CommandLine.Replace('/','\').IndexOf($Project,[StringComparison]::OrdinalIgnoreCase) -ge 0
    }
}

# A game or test left open keeps the old DLL loaded. Windows still lets it be renamed: whoever
# has it open carries on with the old one and the linker writes the new one in its place.
$binaries=Join-Path (Split-Path -Parent $Project) 'Binaries/Win64'
function Move-HeldModule {
    [void][IO.Directory]::CreateDirectory($retired)
    # Copies that nobody has open any more.
    Get-ChildItem -LiteralPath $retired -File | Remove-Item -Force -ErrorAction SilentlyContinue
    foreach ($file in 'UnrealEditor-Shadyport.dll','UnrealEditor-Shadyport.pdb') {
        $path=Join-Path $binaries $file
        if (!(Test-Path -LiteralPath $path)) { continue }
        try { [IO.File]::Open($path,'Open','ReadWrite','None').Dispose() } catch {
            $aside=Join-Path $retired ("{0}-{1}" -f [DateTime]::UtcNow.Ticks,$file)
            try { [IO.File]::Move($path,$aside) } catch { Write-Host "Could not set $file aside: $($_.Exception.Message)"; continue }
            Write-Host "$file is in use by an open game or test. Set aside, and they keep the old version."
            [PSCustomObject]@{Path=$path;Aside=$aside}
        }
    }
}
$state=Join-Path (Split-Path -Parent $Project) 'Intermediate/Compilar'
$retired=Join-Path $state 'presas'
[void][IO.Directory]::CreateDirectory($state)
$name="$Target-$Configuration-$(Get-Key ($ExtraArgs -join ' '))"
$last=Join-Path $state "$name.json"
$log=Join-Path $state "$name.log"
$own=[Threading.Mutex]::new($false,"Local\Shadyport-Compilar-$(Get-Key $Project)")
$slot=$null
$held=$false
$code=1
$bulk=Join-Path $PSScriptRoot 'Bulk.py'
$bulkRoot=Split-Path -Parent $Project
$registered=$false
try {
    $held=Wait-Mutex $own 0
    if (!$held) {
        Write-Host 'Another session is compiling this copy. Waiting to include these changes in the next build.'
        while (!(Wait-Mutex $own 5000)) { }
        $held=$true
    }
    $done=if (Test-Path -LiteralPath $last) { try { Get-Content -Raw -LiteralPath $last | ConvertFrom-Json } catch { } }
    if ($done -and [long]$done.Started -ge $requested) {
        # It started after this request, so it read the same saved files.
        Write-Host "Already covered by a build that started after this request. Log: $log"
        Get-Content -LiteralPath $log | Select-String -Pattern 'error|^Result:' | Select-Object -First 30 | ForEach-Object { Write-Host $_.Line }
        $code=[int]$done.Code
    } else {
        $told=$false
        while ($other=Get-ForeignBuild) {
            if (!$told) { Write-Host "Waiting for a build outside the queue (PID $(@($other.ProcessId) -join ', '))."; $told=$true }
            Start-Sleep -Seconds 2
        }
        $told=$false
        while (!$slot) {
            for ($i=1; $i -le $Slots -and !$slot; $i++) {
                # The first slot is always usable. The others need memory to spare.
                if ($i -gt 1 -and (Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory -lt $SpareMemoryGB*1MB) { break }
                $candidate=[Threading.Mutex]::new($false,"Local\Shadyport-Compilar-$(Get-Key $engine)-Slot-$i")
                if (Wait-Mutex $candidate 0) { $slot=$candidate } else { $candidate.Dispose() }
            }
            if (!$slot) {
                if (!$told) { Write-Host "Waiting for a build slot (up to $Slots at once, while memory allows)."; $told=$true }
                Start-Sleep -Seconds 1
            }
        }
        $standard=($Target -eq 'ShadyportEditor' -and $Configuration -eq 'Development' -and !$ExtraArgs.Count)
        $operation=if ($standard) { 'inicio' } else { 'verificar' }
        & python $bulk $operation --root $bulkRoot --pid $PID
        if ($LASTEXITCODE) { throw 'Bulk: build deferred. Check Tools/Bulk.py estado.' }
        $registered=$standard
        $env:DOTNET_ROOT=$dotnet.DirectoryName
        $env:DOTNET_MULTILEVEL_LOOKUP='0'
        $env:DOTNET_ROLL_FORWARD='LatestMajor'
        # Build.bat and the default UBT mutex put every copy in one machine-wide line.
        # The locks above replace them.
        Push-Location (Join-Path $engine 'Source')
        try {
            $moved=@()
            for ($try=1; $try -le 3; $try++) {
                Wait-StartGap
                if (Test-Path -LiteralPath $log) { Remove-Item -LiteralPath $log }
                $started=[DateTime]::UtcNow.Ticks
                & $dotnet.FullName $ubt $Target Win64 $Configuration "-Project=$Project" -NoMutex -NoHotReloadFromIDE -NoEngineChanges "-MaxParallelActions=$Actions" "-Log=$log" @ExtraArgs | Out-Host
                $code=$LASTEXITCODE
                if ($code -and $try -lt 3 -and (Test-Path -LiteralPath $log) -and
                    (Select-String -LiteralPath $log -Pattern 'LNK1104.*UnrealEditor-Shadyport\.(dll|pdb)|LNK1201' -Quiet)) {
                    $aside=@(Move-HeldModule)
                    if ($aside.Count) { $moved+=$aside; Write-Host 'Linking again.'; continue }
                }
                # A real compile error ends with a Result line. Without one, the tool itself crashed.
                if (!$code -or ((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern '^Result:' -Quiet))) { break }
                if ($try -lt 3) { Write-Host "UnrealBuildTool stopped before finishing (exit $code). Trying again." }
            }
        } finally { Pop-Location }
        # Never leave the project without the module it had.
        foreach ($item in $moved) { if (!(Test-Path -LiteralPath $item.Path)) { Move-Item -LiteralPath $item.Aside -Destination $item.Path } }
        [PSCustomObject]@{Started=$started;Code=$code} | ConvertTo-Json | Set-Content -LiteralPath $last -Encoding utf8
    }
} finally {
    if ($registered) {
        $result=if ($code -eq 0) { 'sucesso' } else { 'falha' }
        & python $bulk $result --root $bulkRoot --pid $PID
        if ($LASTEXITCODE) { $code=1 }
    }
    if ($slot) { $slot.ReleaseMutex(); $slot.Dispose() }
    if ($held) { $own.ReleaseMutex() }
    $own.Dispose()
    $sha.Dispose()
}
exit $code
