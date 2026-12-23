# Bring the drawn texture of one car into Unreal without opening the game: import_atlas.ps1 <car> | materials
# One at a time on this machine: the next call waits. It never touches the textures or the material of another car.
param([Parameter(Mandatory)][ValidatePattern('^[a-z]+$')][string]$Car,[string]$Editor='E:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..\..\..").Path
$folder="$root\output\$Car-light"
$null=New-Item -ItemType Directory -Force $folder
$log="$folder\import.log"
if (Test-Path $log) { Remove-Item $log }
$gate=[Threading.Mutex]::new($false,'Local\Shadyport-Import-Atlas')
try { $null=$gate.WaitOne() } catch [Threading.AbandonedMutexException] { }
try {
    $env:SHADYPORT_CAR=$Car
    $p=& "$root\Tools\Invoke-ShadyportEditor.ps1" -FilePath $Editor -ArgumentList "`"$root\Shadyport.uproject`" -run=pythonscript -script=`"$root\Assets\Vehicles\Surface\atlas_material.py`" -AllowCommandletRendering -unattended -nosplash -NoSound -NoLiveCoding -NoSteam -Multiprocess -ModelContextProtocolPort=18797 -abslog=`"$log`""
    if (!$p.WaitForExit(500000)) { $p.Kill(); 'timeout' }
} finally { $gate.ReleaseMutex() }
Select-String $log -Pattern 'LogPython.*(BODY |Error|assert)|Traceback' | ForEach-Object Line
if (!(Select-String $log -Pattern 'BODY PASS' -Quiet)) { 'IMPORT FAIL'; exit 1 }
"IMPORT PASS $Car"
