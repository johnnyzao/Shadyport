$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$cpp=Join-Path $PSScriptRoot 'rules.cpp'
$temp=New-Item -ItemType Directory -Path (Join-Path $root ('output/test-'+[guid]::NewGuid().ToString('N')))
try {
    python -B (Join-Path $PSScriptRoot 'test_layout.py') -v
    if($LASTEXITCODE){throw 'Project layout test failed'}
    python -B (Join-Path $PSScriptRoot 'test_base_sounds.py') -v
    if($LASTEXITCODE){throw 'Base sound test failed'}
    python -B (Join-Path $PSScriptRoot 'test_shadyport_sfx.py') -v
    if($LASTEXITCODE){throw 'Barro mate sound tests failed'}
    $binary=Join-Path $temp.FullName 'rules.exe'
    $object=Join-Path $temp.FullName 'rules.obj'
    # The NDK alone lacks the MSVC standard headers used by the game rules.
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (!(Get-Command cl.exe -ErrorAction SilentlyContinue) -and (Test-Path -LiteralPath $vswhere)) {
        $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($vs) {
            $shell=Join-Path $vs 'Common7/Tools/Launch-VsDevShell.ps1'
            if (Test-Path -LiteralPath $shell) { & $shell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation }
        }
    }
    if (Get-Command cl.exe -ErrorAction SilentlyContinue) {
        & cl.exe /nologo /std:c++20 /W4 /WX /EHsc "/Fo$object" "/Fe$binary" $cpp
    } else {
        $clang=Get-ChildItem -Path "$env:LOCALAPPDATA/Android/Sdk/ndk/*/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe" -ErrorAction SilentlyContinue | Select-Object -Last 1
        if (!$clang) { throw 'Run this test in a Visual Studio Developer PowerShell or install the Android NDK.' }
        & $clang.FullName --target=x86_64-pc-windows-msvc -std=c++20 -Wall -Wextra -Werror -fno-stack-protector -fno-math-errno -DSHADYPORT_NO_CRT -O1 -c $cpp -o $object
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
