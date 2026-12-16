# Ladrão 1024 no Vestuário

O Vestuário usa a malha `/Game/Shadyport/Pessoas/Ladrao1024/Alfaiataria/SK_Ladrao` com as texturas, a pose de referência e o esqueleto da malha jogável. A versão Cais tem 253 932 triângulos e duas secções de material. O exportador remove o saco da digitalização, reconstrói o painel das costas e suaviza o ombro. O cabelo original e o rosto 06 correspondem à malha base. Os outros sete rostos e os três penteados usam morph targets.

As opções de cor preservam o padrão e os detalhes da textura. Os materiais calculam pelo píxel em que zona aplicar os parâmetros `Tint<Zona>` e `Strength<Zona>` e usam a posição na pose de referência para acompanhar a animação. Os óculos originais fazem parte da digitalização. A coleção Cais acrescenta seis peças de roupa ligadas ao esqueleto, seis chapéus, seis extras e cinco mochilas. O jogo lê a roupa da secção `Ladrão.Cais` e conserva o rosto do perfil anterior. As texturas de cor usam os originais 2048 × 2048 com compressão BC7.

## Reconstrução no Windows

Na raiz do FUGA, usa o Blender 4.5 e o Unreal 5.9. O FBX de origem é o `SK_Ladrao.fbx` que acompanha este documento.

```powershell
$ue = 'E:/EpicGames/UE_5.9/Engine/Binaries/Win64'
$scratch = New-Item -ItemType Directory -Path "output/ladrao-vestuario-$([guid]::NewGuid().ToString('N'))"
try {
    $env:FUGA_LADRAO_VESTUARIO_FBX = Join-Path $scratch.FullName 'SK_Ladrao.fbx'
    blender -b --factory-startup --python-exit-code 1 -P Tools/export_ladrao_vestuario.py -- $env:FUGA_LADRAO_VESTUARIO_FBX
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao exportar o FBX.' }
    & "$ue/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/import_ladrao_vestuario.py" -AllowCommandletRendering -unattended -NoLiveCoding "-abslog=$($scratch.FullName)/import.log"
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao importar o Vestuário.' }
} finally {
    Remove-Item Env:FUGA_LADRAO_VESTUARIO_FBX -ErrorAction SilentlyContinue
    $scratchPath = $scratch.FullName
    if ($scratchPath.StartsWith((Join-Path $PWD 'output') + [IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $scratchPath -Recurse -Force
    }
}
```

Para recompilar só os materiais, executa o mesmo comando do Unreal sem definir `FUGA_LADRAO_VESTUARIO_FBX`. O script lê o shader de `Tools/ladrao_vestuario.hlsl`.
