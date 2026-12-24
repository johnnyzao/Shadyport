param([switch]$AllowMissing,[switch]$WaitOnly,[string]$ProjectRoot)
$ErrorActionPreference='Stop'
$root=if ($ProjectRoot) { $ProjectRoot } else { Split-Path -Parent $PSScriptRoot }
$bin=Join-Path $root 'Binaries/Win64'
$manifest=Join-Path $bin 'UnrealEditor.modules'
$project=(Join-Path $root 'Shadyport.uproject').Replace('/','\')

# UBT can remove the manifest long before it replaces the previous DLL.
# Ignore SDK probes and other projects sharing this engine.
$waiting=$false
while ($true) {
    $build=Get-CimInstance Win32_Process -Filter "Name='dotnet.exe' OR Name='UnrealBuildTool.exe' OR Name='cmd.exe'" |
        Where-Object {
            $line=([string]$_.CommandLine).Replace('/','\')
            ($_.Name -ne 'cmd.exe' -or ($line -match '\bBuild\.bat\b' -and $line -notmatch '[&|]')) -and
                $line -match '(UnrealBuildTool\.(dll|exe)|\bBuild\.bat)\b' -and
                $line -match '\bShadyportEditor\b' -and
                $line.IndexOf($project,[StringComparison]::OrdinalIgnoreCase) -ge 0
        }
    if (!$build) { break }
    if (!$waiting) { Write-Host 'Waiting for ShadyportEditor to finish building...'; $waiting=$true }
    Start-Sleep -Seconds 1
}

if ($WaitOnly) { return }
$name=$null
try {
    $name=(Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json).Modules.Shadyport
} catch {
    Write-Verbose $_.Exception.Message
}
if ($name -match 'DebugGame') { throw 'Shadyport Live requires Development. DebugGame launch blocked.' }
if ($name -is [string] -and $name -match '^UnrealEditor-Shadyport(-[0-9]+)?\.dll$') {
    $dll=Get-Item -LiteralPath (Join-Path $bin $name) -ErrorAction SilentlyContinue
    if ($dll -and !$dll.PSIsContainer -and $dll.Length -gt 0) {
        try {
            $pending=Join-Path $root 'Intermediate/ShadyportEditor.pending'
            if ([IO.File]::Exists($pending)) {
                throw 'Unverified Shadyport build. Run Tools/Shadyport.ps1 Build before launching.'
            }
            & (Join-Path $PSScriptRoot 'Test-ShadyportObjects.ps1') -Module $dll
            return $dll
        } catch {
            if (!$AllowMissing) { throw }
            Write-Warning $_.Exception.Message
            return
        }
    }
}
if (!$AllowMissing) { throw "Missing or invalid Shadyport Development module. Check $manifest and the build log." }
