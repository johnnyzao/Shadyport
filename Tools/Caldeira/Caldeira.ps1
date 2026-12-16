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
if(!$EngineRoot){throw 'Indica -EngineRoot com a instalação do Unreal 5.9.'}
$ue=Join-Path $EngineRoot Engine
$pr=Join-Path $PSScriptRoot Caldeira.uproject
$cmd=Join-Path $ue Binaries/Win64/UnrealEditor-Cmd.exe
$editor=Join-Path $ue Binaries/Win64/UnrealEditor.exe
$flags=@('-multiprocess','-NoLiveCoding','-NoSteam','-NoAnalytics','-nosplash','-nop4','-ModelContextProtocolPort=18662')
if($Acao -eq 'Compilar'){
    & "$ue/Build/BatchFiles/Build.bat" CaldeiraEditor Win64 Development "-Project=$pr" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3
    if($LASTEXITCODE){throw 'Falha ao compilar.'}
    return
}
if(!(Test-Path "$PSScriptRoot/Binaries/Win64/UnrealEditor-Caldeira.dll")){throw 'Executa .\Caldeira.ps1 Compilar primeiro.'}
if($Acao -eq 'Jogar'){
    Start-Process $editor -ArgumentList (@(('"'+$pr+'"'),'-game','-windowed','-ResX=1280','-ResY=720','-Study=Live','-ExecCmds="t.MaxFPS 60"')+$flags)
    return
}
$flags+=@('-unattended','-NoCrashDialog')
if($Acao -eq 'Importar'){
    & $cmd $pr -run=pythonscript "-script=$PSScriptRoot/importar.py" -nullrhi -NoSound @flags
    if($LASTEXITCODE){throw 'Falha a importar assets.'}
    return
}
$flags+=@('-game','-windowed','-RenderOffScreen','-ForceRes')
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$outputRoot=Join-Path $root 'output'
if($Acao -eq 'Captar'){
    if(!$Destino -or $Destino.Contains('"')){throw 'Indica uma subpasta em output/ para os WebP e MP4.'}
    if(Test-Path -LiteralPath "$root/Shadyport.uproject"){
        . (Join-Path $root 'Tests/Output.ps1')
        $Destino=Resolve-ShadyportTestOutput $Destino
        if($Destino.TrimEnd('\') -eq $outputRoot){throw 'Indica uma subpasta em output/ para cada captura.'}
    }
}
$tmp=Join-Path $outputRoot ('caldeira-sala-'+[guid]::NewGuid().ToString('N'))
New-Item $tmp -ItemType Directory -Force | Out-Null
try{
    if($Acao -eq 'Teste'){
        & $cmd $pr @flags -Study=PlayTest -ResX=960 -ResY=540 "-abslog=$tmp/keys.log"
        if($LASTEXITCODE -or @(Select-String "$tmp/keys.log" -Pattern 'CALDEIRA_KEY_OK').Count -ne 14){throw 'Falha de controlos.'}
        Write-Output '14 verificações de teclado passaram.'
        return
    }
    # Warm the material cache before the recorded passes.
    & $cmd $pr @flags -NoSound -Study=Check -ResX=640 -ResY=360 "-OutDir=$tmp" -First=0 -Last=8 "-abslog=$tmp/check.log"
    if($LASTEXITCODE -or (Select-String "$tmp/check.log" -Pattern 'error X[0-9]|Failed to compile Material' -Quiet)){throw 'Falha ao preparar os materiais.'}
    foreach($study in 'Orbit','Field'){
        $exposure=if($study -eq 'Orbit'){'-ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AutoExposure.Bias=1.0'}else{'-ini:Engine:[/Script/Engine.RendererSettings]:r.DefaultFeature.AutoExposure.Bias=-0.45'}
        $last=if($study -eq 'Orbit'){6}else{8}
        $w=if($study -eq 'Orbit'){1080}else{1152}
        $h=if($study -eq 'Orbit'){1080}else{648}
        $py=Start-Process python -WindowStyle Hidden -ArgumentList @(('"' + $PSScriptRoot + '/exportar.py"'),$study,('"'+$tmp+'"'),('"'+$Destino+'"'),0,$last) -PassThru
        & $cmd $pr @flags $exposure -NoSound "-Study=$study" "-OutDir=$tmp" "-Last=$last" "-ResX=$w" "-ResY=$h" "-abslog=$tmp/$study.log"
        $status=$LASTEXITCODE
        $py.WaitForExit()
        if($status -or $py.ExitCode){throw "Falha na captura $study"}
    }
}finally{
    if((Split-Path (Resolve-Path -LiteralPath $tmp).Path -Parent) -eq $outputRoot -and (Split-Path $tmp -Leaf) -match '^caldeira-sala-[0-9a-f]{32}$'){
        Remove-Item -LiteralPath $tmp -Recurse -Force
    }
}
