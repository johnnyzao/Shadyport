# Prepares a version for the testers in Builds/Release/<version>. Add -Publish to send it to GitHub.
# -Repository must be public, because the installer downloads without an account. It is fixed inside
# the installer, so changing it later means sending a new installer to everyone.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^\d{1,5}\.\d{1,5}\.\d{1,5}$')][string]$Version,
    [string]$Notes='',
    [ValidatePattern('^[\w.-]+/[\w.-]+$')][string]$Repository='johnnyzao/Shadyport-Alpha',
    [switch]$SkipPackage,
    [switch]$Publish
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$windows=Join-Path $root 'Builds/Shadyport/Windows'
$binaries=Join-Path $windows 'Shadyport/Binaries/Win64'
$powershell=Join-Path $PSHOME 'powershell.exe'
$utf8=New-Object Text.UTF8Encoding $false

if ($Publish) {
    # Check the destination first. Packaging takes several minutes.
    $target=gh repo view $Repository --json visibility,isEmpty | ConvertFrom-Json
    if ($LASTEXITCODE) { throw "GitHub repository $Repository was not found." }
    if ($target.visibility -ne 'PUBLIC') { throw "$Repository is not public, so the installer could not download from it." }
    if ($target.isEmpty) { throw "$Repository needs a first commit, such as a README, before it can hold versions." }
    $published=@(gh release list --repo $Repository --limit 100 --json tagName | ConvertFrom-Json | ForEach-Object { $_.tagName })
    if ($LASTEXITCODE) { throw 'Could not list the published versions.' }
    if ($published -contains "v$Version") { throw "Version $Version is already published. Choose the next number." }
}

if (!$SkipPackage) {
    $ini=Join-Path $root 'Config/DefaultGame.ini'
    $text=[IO.File]::ReadAllText($ini)
    $next=[regex]::Replace($text,'(?m)^ProjectVersion=[^\r\n]*',"ProjectVersion=$Version")
    if ($next -notmatch "(?m)^ProjectVersion=$([regex]::Escape($Version))\r?$") { throw 'ProjectVersion is missing from DefaultGame.ini.' }
    if ($next -ne $text) { [IO.File]::WriteAllText($ini,$next,$utf8) }
    & $powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'Tools/Shadyport.ps1') Package
    if ($LASTEXITCODE) { throw "Package: $LASTEXITCODE" }
}

# The testers may not have the Visual C++ runtime, so the game carries its own copy.
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$runtime=& $vswhere -products '*' -all -property installationPath |
    ForEach-Object { Get-ChildItem -Path (Join-Path $_ 'VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT') -Directory -ErrorAction SilentlyContinue } |
    Sort-Object { [version]$_.Parent.Parent.Name } | Select-Object -Last 1
if (!$runtime) { throw 'The Visual C++ redistributable files are missing from the Build Tools.' }
Get-ChildItem -LiteralPath $runtime.FullName -Filter *.dll | Copy-Item -Destination $binaries

# AlphaNet checks the actual runtime configuration, including on -SkipPackage.
$gameExe=Join-Path $binaries 'Shadyport.exe'
$testedHash=(Get-FileHash -LiteralPath $gameExe -Algorithm SHA256).Hash
& $powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'Tests/AlphaNet.ps1') -Executable $gameExe -ExpectVersion $Version
if ($LASTEXITCODE) { throw 'The packaged game failed the Alpha-Tester test. Nothing was published.' }

$out=Join-Path $root "Builds/Release/$Version"
New-Item -ItemType Directory -Path $out -Force | Out-Null
$name="Shadyport-$Version.zip"
$zip=Join-Path $out $name
if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip }
Add-Type -AssemblyName System.IO.Compression,System.IO.Compression.FileSystem
$base=(Resolve-Path -LiteralPath $windows).Path
$unpacked=0L
$archive=[IO.Compression.ZipFile]::Open($zip,'Create')
try {
    foreach ($file in Get-ChildItem -LiteralPath $base -Recurse -File) {
        $relative=$file.FullName.Substring($base.Length+1).Replace('\','/')
        # Saved holds the settings and progress of whoever played this copy.
        if ($relative -match '(^|/)Saved/|\.pdb$|^Manifest_') { continue }
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$file.FullName,"Shadyport/$relative",'Optimal') | Out-Null
        $unpacked+=$file.Length
    }
} finally { $archive.Dispose() }
$check=[IO.Compression.ZipFile]::OpenRead($zip)
try {
    $entry=$check.GetEntry('Shadyport/Shadyport/Binaries/Win64/Shadyport.exe')
    if (!$entry) { throw 'Missing Alpha game executable in ZIP.' }
    $stream=$entry.Open()
    try { $packedHash=(Get-FileHash -InputStream $stream -Algorithm SHA256).Hash }
    finally { $stream.Dispose() }
    if ($packedHash -ne $testedHash) { throw 'Alpha executable differs from the tested Development build.' }
} finally { $check.Dispose() }
$hash=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
$feed=[ordered]@{version=$Version;file=$name;sha256=$hash;size=(Get-Item -LiteralPath $zip).Length;unpacked=$unpacked} | ConvertTo-Json
[IO.File]::WriteAllText((Join-Path $out 'latest.json'),$feed,$utf8)
$setup=Join-Path $out 'Shadyport-Setup.exe'
& (Join-Path $PSScriptRoot 'Build-Installer.ps1') -Repository $Repository -Output $setup
$message="**Shadyport $Version**`n"
if ($Notes) { $message+="$Notes`n" }
$message+="`nSe já tens o jogo, abre o atalho Shadyport e ele atualiza-se sozinho.`nSe é a primeira vez, instala por aqui: https://github.com/$Repository/releases/latest/download/Shadyport-Setup.exe`n"
[IO.File]::WriteAllText((Join-Path $out 'discord.txt'),$message,$utf8)
Write-Output "READY $out"

if ($Publish) {
    # gh keeps the release as a draft until every file is uploaded, so testers never see half a version.
    $text=if ($Notes) { $Notes } else { "Shadyport $Version" }
    gh release create "v$Version" $zip (Join-Path $out 'latest.json') $setup --repo $Repository --title "Shadyport $Version" --notes $text --latest
    if ($LASTEXITCODE) { throw "gh release: $LASTEXITCODE" }
    Write-Output "PUBLISHED https://github.com/$Repository/releases/latest"
}
