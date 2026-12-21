# Itens médicos HD · Medkit, Syringe e Pills

Integração de 20/12/2026 dos três estudos PBR aprovados. O Medkit é o `MedicKit` (id 17) e a Syringe é a `Syringe` (id 20). Os Pills são o item novo `ShadyportTrade::Pills` (id 21), acrescentado no fim da lista para não mexer nos bits dos perfis guardados. O jogador escolheu esta opção na conversa.

## Origens

| Item | Conceito (Nano Banana) | Modelo Blender PBR | Estudo de origem |
| --- | --- | --- | --- |
| Medkit | `Fontes/MedicKit/kit.png` | `Fontes/MedicKit/kit-pbr.glb`, `kit.blend` | `output/med-pbr` |
| Pills | `Fontes/Pills/pills.png` | `Fontes/Pills/pills-pbr.glb`, `pills.blend` | `output/med-pbr` |
| Syringe | `Fontes/Syringe/syringe.png` | `Fontes/Syringe/syringe-pbr.glb`, `syringe.blend` | `output/syringe-pbr` |

Usei apenas as versões finais `-pbr`, nunca os modelos Antes (`-blender`, `bob`). As cópias mantêm os bytes. SHA-256: kit `98e8204f…441806`, pills `5cc7c12e…ce6159`, syringe `43767a70…67cedd`. As receitas (`kit.json`, `pills.json`, `steel.json`), os scripts de pintura e os README dos estudos acompanham cada fonte. VibeTextureDesigner 0.1.0 MIT, revisão `cd2ed2f5`. Blender 4.5.15. Não houve Tripo nem créditos.

## Peças, pivôs e limites

| Malha Unreal | Uso | Referencial | Triângulos | Nanite |
| --- | --- | --- | ---: | --- |
| `MedicKit/SM_MedicKit_Kit` | Caixa no gesto B (Costelas) | O mesmo de antes. A dobradiça de `SM_MedicKit_Lid` em (0, −9,5, 2,5) cm, eixo X | 57 520 | Sim |
| `MedicKit/SM_MedicKit_Lid` | Tampa articulada | Pivô no eixo da dobradiça. A tampa estende-se para +Y | 26 036 | Sim |
| `MedicKit/SM_MedicKit_Closed` | Kit fechado na mão (gesto A) | Frame da caixa, com colisão `UBX` | 83 556 | Sim |
| `Pills/SM_Pills` | Frasco na mão | Centro da caixa, +Z para cima, 87 mm | 88 236 | Sim |
| `Syringe/SM_Syringe` | Syringe inteira (gesto A) | Centro da syringe montada, +X para a agulha, 136 mm | 31 106 | Não (vidro) |
| `Syringe/SM_SyringeBarrel` | Corpo fixo (gesto GASP) | Mesmo pivô da montada | 17 496 | Não |
| `Syringe/SM_SyringePlunger` | Êmbolo móvel, +X ao injetar | Mesmo pivô da montada | 13 610 | Não |

- **Kit**: escala uniforme de 0,8 para manter o vão de 26 cm do kit anterior e o raio da tampa animada pelo `MedicKit.bin`. As peças acima do eixo da dobradiça abrem com a tampa. As duas guardas frontais atravessam a junta e foram cortadas pelo plano da dobradiça, com tampas nos cortes, para a metade de cima acompanhar a tampa. As dobradiças ficam na caixa. Limite: no kit novo a pega fica na frente, do lado omedickit à dobradiça. No anterior ficava no topo lateral (+X). Os contactos da mão esquerda do gesto B foram gravados para a pega antiga e têm de ser revistos na animação.
- **Syringe**: o referencial é o de `Tools/Atelier/SyringePartes.py`. O êmbolo leva a haste, o batente de borracha, os anéis de nitrilo, o colar superior, o serrilhado e o polegar com a cruz. O corpo leva o vidro, o soro, as bolhas, as graduações, o colar inferior, a flange e a agulha. O vidro, o soro âmbar e o ar das bolhas são materiais translúcidos separados (`M_Syringe_Glass`, `_Amber`, `_Air`) com iluminação por píxel. Os opacos são metais com mapas próprios ou constantes. Limite: o avanço de 1,1 cm do êmbolo no gesto GASP faz o batente entrar no soro, que não encolhe.
- **Pills**: a etiqueta mantém a folha curva de 0,16 mm com o canto levantado. O âmbar é opaco, como no estudo.

