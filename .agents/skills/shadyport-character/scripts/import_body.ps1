# Puts a finished character in Unreal. From the project root, with the game closed:
#   powershell -NoProfile -File .agents/skills/shadyport-character/scripts/import_body.ps1 -Name SK_Model_M -Fbx output/new/SK_New.fbx
#   powershell -NoProfile -File .agents/skills/shadyport-character/scripts/import_body.ps1 -Name SK_Model_M -Levels [-Write]
# -Like names the asset that gives materials, skeleton and physics body when -Name is new. It waits for the game and any build, and closes neither.
param([Parameter(Mandatory)][string]$Name,[string]$Fbx='',[string]$Like='',[switch]$Levels,[switch]$Write,[string]$Keep='.25,.125',[int]$WaitMinutes=60)
$ErrorActionPreference='Stop'
$root=(Get-Location).Path
if(!(Test-Path "$root/Shadyport.uproject")){throw 'run it from the project root'}
if(!$Levels -and !$Fbx){throw 'give -Fbx, or -Levels'}
$out="$root/output/character";New-Item -ItemType Directory -Force $out | Out-Null
$file="$root/Content/Shadyport/People/Street/$Name.uasset"
if(!$Like){$Like=$Name}
$end=(Get-Date).AddMinutes($WaitMinutes)
while(Get-Process UnrealEditor,UnrealEditor-Cmd,Shadyport,cl,link -ErrorAction SilentlyContinue){if((Get-Date) -gt $end){throw 'the game or a build is still open'};Start-Sleep 5}
if((Test-Path $file) -and (!$Levels -or $Write)){Copy-Item $file "$out/$Name-$(Get-Date -Format yyyyMMdd-HHmmss).uasset"}
$env:BODY_NAME=$Name;$env:BODY_LIKE=$Like;$env:BODY_KEEP=$Keep;$env:BODY_WRITE=[int][bool]$Write
if(!$Levels){$env:BODY_FBX=((Resolve-Path $Fbx).Path -replace '\\','/')}
$script=if($Levels){'far_levels.py'}else{'import_body.py'}
$engine=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$log="$out/$Name-$($script -replace '\.py$','').log"
$opts=@("$root/Shadyport.uproject",'-unattended','-nosplash','-nop4','-NoSound','-NoLiveCoding','-NoAnalytics','-multiprocess',"-abslog=$log",'-RenderOffscreen','-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384','-EnablePlugins=SkeletalReduction,GeometryScripting,HairStrands,AlembicHairImporter','-AllowCommandletRendering','-run=pythonscript',"-script=$($PSScriptRoot -replace '\\','/')/$script")
$p=& "$root/Tools/Invoke-ShadyportEditor.ps1" -FilePath "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $opts -WindowStyle Hidden
if(!$p.WaitForExit(420000)){$p.Kill();throw 'Unreal took more than seven minutes'}
Select-String -Path $log -Pattern 'BODY |LogPython: Error' | Select-Object -Last 15 | ForEach-Object Line
# The exit code says nothing: only the last line is proof
if(!(Select-String -Path $log -Pattern 'BODY saved|BODY tried' -Quiet) -or (Select-String -Path $log -Pattern 'LogPython: Error' -Quiet)){Write-Output 'FAILED: nothing usable was saved';exit 1}
