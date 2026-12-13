$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$cpp=Join-Path $PSScriptRoot 'rules.cpp'
$temp=New-Item -ItemType Directory -Path (Join-Path $root ('output/test-'+[guid]::NewGuid().ToString('N')))
try {
    python -B (Join-Path $PSScriptRoot 'test_layout.py') -v
    if($LASTEXITCODE){throw 'Project layout test failed'}
    python -B (Join-Path $PSScriptRoot 'test_baia.py') -v
    if($LASTEXITCODE){throw 'Map or audio test failed'}
    python -B (Join-Path $PSScriptRoot 'test_fuga_sfx.py') -v
    if($LASTEXITCODE){throw 'Barro mate sound tests failed'}
    $binary=Join-Path $temp.FullName 'rules.exe'
    $object=Join-Path $temp.FullName 'rules.obj'
    if (Get-Command cl.exe -ErrorAction SilentlyContinue) {
        & cl.exe /nologo /std:c++20 /W4 /WX /EHsc "/Fo$object" "/Fe$binary" $cpp
    } else {
        $clang=Get-ChildItem -Path "$env:LOCALAPPDATA/Android/Sdk/ndk/*/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe" -ErrorAction SilentlyContinue | Select-Object -Last 1
        if (!$clang) { throw 'Run this test in a Visual Studio Developer PowerShell or install the Android NDK.' }
        & $clang.FullName --target=x86_64-pc-windows-msvc -std=c++20 -Wall -Wextra -Werror -fno-stack-protector -fno-math-errno -DFUGA_NO_CRT -O1 -c $cpp -o $object
        if ($LASTEXITCODE) {throw 'Clang failed'}
        & (Join-Path $clang.DirectoryName 'ld.lld.exe') -flavor link /subsystem:console /entry:RunTests /nodefaultlib "/out:$binary" $object
    }
    if ($LASTEXITCODE) {throw 'Rules build failed'}
    & $binary
    if ($LASTEXITCODE) {throw "Rule failure at line $LASTEXITCODE"}
    Write-Output 'C++ rules OK'
} finally {
    Get-ChildItem -LiteralPath $temp.FullName -File | Remove-Item
    Remove-Item -LiteralPath $temp.FullName
}
