# Caldeira HD

Os quatro GLB vieram da pasta Transferências do jogador, de uma geração Image-to-3D do Tripo. Os originais guardados aqui mantêm o mesmo SHA-256 dos ficheiros transferidos. Aplicam-se os termos da conta Tripo do jogador. Nenhum dos quatro ficheiros usa meshopt.

| Granada | Original | Triângulos de origem | Dimensões X × Y × Z em cm |
| --- | --- | ---: | --- |
| Mist | smoke grenade 3d model.glb | 22 093 | 8,29 × 7,45 × 16,20 |
| Tremor | he grenade 3d model.glb | 25 404 | 7,38 × 6,85 × 10,10 |
| Glare | flashbang 3d model.glb | 21 167 | 7,03 × 5,62 × 14,50 |
| Kelp | gas grenade 3d model.glb | 22 234 | 6,85 × 5,85 × 14,10 |

| Peça | Peça-mãe | Movimento | Pivô e contacto |
| --- | --- | --- | --- |
| Corpo | Raiz | Solidário à mão e depois ao projétil | Centro da caixa, alinhado com o ponto de pega da Caldeira |
| Espoleta, anilha e alavanca | Corpo | Solidárias ao corpo no gesto existente | Parte do mesmo atlas e da mesma malha. Não há articulação própria no gesto atual |

Mantive os triângulos, UV, silhuetas e marcas do atlas. Escala métrica uniforme por modelo, +Z para cima e a frente ilustrada em −Y no Blender. Os editáveis com texturas empacotadas estão em `HD/`. O acabamento mapeia a rugosidade para 0,36–0,86 e o metálico para 0,02–0,72. No Unreal, a textura normal 2K usa o canal verde invertido para DirectX e o RM 2K usa G para rugosidade e B para metálico.

## Reproduzir

A partir da raiz do Shadyport:

```powershell
New-Item -ItemType Directory -Force output/caldeira-hd
blender -b --factory-startup --python-exit-code 1 -P Assets/Granadas/Caldeira/acabamento_hd.py -- output/caldeira-hd
$engine = (Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9').InstalledDirectory
$root = (Get-Location).Path
python Tools/Testar.py -n 1 -- "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$root\Shadyport.uproject" -run=pythonscript "-script=$root\Assets\Granadas\Caldeira\importar_hd.py" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics "-abslog=$root\output\caldeira-hd\unreal.log"
```

O importador usa `/Game/Shadyport/Caldeira/{Nevoa,Sismo,Lume,Alga}_HD` para as malhas, com Nanite e colisão simples de caixa. O projétil conserva a sua própria colisão de jogo.

## Verificações

Reabri os quatro editáveis, confirmei as três texturas empacotadas de 2048 × 2048 e confirmei os pivôs no Blender. Inspecionei as seis direções ortográficas e a vista a três quartos com atlas e com material neutro. As folhas de inspeção ficam em `output/caldeira-hd/`. A validação do fecho dos dedos, das poses intermédias e do arremesso exige o teste no Pátio da Foz.

O importador UE 5.9 terminou com `CALDEIRA_HD_IMPORT PASS`. As quatro malhas guardadas têm Nanite ativo e dimensões iguais às do Blender. As malhas de recurso da Mist, Tremor, Glare e Kelp têm 1 759, 2 671, 1 964 e 2 481 triângulos, respetivamente. A primeira tentativa guardou só as texturas e o material da Mist porque o subsistema de edição da malha não está disponível no commandlet. O FBX final contém a caixa de colisão nomeada `UBX_<modelo>_00`, por isso o importador usa a colisão do próprio ficheiro.
