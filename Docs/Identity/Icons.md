# Ícones internos do Shadyport · Bruma

**Família aprovada para a interface em Sal & Cobalto.** A mala, o Maré GT, o ferry, o farol e a bússola são a referência para os restantes ícones do jogo. Reutiliza estes SVG sempre que o mesmo motivo aparecer no [HUD Bruma](HUD.md), no mapa ou nos menus.

## Escolha do fundo

Os nomes das variantes indicam o fundo em que se leem melhor. Ambas usam os mesmos contornos.

- **Cobalto** é a variante por defeito. Usa Branco Sal (`#FFFFFF`) no traço e Ciano Sinal (`#4AD8E8`) nos pormenores de orientação. Sobre a carta ou sobre uma cena de luminosidade variável, coloca uma proteção escura por trás do glifo.
- **Sal** usa Cobalto Noite (`#0C1726`) sobre fundos claros. O pormenor de orientação escurece para `#2F8595`, uma mistura de 57% de Ciano Sinal com 43% de Cobalto Noite. A tinta mais escura mantém visíveis os pormenores pequenos sobre branco.

Consulta a [paleta oficial](Salt-Cobalt-Palette.md) para os restantes estados da interface.

## Originais editáveis e ordem do atlas

| Índice | Motivo | Cobalto · fundo escuro | Sal · fundo claro | Origem em píxeis |
| --- | --- | --- | --- | --- |
| 0 | Mala | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/bag.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/bag.svg) | 0, 0 |
| 1 | Maré GT | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/tide-gt.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/tide-gt.svg) | 128, 0 |
| 2 | Ferry | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/ferry.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/ferry.svg) | 256, 0 |
| 3 | Farol | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/lighthouse.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/lighthouse.svg) | 384, 0 |
| 4 | Bússola | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/compass.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/compass.svg) | 0, 128 |

O [atlas transparente](../../Assets/Interface/HUD/BrumaIcons.png) contém a variante Cobalto em RGBA com 512 × 256 px. As células de 128 × 128 px distribuem-se por quatro colunas e duas linhas. As três últimas ficam livres. Conserva a ordem dos índices e a margem transparente original ao atualizar um desenho.

## Desenhar um motivo novo

1. Confirma se já existe um motivo com o mesmo significado. Parte da silhueta reconhecível do objeto no jogo.
2. Usa uma prancheta quadrada de 96 unidades, correspondente à grelha de 24 px. O traço principal tem 6,2 unidades, cerca de 1,55 px a 24 px. Mantém as terminações e junções arredondadas e o interior aberto.
3. Reserva o ciano para um pormenor que ajude a identificar o objeto, como o losango da mala ou a onda do ferry. A silhueta deve continuar reconhecível sem cor.
4. Guarda as duas variantes nas pastas respetivas e compara-as a 16, 24 e 32 px sobre fundo escuro, fundo claro e carta. Se o motivo entrar no atlas, acrescenta-o ao gerador sem mudar os índices existentes.

## Gerar e importar no Unreal 5.9

Na raiz do Shadyport, executa `node Tools/hud_haze_icons.cjs`. O [gerador](../../Tools/hud_haze_icons.cjs) usa Node.js e `@resvg/resvg-js` 2.6.2, a mesma instalação do provador em `.artifacts/bruma-provador`. Numa máquina nova, instala-a com `npm install --prefix .artifacts/bruma-provador --no-save @resvg/resvg-js@2.6.2`. Os SVG canónicos são suficientes para repetir a geração.

Com o caminho do UnrealEditor-Cmd.exe em `$editorCmd`, executa o [importador](../../Tools/import_hud.py) em PowerShell.

```powershell
& $editorCmd (Resolve-Path Shadyport.uproject).Path -run=pythonscript "-script=$((Resolve-Path Tools/import_hud.py).Path)" -BrumaIcons -NullRHI -NoLiveCoding -unattended
```

A opção `-BrumaIcons` importa apenas `/Game/Shadyport/Art/Barro/HUD/BrumaIcons.BrumaIcons`. A textura usa o grupo UI, compressão de ícones, sRGB, sem mipmaps e com streaming desativado.

