# FUGA · Originais

Consulta o [índice por família](../Docs/Organizacao-FUGA.md#encontrar-os-originais) para encontrar arte, modelos, áudio e estudos. Os recursos importados ficam em [Content/Shadyport](../Content/Shadyport/).

## Estúdio 3D

Abre [FUGA.blend](Partilhados/FUGA.blend) no Blender 4.5. O seletor de cenas apresenta **Garagem**, **Estaleiro** e **Guarda-roupa**. Cada modelo tem uma coleção e um objeto pai. A coleção Estúdio contém a base, a câmara e as luzes. Usa a tecla 0 do teclado numérico para alternar a câmara e a vista livre.

Também podes importar os 17 GLB em separado. As dimensões estão em metros.

- [Garagem](Veiculos/Modelos/Garagem/) inclui sete carroçarias com jantes, vidros e acabamentos. Cada veículo é uma malha estática.
- [Estaleiro](Armas/Estaleiro/Modelos/) inclui as sete malhas GLB aprovadas. O Blender importa-as sem alterar os originais.
- [Guarda-roupa](Vestuario/Modelos/) inclui as peças originais dos conjuntos Maré Alta, Farol e Oficina em pose de exposição. Os conjuntos externos são estáticos e não incluem o corpo nem o esqueleto dos manequins da Epic. No Unreal as peças ligam-se aos ossos da personagem.

## Reprodução

Na raiz do projeto, depois de compilar o editor, corre o teste do Mostruário e a conversão com o Blender. O teste extrai apenas os modelos originais. O terceiro comando reconstrói o ficheiro de estúdio a partir dos GLB.

```powershell
$run=New-Item -ItemType Directory -Path (Join-Path $PWD ('.artifacts/models-'+[guid]::NewGuid().ToString('N')))
try {
    .\Tests\Gallery.ps1 -ExportDirectory $run.FullName
    blender -b --factory-startup --python-exit-code 1 --python .\Tools\export_models.py -- $run.FullName
    if ($LASTEXITCODE) {throw 'Falha ao criar os GLB'}
    blender -b --factory-startup --python-exit-code 1 --python .\Tools\studio.py
    if ($LASTEXITCODE) {throw 'Falha ao criar o estúdio'}
} finally {
    Get-ChildItem -LiteralPath $run.FullName -File | Remove-Item
    Remove-Item -LiteralPath $run.FullName
}
```

## Estaleiro 07

Os GLB aprovados em Assets/Armas/Estaleiro/Modelos são a fonte das malhas. O exportador prepara a orientação, as coordenadas UV, três texturas repetíveis e os pendentes Farol e Maré. O importador cria as instâncias de material e carrega os sete [sons originais](../Assets/Armas/Estaleiro/Audio/README.md). O estúdio Blender conserva o acabamento original dos GLB. Os detalhes de superfície e os pendentes são aplicados no Unreal.

Para reimportar, prepara uma pasta temporária vazia em .artifacts e aponta FUGA_ESTALEIRO_SRC para o caminho absoluto dessa pasta. Executa a partir da raiz do FUGA com o Unreal 5.9 e o Blender 4.5 disponíveis.

~~~powershell
blender -b --factory-startup --python-exit-code 1 -P Tools/export_estaleiro.py -- $env:FUGA_ESTALEIRO_SRC
if ($LASTEXITCODE) { throw 'Falha ao exportar o Estaleiro' }
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/import_estaleiro.py" -NullRHI -unattended -NoSound -NoLiveCoding -nop4 -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
if ($LASTEXITCODE) { throw 'Falha ao importar o Estaleiro' }
~~~

Remove a pasta temporária desta execução no fim. Para regenerar os WAV usa python -B Tools/estaleiro_audio.py antes da importação.
