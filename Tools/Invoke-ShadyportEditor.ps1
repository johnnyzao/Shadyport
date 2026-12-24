param(
    [Parameter(Mandatory)][string]$FilePath,
    [Parameter(Mandatory)][string[]]$ArgumentList,
    [ValidateSet('Normal','Hidden')][string]$WindowStyle='Hidden',
    [switch]$Build,
    [switch]$Wait,
    [string]$ProjectRoot
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if ($ProjectRoot) { $root=(Get-Item -LiteralPath $ProjectRoot).FullName }
$check=Join-Path $PSScriptRoot 'Wait-ShadyportModule.ps1'
function Get-ShadyportSourceState {
    $files=Get-ChildItem -LiteralPath (Join-Path $root 'Source') -Recurse -File |
        Where-Object Extension -in '.h','.hpp','.cpp','.inl','.cs' | Sort-Object FullName
    $sha=[Security.Cryptography.SHA256]::Create()
    try {
        foreach ($file in $files) {
            $hash=$sha.ComputeHash([IO.File]::ReadAllBytes($file.FullName))
            "$($file.FullName) $($file.LastWriteTimeUtc.Ticks) $([Convert]::ToBase64String($hash))"
        }
    } finally { $sha.Dispose() }
}
# Serialize project builds with startup, never with the whole game session.
if (!$Build) {
    $binary=Split-Path -Leaf $FilePath
    if ($binary -eq 'Shadyport.exe') {
        return Start-Process -FilePath $FilePath -ArgumentList $ArgumentList -WorkingDirectory $root -WindowStyle $WindowStyle -PassThru -Wait:$Wait
    }
    if ($binary -notin 'UnrealEditor.exe','UnrealEditor-Cmd.exe' -or ($ArgumentList -join ' ') -match '(?:^|\s)-debug(?:game)?(?:\s|$)') {
        throw 'Expected UnrealEditor Development or packaged Shadyport.exe.'
    }
    & $check -WaitOnly -ProjectRoot $root
}
$bulkResult=$null
$gate=[Threading.Mutex]::new($false, 'Local\ShadyportEditorStartup')
try {
    try { $null=$gate.WaitOne() } catch [Threading.AbandonedMutexException] { }
    try {
        if ($Build) {
            if ($ArgumentList -contains '-NoMutex') { throw 'ShadyportEditor requires the UnrealBuildTool mutex.' }
            if ($ArgumentList -notcontains '-WaitMutex') { $ArgumentList+='-WaitMutex' }
            $bulk=Join-Path $PSScriptRoot 'Bulk.py'
            & python $bulk start --root $root --pid $PID
            if ($LASTEXITCODE) { throw 'Bulk: build deferred. Check Tools/Bulk.py status.' }
            $bulkResult='failure'
            $pending=Join-Path $root 'Intermediate/ShadyportEditor.pending'
            [void][IO.Directory]::CreateDirectory((Split-Path -Parent $pending))
            for ($attempt=1; $attempt -le 2; $attempt++) {
                $before=(Get-ShadyportSourceState) -join [Environment]::NewLine
                [IO.File]::WriteAllText($pending,[string]$PID)
                & $FilePath @ArgumentList
                if ($LASTEXITCODE) { throw "UnrealBuildTool: $LASTEXITCODE" }
                try {
                    if ($before -cne ((Get-ShadyportSourceState) -join [Environment]::NewLine)) {
                        throw 'Shadyport source changed during compilation.'
                    }
                    $manifest=Join-Path $root 'Binaries/Win64/UnrealEditor.modules'
                    $name=(Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json).Modules.Shadyport
                    if ($name -notmatch '^UnrealEditor-Shadyport(-[0-9]+)?\.dll$') { throw 'Missing Development module.' }
                    $module=Get-Item -LiteralPath (Join-Path $root "Binaries/Win64/$name")
                    & (Join-Path $PSScriptRoot 'Test-ShadyportObjects.ps1') -Module $module
                    Remove-Item -LiteralPath $pending
                    break
                } catch {
                    if ($attempt -eq 2) { throw }
                    Write-Warning "$($_.Exception.Message) Rechecking dependencies and rebuilding once."
                    if ($ArgumentList -notcontains '-NoUBTMakefiles') { $ArgumentList+='-NoUBTMakefiles' }
                }
            }
            $bulkResult='success'
            return
        }
        $dll=& $check -ProjectRoot $root
        $proc=Start-Process -FilePath $FilePath -ArgumentList $ArgumentList -WorkingDirectory $root -WindowStyle $WindowStyle -PassThru
        $timer=[Diagnostics.Stopwatch]::StartNew()
        $loaded=$false
        while (!$proc.HasExited) {
            $proc.Refresh()
            if ($proc.Modules.FileName -contains $dll.FullName) { $loaded=$true; break }
            if ($timer.Elapsed.TotalSeconds -ge 120) {
                throw "Could not confirm $($dll.Name) in PID $($proc.Id) within 120s. Check the Unreal log."
            }
            Start-Sleep -Milliseconds 250
        }
        if (!$loaded) { throw "Unreal exited before loading $($dll.Name). Exit code $($proc.ExitCode)." }
    } finally {
        try {
            if ($Build -and $bulkResult) {
                & python $bulk $bulkResult --root $root --pid $PID
                if ($LASTEXITCODE) { throw 'Bulk: could not record build result.' }
            }
        } finally { $gate.ReleaseMutex() }
    }
} finally { $gate.Dispose() }
if ($Wait) { $proc.WaitForExit() }
return $proc
