[CmdletBinding()]
param(
    [ValidateSet('Jogar','Compilar','Importar','Teste','Captar')][string]$Acao='Jogar',
    [string]$EngineRoot=$env:UE_ROOT,
    [string]$Destino
)
$ErrorActionPreference='Stop'
if(!$EngineRoot){
    $EngineRoot=(Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9' -ErrorAction SilentlyContinue).InstalledDirectory
}
if(!$EngineRoot -and (Test-Path 'E:/EpicGames/UE_5.9')){$EngineRoot='E:/EpicGames/UE_5.9'}
if(!$EngineRoot){throw 'Specify -EngineRoot with the Unreal 5.9 installation.'}
$ue=Join-Path $EngineRoot Engine
$pr=Join-Path $PSScriptRoot Caldera.uproject
$cmd=Join-Path $ue Binaries/Win64/UnrealEditor-Cmd.exe
$editor=Join-Path $ue Binaries/Win64/UnrealEditor.exe
$flags=@('-multiprocess','-NoLiveCoding','-NoSteam','-NoAnalytics','-nosplash','-nop4','-ModelContextProtocolPort=18662')
if($Acao -eq 'Compilar'){
    & (Join-Path $PSScriptRoot '../Build.ps1') -Project $pr -Target CalderaEditor -EngineRoot $EngineRoot -Actions 3
    if($LASTEXITCODE){throw 'Build failed.'}
    return
}
if(!(Test-Path "$PSScriptRoot/Binaries/Win64/UnrealEditor-Caldera.dll")){throw 'Executa .\Caldera.ps1 Compilar primeiro.'}
if($Acao -eq 'Jogar'){
    Start-Process $editor -ArgumentList (@(('"'+$pr+'"'),'-game','-windowed','-ResX=1280','-ResY=720','-Study=Live','-ExecCmds="t.MaxFPS 60"')+$flags)
    return
}
$flags+=@('-unattended','-NoCrashDialog')
if($Acao -eq 'Importar'){
    & $cmd $pr -run=pythonscript "-script=$PSScriptRoot/import_assets.py" -nullrhi -NoSound @flags
    if($LASTEXITCODE){throw 'Failed to import assets.'}
    return
}
$flags+=@('-game','-windowed','-RenderOffScreen','-ForceRes')
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$outputRoot=Join-Path $root 'output'
if($Acao -eq 'Captar'){
    if(!$Destino -or $Destino.Contains('"')){throw 'Specify a subfolder of output/ for the WebP and MP4 files.'}
    if(Test-Path -LiteralPath "$root/Shadyport.uproject"){
        . (Join-Path $root 'Tests/Output.ps1')
        $Destino=Resolve-ShadyportTestOutput $Destino
        if($Destino.TrimEnd('\') -eq $outputRoot){throw 'Specify a subfolder of output/ for each capture.'}
    }
}
$tmp=Join-Path $outputRoot ('caldeira-sala-'+[guid]::NewGuid().ToString('N'))
New-Item $tmp -ItemType Directory -Force | Out-Null
try{
    if($Acao -eq 'Teste'){
        & $cmd $pr @flags -Study=PlayTest -ResX=960 -ResY=540 "-abslog=$tmp/keys.log"
        if($LASTEXITCODE -or @(Select-String "$tmp/keys.log" -Pattern 'CALDEIRA_KEY_OK').Count -ne 14){throw 'Controls check failed.'}
        Write-Output '14 keyboard checks passed.'
        return
    }
    # Warm the material cache before the recorded passes.
    & $cmd $pr @flags -NoSound -Study=Check -ResX=640 -ResY=360 "-OutDir=$tmp" -First=0 -Last=8 "-abslog=$tmp/check.log"
    if($LASTEXITCODE -or (Select-String "$tmp/check.log" -Pattern 'error X[0-9]|Failed to compile Material' -Quiet)){throw 'Failed to prepare the materials.'}
    foreach($study in 'Orbit','Field'){
        $exposure=if($study -eq 'Orbit'){'-ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AutoExposure.Bias=1.0'}else{'-ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AutoExposure.Bias=-0.45'}
        $last=if($study -eq 'Orbit'){6}else{8}
        $w=if($study -eq 'Orbit'){1080}else{1152}
        $h=if($study -eq 'Orbit'){1080}else{648}
        $py=Start-Process python -WindowStyle Hidden -ArgumentList @(('"' + $PSScriptRoot + '/export_captures.py"'),$study,('"'+$tmp+'"'),('"'+$Destino+'"'),0,$last) -PassThru
        & $cmd $pr @flags $exposure -NoSound "-Study=$study" "-OutDir=$tmp" "-Last=$last" "-ResX=$w" "-ResY=$h" "-abslog=$tmp/$study.log"
        $status=$LASTEXITCODE
        $py.WaitForExit()
        if($status -or $py.ExitCode){throw "Capture failed for $study"}
    }
}finally{
    if((Split-Path (Resolve-Path -LiteralPath $tmp).Path -Parent) -eq $outputRoot -and (Split-Path $tmp -Leaf) -match '^caldeira-sala-[0-9a-f]{32}$'){
        Remove-Item -LiteralPath $tmp -Recurse -Force
    }
}
