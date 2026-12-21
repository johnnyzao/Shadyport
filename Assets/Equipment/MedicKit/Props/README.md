# MedicKit · adereços da proposta 01

O modelo de origem é [socorro.glb](../../Revision-03/models/socorro.glb). O ficheiro medkit.blend contém as peças editáveis. O medkit.glb é a exportação usada na comparação do Estaleiro. A origem de Compress no blend está no tabuleiro e a do GLB está a zero para o visor a posicionar.

O exportador agrupa as peças por movimento e conserva os materiais lineares do Blender, com rugosidade de 0,56 para a caixa, faixas e botão, 0,80 para as borrachas e 0,92 para a gaze. As malhas são acessórios visuais, sem colisão física. O código do gesto controla a visibilidade. O kit já existe no jogo como MedicKit.

## Referenciais

Coordenadas locais em cm no Unreal. Para os pontos da preview em metros a conversão é (X,Z,Y) × 100. A reflexão X que o visor aplica ao Kit fica na geometria da caixa e da tampa. Os componentes usam escala unitária.

| Malha | Pivô e movimento | Triângulos no FBX |
| --- | --- | ---: |
| SM_MedicKit_Kit | Centro da caixa. A pega fixa fica em (+14,0,0) e a barra segue Y. O tabuleiro, as dobradiças, a gaze de reserva e as juntas ficam na caixa. | 7448 |
| SM_MedicKit_Lid | Eixo da dobradiça em (0,−9,5, +2,5) relativamente à caixa, com X como eixo de rotação. O fecho acompanha a tampa, a 19,5 cm em +Y. A abertura de 1,52 radianos eleva a extremidade livre. | 2660 |
| SM_MedicKit_Gauze | Centro da compressa. Posição de repouso 1,6 cm acima do centro do kit. Acompanha a mão direita. | 300 |
| SM_MedicKit_Wrapper | Mesmo pivô e pose da compressa. Ocultar quando o invólucro se rasga. | 2100 |

As malhas e os cinco materiais estão em `/Game/Shadyport/Equipment/MedicKit`. A tabela de dimensões e materiais está em manifest.json.

## Reprodução na raiz do projeto

```powershell
$src = (Resolve-Path Assets/Equipment/MedicKit/Aderecos).Path
blender -b -P "$src/build.py"
blender -b -P "$src/export.py"
$engine = (Get-ItemProperty 'HKLM:/SOFTWARE/EpicGames/Unreal Engine/5.9').InstalledDirectory
$dest = (New-Item -ItemType Directory -Force "output/medickit-import-$(Get-Date -Format yyyyMMdd-HHmmss)").FullName
python Tools/Testar.py -n 1 -- "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$src/import_post.py" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics "-abslog=$dest/import.log"
```

Para verificar os assets já gravados, repetir a última linha com `-MedicKitVerify`. Não é preciso gerar de novo o blend para exportar uma alteração feita diretamente nele.

## Verificação

Os quatro FBX foram reabertos no Blender 4.5.15. A comparação bidirecional dos vértices contra o GLB da preview deu erro máximo inferior a 0,000003 cm. Os índices mudam porque o GLB separa vértices nas costuras de UV e nas arestas duras. A prova de jogo em movimento, incluindo os contactos dos dedos e o encaixe na roupa, pertence aos testes da animação.

Em 19/12/2026, o commandlet Unreal 5.9 terminou com POSTO_IMPORT PASS e código 0. Gravou quatro malhas e cinco materiais. As caixas locais das quatro peças coincidiram com o manifesto e todas as secções receberam o material previsto. O Nanite ficou ativo em todas as peças. A consulta get_num_triangles(0) da geometria de recurso devolveu 1686, 566, 282 e 704 triângulos, respetivamente. As contagens da tabela referem-se à geometria fonte. A validação desta importação correu sem renderização.
