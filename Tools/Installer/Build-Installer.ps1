# Compiles Shadyport-Setup.exe. It needs only the Visual Studio Build Tools and the .NET Framework in Windows.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[\w.-]+/[\w.-]+$')][string]$Repository,
    [Parameter(Mandatory)][string]$Output
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$art=Join-Path $root 'Assets/Interface/Menu/Tambor'
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$csc=& $vswhere -products '*' -all -property installationPath |
    ForEach-Object { Join-Path $_ 'MSBuild/Current/Bin/Roslyn/csc.exe' } |
    Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (!$csc) { throw 'The C# compiler of the Visual Studio Build Tools is missing.' }
$framework=Join-Path $env:windir 'Microsoft.NET/Framework64/v4.0.30319'
$Output=[IO.Path]::GetFullPath($Output)
Add-Type -AssemblyName System.Drawing
$work=(New-Item -ItemType Directory -Path (Join-Path $root ('output/installer-build-'+[guid]::NewGuid().ToString('N')))).FullName
try {
    # An .ico with PNG images, drawn from the coin in the menu.
    $coin=[Drawing.Image]::FromFile((Join-Path $art 'T_UiMoeda.png'))
    $images=foreach ($size in 16,24,32,48,256) {
        $bitmap=New-Object Drawing.Bitmap $size,$size
        $canvas=[Drawing.Graphics]::FromImage($bitmap)
        $canvas.InterpolationMode='HighQualityBicubic'
        $canvas.PixelOffsetMode='HighQuality'
        $canvas.DrawImage($coin,0,0,$size,$size)
        $memory=New-Object IO.MemoryStream
        $bitmap.Save($memory,[Drawing.Imaging.ImageFormat]::Png)
        $canvas.Dispose()
        $bitmap.Dispose()
        [pscustomobject]@{Size=$size;Bytes=$memory.ToArray()}
    }
    $coin.Dispose()
    $writer=New-Object IO.BinaryWriter ([IO.File]::Create((Join-Path $work 'icon.ico')))
    foreach ($value in 0,1,$images.Count) { $writer.Write([uint16]$value) }
    $offset=6+16*$images.Count
    foreach ($image in $images) {
        # 256 is written as 0.
        foreach ($value in ($image.Size%256),($image.Size%256),0,0) { $writer.Write([byte]$value) }
        foreach ($value in 1,32) { $writer.Write([uint16]$value) }
        foreach ($value in $image.Bytes.Length,$offset) { $writer.Write([uint32]$value) }
        $offset+=$image.Bytes.Length
    }
    foreach ($image in $images) { $writer.Write([byte[]]$image.Bytes) }
    $writer.Dispose()
    "namespace Shadyport { static class Feed { public const string Url=`"https://github.com/$Repository/releases/latest/download/`"; } }" |
        Set-Content -LiteralPath (Join-Path $work 'Feed.cs') -Encoding utf8
    $references='mscorlib','System','System.Core','System.Drawing','System.Windows.Forms','System.IO.Compression','System.IO.Compression.FileSystem','System.Web.Extensions' |
        ForEach-Object { "/reference:$framework/$_.dll" }
    $sources=@(Get-ChildItem -LiteralPath $PSScriptRoot -Filter *.cs | ForEach-Object FullName)+(Join-Path $work 'Feed.cs')
    & $csc /nologo /noconfig /nostdlib+ /optimize+ /deterministic+ /warnaserror+ /codepage:65001 /target:winexe /platform:x64 $references "/out:$Output" `
        "/win32icon:$work/icon.ico" "/win32manifest:$PSScriptRoot/app.manifest" "/resource:$art/T_Shadyport.png,logo.png" $sources
    if ($LASTEXITCODE) { throw "csc: $LASTEXITCODE" }
} finally { Remove-Item -LiteralPath $work -Recurse -Force }
