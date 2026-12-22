param([ValidateSet("Buzz","Sweep","Curtain","Knot","Crest")][string[]]$Styles=@("Buzz","Sweep","Curtain","Knot","Crest"))
$ErrorActionPreference="Stop"
$blender="$env:LOCALAPPDATA/Programs/Blender/4.5.15/blender.exe"
& "$PSScriptRoot/BuildWriter.ps1"
foreach ($style in $Styles) {
    $file=(Resolve-Path "$PSScriptRoot/../RavenStyles/$style.blend").Path
    & $blender -b $file --python-exit-code 1 -P "$PSScriptRoot/Export.py"
    if ($LASTEXITCODE) {throw "Export failed for $style"}
}
