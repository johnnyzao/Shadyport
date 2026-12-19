# Munições 2D · Handoff para integração (19/12/2026)

Conjunto de 5 ícones 2D de munições (Pistola, SMG, Rifle, Sniper e Shotgun) **aprovados pelo jogador** a 19/12/2026, prontos para importação no Unreal e ligação ao inventário de campo (`ShadyportFieldInventoryUI.cpp` / `import_field_icons.py`).

**Estado (19/12/2026):** Integrado no jogo. São os tipos 80 a 84 de `ShadyportFieldGrid` (`AmmoBase`), com as texturas `T_Ammo_<Nome>` (recorte, inventário) e `T_Ammo_<Nome>_Card` (cartão Sombra, Menu `K`), importadas por `Tools/import_ammo_pictures.py`. O teste é `Tests/field_inventory.py --ammo`. A recarga gasta estas munições e a loja da Zona de Testes vende-as. Ainda não aparecem no saque da Baía. Os limites por pilha são os do jogador (pistola 60, SMG 144, rifle 120, sniper 15, shotgun 24) e substituem os `stack_exemplo` de `municoes.json`. Ver [carregadores e pilhas](../../../../Docs/Estaleiro-FPS.md).

## Decisões aprovadas pelo jogador

1. **Composição única por stack:** cada tipo usa um único ícone de 2 cartuchos (1 de pé à direita + 1 deitado à esquerda mostrando a culatra e o fulminante). A quantidade do stack é desenhada em código por cima do cartão.
2. **Estilo visual:** mesma linguagem ilustrada/pintada das armas (`Assets/Equipamento/Armas/Icones2D/`), contorno escuro nítido, materiais realistas e distinção imediata entre os 5 calibres mesmo a 64 px:
   - **Pistola (`pistol`):** latão dourado clássico, corpo reto e robusto, ogiva redonda de cobre FMJ (`Ember`, `Anchor`).
   - **SMG (`smg`):** formato idêntico ao da Pistola (corpo reto, sem gargalo), mas em **aço niquelado prateado escovado**, fulminante de cobre, colar fino de cobre e ogiva preta gunmetal brilhante (`Riptide`, `Northwind`).
   - **Rifle (`rifle`):** latão com têmpera no ombro, gargalo intermédio, ogiva de cobre e ponta verde-azeitona M855 (`Dune`, `Breaker`).
   - **Sniper (`sniper`):** magnum longo em bronze-escuro com têmpera arco-íris, ogiva longa e ponta AP negra (`Crag`).
   - **Shotgun (`shotgun`):** cartucho 12 GA vermelho estriado com culatra alta de latão e fulminante de cobre (`Brine`, `Basalt`).
3. **Cartão de inventário:** cartão quadrado **neutro** na variação aprovada **`Sombra`** (sem raridades e sem contagem gravada no PNG). Também existem recortes PNG transparentes caso o HUD ou o inventário os desenhem sobre fundo próprio.

## Ficheiros entregues

| Pasta / Ficheiro | Conteúdo |
| --- | --- |
| `Assets/Equipamento/Municoes/Icones2D/cartoes/sombra/{pistol,smg,rifle,sniper,shotgun}_q{256,128,64}.png` | Cartões quadrados neutros estilo `Sombra` (sem número gravado) a 256, 128 e 64 px |
| `Assets/Equipamento/Municoes/Icones2D/recortes/{pistol,smg,rifle,sniper,shotgun}.png` | Recortes PNG transparentes em resolução original (desmisturados, sem orla escura) |
| `Assets/Equipamento/Municoes/Icones2D/recortes/quadrado/{pistol,smg,rifle,sniper,shotgun}_q{256,128,64}.png` | Recortes PNG transparentes quadrados normalizados a 256, 128 e 64 px |
| `Assets/Equipamento/Municoes/Icones2D/municoes.json` | Catálogo dos 5 calibres e associação às armas |
| `Assets/Equipamento/Municoes/Icones2D/gerar_cartoes.py` | Script reprodutível de recorte e geração dos cartões `Sombra` |
| `output/concepts/icon_ammo_{pistol,smg,rifle,sniper,shotgun}.jpg` | Conceitos originais 1024×1024 em fundo `#18181B` |
| `output/municoes-2d/index.html` | Preview web aprovada |

## Notas rápidas para a integração no Unreal

- Sugestão de destino de texturas importadas (alinhado com as armas em `/Game/Shadyport/Art/Barro/HUD/Inventario/Armas/T_Weapon_<Name>_<Rarity>`):
  - `/Game/Shadyport/Art/Barro/HUD/Inventario/Municoes/T_Ammo_Pistol` (de `cartoes/sombra/pistol_q256.png` ou `recortes/quadrado/pistol_q256.png`, consoante o slot desenhe ou não fundo próprio)
  - `T_Ammo_SMG`, `T_Ammo_Rifle`, `T_Ammo_Sniper`, `T_Ammo_Shotgun`
- Textos visíveis em código devem ficar em inglês (`Pistol Ammo`, `SMG Ammo`, `Rifle Ammo`, `Sniper Ammo`, `Shotgun Shells`) com tradução PT-PT em `Source/Shadyport/Core/ShadyportPortuguese.inl` + validação com `python Tests/idiomas.py`.
- Regra de itens do `AGENTS.md`: se forem registados como itens novos de inventário/drop, garantir visibilidade no Menu de Administrador (`K`, `ShadyportAdminMenu.cpp`).
