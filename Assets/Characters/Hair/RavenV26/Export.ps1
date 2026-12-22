param([Parameter(Mandatory)][string]$Run)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../../../..").Path
if ($Run -notmatch '^[A-Za-z0-9_-]+$') { throw 'Expected an output folder name' }
$q="$root/output/$Run"
$src=$PSScriptRoot
$bl="$env:LOCALAPPDATA/Programs/Blender/4.5.15/blender.exe"
New-Item -ItemType Directory -Force $q | Out-Null
& $bl -b "$src/RavenV26.blend" --python-exit-code 1 -P "$src/Export.py" -- "$q/fibers.bin"
if ($LASTEXITCODE) {throw 'Curve export failed'}
$third='E:/EpicGames/UE_5.9/Engine/Source/ThirdParty'
$a="$third/Alembic/Deploy/alembic-1.8.9"
$i="$third/Imath/Deploy/Imath-3.2.2"
$vc="${env:ProgramFiles(x86)}/Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat"
cmd.exe /c "call `"$vc`" >nul && cl /nologo /EHsc /std:c++17 /MD /O2 /I$a/include /I$i/include /I$i/include/Imath /Fo$q/Linear.obj /Fe$q/Linear.exe $src/Linear.cpp $a/VS2015/x64/lib/Alembic.lib $i/VS2015/x64/lib/Imath-3_2.lib"
if ($LASTEXITCODE) {throw 'Alembic writer build failed'}
& "$q/Linear.exe" "$q/fibers.bin" "$q/Groom_Raven_Wolfcut.abc"
if ($LASTEXITCODE) {throw 'Alembic export failed'}
Copy-Item "$src/Import.py" "$q/Import.py"
