param([Parameter(Mandatory)][IO.FileInfo]$Module)
$ErrorActionPreference='Stop'
# The selected module may belong to a prebuilt copy without its own Tools directory.
$root=$Module.Directory.Parent.Parent.FullName
$source=[IO.Path]::GetFullPath((Join-Path $root 'Source'))+'\'
$objects=Join-Path $root 'Intermediate/Build/Win64/x64/UnrealEditor/Development/Shadyport'
$response=Join-Path $objects ($Module.Name+'.rsp')
# Use the linker's input list. The intermediate directory also contains retired
# sources, Live Coding patches and other variants that never entered this DLL.
if (![IO.File]::Exists($response)) { throw "Missing linker inputs for $($Module.Name). Rebuild ShadyportEditor." }
$count=0
$times=@{}
foreach ($line in [IO.File]::ReadAllLines($response)) {
    $obj=$line.Trim().Trim('"')
    if ($obj -notmatch '\.cpp\.obj$') { continue }
    $count++
    $deps=[IO.Path]::ChangeExtension($obj,'dep.json')
    if (![IO.File]::Exists($obj) -or ![IO.File]::Exists($deps)) { throw "Missing compiler inputs for $obj" }
    $compiled=[IO.File]::GetLastWriteTimeUtc($obj)
    if ($compiled -gt $Module.LastWriteTimeUtc) { throw "Object newer than $($Module.Name): $obj" }
    $data=([IO.File]::ReadAllText($deps) | ConvertFrom-Json).Data
    if (!$data.Source -or !$data.Includes) { throw "Invalid dependency file: $deps" }
    foreach ($path in (@($data.Source)+$data.Includes)) {
        $file=$path.Replace('/','\')
        if (!$file.StartsWith($source,[StringComparison]::OrdinalIgnoreCase)) { continue }
        if (!$times.ContainsKey($file)) {
            if (![IO.File]::Exists($file)) { throw "Missing source dependency: $file" }
            $times[$file]=[IO.File]::GetLastWriteTimeUtc($file)
        }
        # An edit after linkage cannot have affected this already linked module.
        if ($times[$file] -gt $compiled -and $times[$file] -le $Module.LastWriteTimeUtc) {
            throw "Inconsistent $($Module.Name): $obj predates $file. Rebuild ShadyportEditor."
        }
    }
}
if (!$count) { throw "No C++ objects found in $response" }
