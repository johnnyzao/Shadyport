function Resolve-ShadyportTestOutput([string]$Path) {
    $outputRoot = Join-Path (Split-Path -Parent $PSScriptRoot) 'output'
    if (![IO.Path]::IsPathRooted($Path)) {
        $relative = $Path -replace '^(\.([\\/])+)+', '' -replace '^output([\\/]+|$)', ''
        $Path = Join-Path $outputRoot $relative
    }
    $dest = [IO.Path]::GetFullPath($Path)
    if ($dest -ne $outputRoot -and !$dest.StartsWith("$outputRoot\", [StringComparison]::OrdinalIgnoreCase)) {
        throw "Guarda as capturas em $outputRoot"
    }
    return [IO.Directory]::CreateDirectory($dest).FullName
}
