# Mochilas Cais

**Retiradas a 19 de dezembro de 2026.** A mochila do jogo é a [Duffel bag](../../Assets/Equipamento/Mochilas/Duffel/README.md), nos cinco níveis. O gerador fica como arquivo e voltar a importá-lo repõe as malhas antigas, que o jogo já não usa.

A roupa, os chapéus e os extras desta coleção saíram em dezembro de 2026. O gerador ainda os modela, porque partilham o atlas de cor, mas o importador ignora-os.

A coleção usa o esqueleto e o espaço de referência do Ladrão 1024. As peças são geradas pelo Blender 4.5 em centímetros. O ficheiro de origem é `Assets/Personagens/Modelos/Ladrao1024/SK_Ladrao.fbx`. O modelo jogável usa as costas corrigidas pelo exportador do Vestuário.

## Reconstrução

Na raiz do Shadyport, com Blender, Python, NumPy, OpenCV, Pillow e Unreal 5.9 disponíveis, executa este bloco em PowerShell. A importação substitui as mochilas, as miniaturas, o material e a textura em `/Game/Shadyport/Pessoas/Ladrao1024/Cais`. Não substitui o esqueleto partilhado nem o corpo.

```powershell
$ue = 'E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$run = New-Item -ItemType Directory -Path "output/cais-$([guid]::NewGuid().ToString('N'))"
try {
    $env:SHADYPORT_CAIS = $run.FullName
    blender -b --factory-startup --python-exit-code 1 -P Tools/Cais/model.py -- $run.FullName
    if ($LASTEXITCODE) { throw 'Falha ao modelar a coleção.' }
    python Tools/Cais/atlas.py $run.FullName
    if ($LASTEXITCODE) { throw 'Falha ao gerar a textura e as miniaturas.' }
    & $ue "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/Cais/import_cais.py" -AllowCommandletRendering -unattended -NoLiveCoding "-abslog=$($run.FullName)/import.log"
    if ($LASTEXITCODE -or !(Select-String -Quiet -Path "$($run.FullName)/import.log" -Pattern 'CAIS_OK')) {
        throw 'Falha ao importar a coleção.'
    }
} finally {
    Remove-Item Env:SHADYPORT_CAIS -ErrorAction SilentlyContinue
    if ($run.FullName.StartsWith((Join-Path $PWD 'output') + [IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $run.FullName -Recurse -Force
    }
}
```

## Encaixe e verificação

- As malhas estáticas usam a inversa da transformação do osso na pose de referência. As cinco mochilas acompanham `spine_05`. As alças estão incorporadas em cada mochila.
- Os UV de `M_Cais` escolhem uma amostra de tecido pigmentado em `T_Cais`. A semente fixa mantém a trama entre reconstruções.
- Os ícones são projeções ortográficas das malhas com teste de profundidade.
- A importação verifica a escala, a orientação e os materiais. Confirma o encaixe nas costas em movimento no jogo.
