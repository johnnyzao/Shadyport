## Interface research

Apply [shadyport-ui](../../.agents/skills/shadyport-ui/SKILL.md) automatically for UI work. Check approved local decisions first. For every open UI question, consult both Game UI Database and OpenGame GUI under the [Studio lookup](Studio.md#referências-externas). This includes menus, inventory, HUD, maps, icons and transitions. Routine fixes and reuse of settled patterns need no external search.

## Interface dos menus

- Usa a entrada e o [menu Tambor](../../Docs/Identity/Menu.md) como referências visuais e sonoras. Os menus novos usam `ShadyportDrumMenu` e `ShadyportSfx::Menu`. As Definições ocupam uma página inteira, com Geral, Vídeo, Controlos, Áudio, Teclas e Mira.
- Mantém o título Shadyport sozinho. Até aprovação explícita da marca, não acrescentes grafismos ao título, slogans, subtítulos ou frases secundárias. Evita repetir a seleção em cartões ou etiquetas e nunca simules dados de estado. Conserva instruções necessárias, avisos e feedback das ações.

## Ícones internos · Bruma

- Usa por defeito os [ícones Bruma em Sal & Cobalto](../../Docs/Identity/Icons.md). Reutiliza os cinco desenhos aprovados para a mala, o veículo, o ferry, o farol e a bússola. A variante **Cobalto** é a principal para o HUD e o mapa. A variante **Sal** destina-se a fundos claros.
- Para novos ícones internos, segue a mesma linguagem de traço, cantos arredondados e acentos de orientação. Guarda os SVG na família `Assets/Interface/HUD/HazeIcons/` e verifica a leitura a 16, 24 e 32 px. No mapa mantém proteção escura por trás dos glifos claros.

## Ícones 2D de itens, armas e inventário

- **Regra obrigatória para qualquer item no jogo** (armas, granadas, munições, consumíveis, equipamento, saque e peças da loja): todos os ícones 2D colocados no inventário, barra rápida, loja ou Menu de Administrador (`K`) têm de seguir automaticamente a direção visual aprovada das armas ([`Assets/Equipment/Weapons/Icons2D/build_weapon_cards.py`](../../Assets/Equipment/Weapons/Icons2D/build_weapon_cards.py)) e das munições ([`Assets/Equipment/Ammo/Icons2D/HANDOFF.md`](../../Assets/Equipment/Ammo/Icons2D/HANDOFF.md)), sem o utilizador precisar de voltar a referir outras armas ou pedir o mesmo estilo.
- **Aspeto e recorte:** ilustração/pintura 2D semi-realista com contorno escuro nítido, materiais táteis com desgaste subtil e leitura imediata a 64 px (com símbolos/stencils táticos quando ajudem a distinguir o tipo de item, como nas granadas). Gerar o conceito 2D sobre fundo escuro sólido `#18181B` (sem sombra colada, texto de UI nem moldura) e recortar para PNG transparente sem orla escura pelo mesmo pipeline de `build_weapon_cards.py`. Quando o item também tiver malha 3D no Tripo, usar esse mesmo conceito 2D em **Image-to-3D** para o ícone e o modelo na mão coincidirem.
- **Fundos de cor e cartões (variante aprovada `Sombra`):**
  - **Itens com raridade** (armas e equivalentes): gerar os cartões na variante aprovada **`Sombra`** com a paleta e ordem oficiais (`Comum < Incomum < Rara < Épica < Covert < Lendária` — gradiente contido, sombra projetada e filete fino na base; a Lendária muda apenas a cor, sem halo nem moldura a brilhar).
  - **Itens sem raridade** (munições, granadas, consumíveis, equipamento): entregar o **recorte PNG transparente** (para slots onde o inventário ou a barra rápida desenham o fundo próprio) e o **cartão quadrado neutro `Sombra`** (para o Menu `K` e cartões de saque).
  - **Sem números no PNG:** nunca gravar quantidades, stacks ou munições na imagem; os números são desenhados em código por cima do ícone.
  - Nunca deixar ícones procedurais provisórios nem renders 3D crus que destoem da família ilustrada do inventário.

## Inventário de Administrador e nomes de pastas

- **Regra obrigatória de itens:** sempre que for criado um novo item, arma, utilitário, peça de equipamento/loja, veículo ou objeto jogável no Shadyport, tem de ficar automaticamente visível e gerável/equipável no **Menu de Administrador** dentro de **A minha base** (`K`, implementado em `Source/Shadyport/UI/ShadyportAdminMenu.cpp`). Regista o novo item na respetiva tabela canónica (`Shipyard::Designs`, `Caldeira`, `ShadyportTrade`, `ShadyportFleet::Catalog`) ou como asset sob `/Game/Shadyport/` — se introduzires uma nova família de itens que não passe por esses registos, liga-a também a `FShadyportAdminMenu::RefreshCatalog()` e `FShadyportAdminMenu::Execute()` no mesmo trabalho, sem o utilizador ter de pedir.
- **Nomes de pastas no código:** todas as pastas em `Source/Shadyport/` têm de usar nomes em inglês (ex.: `Equipment`, `Modes/Simulation`, `Modes/Gallery`, `Vehicles`, `Characters`). O projeto e os ficheiros mantêm o nome **Shadyport**.
- **Língua do jogo:** o inglês é a língua principal e o português de Portugal é a segunda. Escreve em inglês, no código, todos os textos que o jogador vê e acrescenta a tradução em `Source/Shadyport/Core/ShadyportPortuguese.inl` no mesmo trabalho. Desenha-os pelos auxiliares de texto existentes, que já traduzem com `ShadyportText::Show`, ou chama essa função num ponto de desenho novo. Nos letreiros do cenário usa `ShadyportText::Sign`. Mantém os identificadores internos. No fim corre `python Tests/languages.py`. Os nomes aprovados estão no [inventário](../../Docs/English-Inventory.md) e o título do jogo é **Shadyport**.

## HUD base

Segue [Órbita e Maré](../Identity/HUD.md) para todas as ações temporizadas e todos os pop-ups de confirmação. Reutiliza `ShadyportOrbit.h` no progresso e `ShadyportTide.h` nas confirmações. Preserva os dados, as teclas e a autoridade do servidor de cada ação.
