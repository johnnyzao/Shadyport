# Install the staged Win64 package without rebuilding it or touching user saves.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[0-9A-Fa-f]{64}$')][string]$ExpectedGameHash,
    [Parameter(Mandatory)][ValidatePattern('^[0-9A-Fa-f]{64}$')][string]$ExpectedContentHash,
    [switch]$WaitForExit,
    [switch]$VerifyOnly
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$stage=(Resolve-Path -LiteralPath (Join-Path $root 'Saved/StagedBuilds/Windows')).Path
$target=(Resolve-Path -LiteralPath (Join-Path $root 'Builds/FUGA/Windows')).Path
$game='Fuga\Binaries\Win64\Fuga.exe'
$content='Fuga\Content\Paks\Fuga-Windows.ucas'
function Test-FugaStage {
    if ((Get-FileHash -LiteralPath (Join-Path $stage $game)).Hash -ne $ExpectedGameHash -or
        (Get-FileHash -LiteralPath (Join-Path $stage $content)).Hash -ne $ExpectedContentHash) {
        throw 'Staged FUGA package changed. Test the new package before installing.'
    }
}
function Get-FugaPlayers {
    Get-Process -Name Fuga -ErrorAction SilentlyContinue | Where-Object {
        $_.Path -eq (Join-Path $target $game) -or $_.Path -eq (Join-Path $target 'Fuga.exe')
    }
}
Test-FugaStage
$oldHash=(Get-FileHash -LiteralPath (Join-Path $target $game)).Hash
$package=Get-ChildItem -LiteralPath $stage -Recurse -File | Where-Object {
    $_.FullName.Substring($stage.Length+1) -notmatch '(^|\\)Saved\\'
}
$changes=foreach ($item in $package) {
    $relative=$item.FullName.Substring($stage.Length+1)
    if ($relative -notmatch '^(Engine\\|Fuga\\(Content|Binaries)\\|Fuga\.exe$|Manifest_\w+\.txt$|NOTICES\.txt$)') {
        throw "Unexpected file in staged game $relative"
    }
    $dest=Join-Path $target $relative
    $hash=(Get-FileHash -LiteralPath $item.FullName).Hash
    if (!(Test-Path -LiteralPath $dest -PathType Leaf) -or (Get-FileHash -LiteralPath $dest).Hash -ne $hash) {
        [pscustomobject]@{Source=$item.FullName;Destination=$dest;Hash=$hash}
    }
}
if ($VerifyOnly) { $changes | Select-Object -ExpandProperty Destination; return }
if ($WaitForExit) {
    while (($players=Get-FugaPlayers)) {
        $players | Wait-Process -ErrorAction SilentlyContinue
    }
}
if ((Get-FileHash -LiteralPath (Join-Path $target $game)).Hash -ne $oldHash) {
    throw 'Another session updated the installed game.'
}
Test-FugaStage
if (Get-FugaPlayers) {throw 'The game is open.'}
foreach ($change in $changes) {
    $parent=Split-Path -Parent $change.Destination
    if (!(Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Path $parent | Out-Null }
    Copy-Item -LiteralPath $change.Source -Destination $change.Destination -Force
    if ((Get-FileHash -LiteralPath $change.Destination).Hash -ne $change.Hash) {
        throw "Installation failed for $($change.Destination)"
    }
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Fuga.ps1') -Destination (Join-Path $target 'Fuga.ps1')
Copy-Item -LiteralPath (Join-Path $root 'Docs/Equipa.md') -Destination (Join-Path $target 'Equipa.md')
Write-Output "FUGA Win64 installed and verified. SHA256 $ExpectedGameHash"