Materiais: Base Color em sRGB e normal OpenGL do estudo com o verde invertido uma única vez no Unreal (DirectX). O RM é linear, com G para rugosidade e B para metalicidade, ligado sem remapeamento. O kit e os Pills usam atlas de 2048 px e a syringe mapas de 1024 px. Os opacos são todos `BLEND_OPAQUE`.

## Ícones

`../Weapons/Icons2D/build_weapon_cards.py` reutiliza o pipeline Sombra das munições. Escreve cutouts transparentes (inventário e barra rápida, `T_Field_17/20/21`) e cartões neutros Sombra (Menu K e loja, `T_Supply_<Item>_Card`). O conceito do kit foi pintado num chão claro com shadow de contacto: o chão ligado à margem passa a #18181B antes do recorte. Sem números nas imagens.

## Jogo

- **Pills**: raridade Incomum (1), 1×1, pilha de 5, 150 cr na loja legal e 105 cr no mercado negro. Usa-se em 2 s com o gesto Eat e dá +25 HP. Não se usa com a vida cheia. Entra no atalho 6 com os outros curativos e nos cacifos e caixotes de campo, em vez de uma lata de Sardines em cada lista. Som provisório: reutiliza a mistura aprovada das Sardines até haver uma tomada própria aprovada. Os assaltos da Bahia (`Gameplay/Heists/`) não foram alterados porque pertenciam a outra sessão por commitar.
- **Medkit e Syringe**: jogabilidade, preços, raridades, tempos e clips inalterados. Só mudam as malhas e os ícones.

## Reproduzir

A partir da raiz:

```powershell
blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/Medical/finish_hd.py -- output/medicos-hd
python Assets/Equipment/Medical/Icons2D/build_cards.py
$engine = (Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9').InstalledDirectory
$root = (Get-Location).Path
python Tools/Testar.py -n 1 -- "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$root\Shadyport.uproject" -run=pythonscript "-script=$root\Assets\Equipment\Medical\import_hd.py" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics "-abslog=$root\output\medicos-hd\unreal.log"
```

Para só verificar os assets gravados, acrescenta `-MedicalVerify` à última linha.

## Verificações

2026-12-20, Unreal 5.9 Development:

- Compilação partilhada do lote pelo Bulk: `Result: Succeeded`. Três tentativas anteriores falharam por motivos alheios a este trabalho (DLL presa por um Unreal aberto, ficheiro de hot reload preso, erro em `ShadyportFitting.cpp` de outra sessão).
- `import_hd.py`: as 7 malhas passaram no confronto de limites com o manifesto (0,05 cm) e nos materiais por slot. Os ícones foram reimportados com `-MedicalPictures` quando não havia nenhum Unreal aberto, porque um jogo aberto prende `T_Field_*`.
- `Tests/medkit.py --mode A` e `--mode B`: PASS, com as 9 fases capturadas.
- Pills (id 21, 2 s) e Syringe (id 20, 4 s) passaram com `-PoseSupply` em `ShadyportPoseMotionTest`: 9 fases capturadas e malhas carregadas no jogo. A câmara fica atrás do ombro e o corpo tapa a mão, por isso as capturas não mostram o objeto de perto. A mão ainda precisa de ser revista em jogo ou com uma câmara frontal.
- `python Tests/languages.py`: PASS com 0 problemas. `Tests/check.ps1`: C++ rules OK.
- `Tests/journey_rules.py` está bloqueado porque falta `Gameplay/Modes/Home/ShadyportStorage.h`, trabalho de outra sessão.
