# Coleção Cais

A coleção usa o esqueleto e o espaço de referência do Ladrão 1024. As peças são geradas pelo Blender 4.5 em centímetros. O ficheiro de origem é `Assets/Personagens/Modelos/Ladrao1024/SK_Ladrao.fbx`. O modelo jogável usa as costas corrigidas pelo exportador do Vestuário.

## Reconstrução

Na raiz do Shadyport, com Blender, Python, NumPy, OpenCV, Pillow e Unreal 5.9 disponíveis, executa este bloco em PowerShell. A importação substitui os 31 recursos em `/Game/Shadyport/Pessoas/Ladrao1024/Cais`. Não substitui o esqueleto partilhado nem o corpo.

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

- `SK_Roupa01…06` acompanha a pose do corpo. Cada peça inclui gola, peito, flancos e costas. O blusão original fornece mangas, base e vincos.
- As malhas estáticas usam a inversa da transformação do osso na pose de referência. Os seis chapéus e os extras 02 e 04 acompanham a cabeça. Os outros extras e as cinco mochilas acompanham `spine_05`. As alças estão incorporadas em cada mochila.
- Os UV de `M_Cais` escolhem uma amostra de tecido pigmentado em `T_Cais`. A semente fixa mantém a trama entre reconstruções.
- Os ícones são projeções ortográficas das malhas com teste de profundidade. `T_Cais_UI` reserva as primeiras seis linhas para roupa, cabeça, extras, mochilas, luvas e sapatos. A célula 56 representa a opção vazia. As texturas `T_Mochila01…05` repetem as células das mochilas para o inventário.
- A importação verifica escala, orientação das mochilas, materiais e esqueleto. O importador FBX do Unreal pode reconstruir a pose de referência das peças de roupa. Confirma o resultado no Mostruário, em particular os ombros e a gola de perfil e de costas, e em movimento no jogo.