## Ícones de itens como fotografias das armas

> **17 de dezembro de 2026 · aprovado, por implementar.** O barro mate foi abandonado. Os ícones de inventário passam a ser **cartas de saque com renders 3D realistas**, no estilo da referência do jogador ([estudo das armas](../../output/armas-render-1217/preview/index.html), copiada em `referencia.png`). O texto abaixo regista apenas o que ainda está no jogo.
>
> - **Acabamento aprovado: «Desgaste».** Arestas gastas até ao metal ou à tinta clara, rugosidade irregular, verniz baço e lentes apagadas. Render em Cycles, de perfil e sobre fundo transparente, com key suave, rim light por trás e reflexo da cor da tira por baixo.
> - **Fundo por raridade.** A tira ou carta tem gradiente, vinheta e divisória inclinada, como na referência, mas a cor vem da raridade do item (`Rarity` 0–4): **Comum** cinzento-aço, **Pouco comum** verde, **Raro** vermelho, **Épico** roxo e **Lendário** dourado, com halo e moldura brilhante. O estudo mostra tudo em vermelho e tem de ser corrigido quando for implementado.
> - A contagem fica no canto inferior direito, em branco e negrito, com o ícone das balas.
> - **Ainda não entra no jogo.** As armas vão ser refeitas noutro tom antes de se gerarem os ícones finais. O gerador reutilizável é [build_icon_models.py](../../Assets/Equipment/Weapons/build_icon_models.py) (Blender 4.5, `--props desgaste`). Os restantes itens seguem a mesma regra quando forem refeitos.

No inventário de campo, os itens mostravam-se como as armas: o modelo 3D deitado, de perfil a três quartos, facetado, sem fundo, halo ou contorno. A **Seringa** (`ShadyportTrade::Seringa`) é a primeira peça refeita desta forma (17 de dezembro de 2026). Substitui a proposta 2D «Âmbar», que o jogador considerou diferente das armas.

- **Modelo:** [Assets/Equipment/Syringe/build_models.py](../../Assets/Equipment/Syringe/build_models.py) (Blender 4.5) gera `SM_Seringa.fbx`, `paleta.json` e o ícone [T_Field_20.png](../../Assets/Interface/Inventory/T_Field_20.png). A seringa fica deitada em X, com a agulha do lado do cano das armas. O lendário lê-se no dourado `DCA03A` das asas e anéis e no líquido âmbar `F7921E`.
- **Importar:** `SHADYPORT_EQUIPAMENTO=Seringa` com [Tools/import_equipment.py](../../Tools/import_equipment.py), corrido pelo UnrealEditor-Cmd com `-ExecutePythonScript`. Importa `/Game/Shadyport/Equipamento/Seringa/SM_Seringa` com os `MI_Equip_*` sobre `M_Clay` e o ícone `T_Field_20`.
- **Onde aparece:** o inventário, o hotbar e a carta de ação carregam `T_Field_20`. O Menu de Administrador e as lojas fotografam o `SM_Seringa` com `ShadyportStudio::Gear`, como o resto do equipamento.
- **Cocaína** (`ShadyportTrade::Cocaine`, 17 de dezembro de 2026) substitui o café no mesmo índice. O saquinho aprovado é o **Do bolso**: zip de 4 × 5 cm, arqueado e vincado, com fecho Cobalto `285990`. [Assets/Equipment/Cocaine/build_models.py](../../Assets/Equipment/Cocaine/build_models.py) gera `SM_Cocaine.fbx`, `SM_Cocaine.glb`, `paleta.json` e [T_Field_18.png](../../Assets/Interface/Inventory/T_Field_18.png). Importa-se com `SHADYPORT_EQUIPAMENTO=Cocaine`. O glifo Bruma [cocaina.svg](../../Assets/Interface/HUD/HazeIcons/Cobalt/cocaine.svg), em Cobalto e Sal, serve o HUD, a carta e os menus. O estudo das cinco propostas fica em `output/coca-item-1217/preview`.
- Ao refazer outro item, segue o mesmo enquadramento e verifica-o na célula, no hotbar e no Admin.
