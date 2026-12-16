# Reconstruir a malha condutora

O exportador parte de `SK_Ladrao.fbx`, remove o saco da digitalização, reconstrói o painel das costas e suaviza o ombro. O resultado tem 253 932 triângulos e duas secções de material. Os morph targets de rosto e cabelo que ainda produz já não são usados.

## Reconstrução no Windows

Na raiz do FUGA, usa o Blender 4.5 e o Unreal 5.9. O FBX de origem é o `SK_Ladrao.fbx` que acompanha este documento.

```powershell
$ue = 'E:/EpicGames/UE_5.9/Engine/Binaries/Win64'
$scratch = New-Item -ItemType Directory -Path "output/ladrao-vestuario-$([guid]::NewGuid().ToString('N'))"
try {
    $env:SHADYPORT_LADRAO_VESTUARIO_FBX = Join-Path $scratch.FullName 'SK_Ladrao.fbx'
    blender -b --factory-startup --python-exit-code 1 -P Tools/export_ladrao_vestuario.py -- $env:SHADYPORT_LADRAO_VESTUARIO_FBX
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao exportar o FBX.' }
    & "$ue/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/import_ladrao_vestuario.py" -AllowCommandletRendering -unattended -NoLiveCoding "-abslog=$($scratch.FullName)/import.log"
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao importar a malha.' }
} finally {
    Remove-Item Env:SHADYPORT_LADRAO_VESTUARIO_FBX -ErrorAction SilentlyContinue
    $scratchPath = $scratch.FullName
    if ($scratchPath.StartsWith((Join-Path $PWD 'output') + [IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $scratchPath -Recurse -Force
    }
}
```

Para recompilar só os materiais, executa o mesmo comando do Unreal sem definir `SHADYPORT_LADRAO_VESTUARIO_FBX`. O script lê o shader de `Tools/ladrao_vestuario.hlsl`.
