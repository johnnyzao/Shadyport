# Shadyport

## Git e entregas

- Trabalha sempre na `main`. Faz os commits autorizados diretamente na `main` e envia-os para `origin/main`. Não cries nem publiques branches paralelas.
- Todos os agentes e subagentes devem trabalhar sem stashes em todo o repositório. Não uses `git stash` nem operações que criem stashes automaticamente. Usa `--no-autostash` nas operações que o suportem. Preserva as alterações locais no diretório de trabalho e, se necessário, guarda uma cópia de segurança em `output/` antes de integrar alterações.
- Antes de enviar, atualiza as referências remotas e integra na `main` o trabalho entretanto publicado pelos colegas. Preserva as alterações locais e confirma no remoto que a `main` contém os commits entregues. Nunca forces a escrita na `main`.

O ponto de contacto do Shadyport é a conversa do líder no BitBuddies. Consulta a conversa e a documentação da área para recuperar decisões, entregas e dependências. Confirma o estado atual antes de retomar trabalho e dá precedência às instruções mais recentes do utilizador.

- O orquestrador recebe pedidos e responde a dúvidas, mudanças de prioridade e pedidos de estado durante a execução. Mantém a conversa disponível, delega trabalho independente em segundo plano e reúne os resultados aqui. Evita pedir ao utilizador que transporte mensagens entre agentes.
- Para tarefas pequenas, trabalha diretamente. Para tarefas independentes, escolhe especialistas por necessidade, normalmente um e no máximo dois em simultâneo. Define o objetivo, os ficheiros de cada um, os testes e a entrega. Os agentes devolvem resultados e riscos ao orquestrador e não delegam de novo.
- Confirma se outra execução já está a tratar do pedido. Um terminal aberto não comprova atividade e um estado interrompido pode estar desatualizado. Cruza a última mensagem, atividade recente e ficheiros. Evita retomar uma sessão em duplicado.
- Atribui cada ficheiro partilhado a um único responsável de cada vez. Coordena compilações, empacotamentos e medições de desempenho. Preserva os jogos que o utilizador tem abertos e o arquivo das cópias antigas.
- O orquestrador verifica o resultado conjunto, distingue o que está na raiz do que só existe numa cópia e atualiza o registo quando mudar uma decisão, entrega ou pendência relevante. Não marques uma funcionalidade como integrada apenas porque passou em testes isolados.

## Modo Bulk automático

- Antes de editar o jogo na raiz, corre `python Tools/Bulk.py editar "tarefa"`. Repete ao retomar, antes de novas alterações e pelo menos a cada 30 minutos de trabalho contínuo. Usa o ID da conversa Codex automaticamente. Fora do Codex define `SHADYPORT_SESSION` com um ID único estável. Na cópia isolada indica sempre `--root <pasta-da-cópia>`. Consultas, documentação e testes isolados não contam. Cada sessão é responsável pelo próprio registo. Se o comando falhar, resolve o motivo antes de escrever.
- Consulta `python Tools/Bulk.py estado` antes de integrar. Uma sessão trabalha normalmente. A partir de duas sessões em edição ou prontas na mesma raiz, agrupa as alterações. Aplica esta regra antes das instruções de compilação individual e atualização live abaixo. Nunca uses o número de terminais ou conversas abertas. Não lances agentes adicionais para coordenar.
- Em Bulk, se houver decisões visuais, sonoras ou de interação em aberto que possam ser avaliadas fora do motor, propõe primeiro uma preview isolada em `output/` e regista `preview "tarefa"` em vez de `editar`. Mantém a autorização prévia do Astra, as regras de previews e a aprovação antes de integrar. Previews isoladas não bloqueiam compilações. Para padrões comprovados, incluindo armas que seguem o pipeline aprovado, implementa diretamente. Preserva as aprovações específicas, incluindo som. Para trabalho que exija Unreal antes do lote, usa uma cópia reservada, respeitando o Content partilhado.
- Guarda apenas alterações coerentes na raiz. Corre os testes independentes e executa `python Tools/Bulk.py pronto` quando precisares de compilar, mesmo que tenhas começado sozinho. Se receberes **PENDENTE**, continua o trabalho independente e consulta o estado no próximo ponto de validação. Evita sondagens contínuas. Se receberes **COORDENADOR**, lança de imediato uma única compilação Development da fila habitual em segundo plano para todos. Se outra edição começar entretanto e a fila recusar, volta a consultar o estado. A última sessão a fechar a edição assume a coordenação. Não repitas pedidos individuais.
- Para Live Coding, o coordenador corre `python Tools/Bulk.py live` antes de disparar a compilação na janela correta e `sucesso` ou `falha` após confirmar o resultado. Nunca contornes a barreira com atalhos. Para a compilação normal do editor, o lançador usado (`Invoke-ShadyportEditor.ps1` ou `Compilar.ps1`) regista o resultado automaticamente. Usa `sair` ao cancelar sem alterações pendentes ou ao concluir sem necessidade de compilar. Cumpre também qualquer indicação de coordenação ao sair.
- Em `testar`, reutiliza o resultado conjunto e valida cada tarefa no Unreal, incluindo a atualização live aplicável. Regista `validado` só depois dos testes e depois `sair`. Em caso de falha, identifica o responsável, volta a `editar` para corrigir e reúne a ronda seguinte. Comunica o estado real de cada entrega. Um lote compilado ainda precisa dos testes individuais.
- Após 60 minutos sem renovação, uma edição expira. Antes de compilar verifica os ficheiros das sessões expiradas ou interrompidas e confirma que a raiz está coerente. Se necessário, recupera a sessão com `--sessao <id>` após confirmar que parou. Se o coordenador parar com todos prontos, uma sessão assume a compilação. Para uma reserva Live abandonada, confirma primeiro que terminou e regista o resultado com o ID original. Nunca descartes alterações alheias.

## Interface dos menus

- Usa a entrada e o [menu Tambor](Docs/Identidade/Menu.md) como referências visuais e sonoras. Os menus novos usam `ShadyportTambor` e `ShadyportSfx::Menu`. As Definições ocupam uma página inteira, com Geral, Vídeo, Controlos, Áudio, Teclas e Mira.
- Mantém o título Shadyport sozinho. Até aprovação explícita da marca, não acrescentes grafismos ao título, slogans, subtítulos ou frases secundárias. Evita repetir a seleção em cartões ou etiquetas e nunca simules dados de estado. Conserva instruções necessárias, avisos e feedback das ações.

## Pasta de testes

- Em todos os testes do Shadyport, incluindo os dos subagentes, guarda os ficheiros gerados em `output/` junto de `Shadyport.uproject`. Cria uma subpasta por execução para os scripts temporários, capturas, vídeos, logs, relatórios e previews de teste.
- Resolve o caminho a partir da raiz do Shadyport, mesmo que a conversa comece noutra pasta. Passa esse destino às ferramentas de teste e de captura. Nunca uses as pastas datadas de `Documentos\Codex` para estes ficheiros.
- No fim, limpa apenas os temporários da tua execução. Preserva os resultados pedidos e as previews em revisão. Os testes de regressão reutilizáveis continuam em `Tests/`.

## Previews e direção artística

- **O Astra 6.3 só é obrigatório no Codex.** As regras do Astra 6.3 (`gpt-6.3-astra`) nesta secção, incluindo a autorização prévia e a delegação, aplicam-se apenas quando o pedido é feito no Codex. No Claude Code e nas outras ferramentas, a sessão faz diretamente as previews, a direção artística e o som com a sua própria equipa de agentes, sem pedir autorização para o Astra. As restantes regras de previews, identidade e som continuam a valer em todas as ferramentas.
- No Codex, para previews e direção artística do Shadyport, usa o Astra 6.3 com esforço `low`. Ao delegar, escolhe um agente `default` com `model="gpt-6.3-astra"` e `reasoning_effort="low"`. O papel `architect` tem esforço fixo em `high` e fica reservado às revisões técnicas previstas nas regras gerais.

- **Previews só para PC.** Cria e valida as previews no Chrome de desktop, com rato e teclado. Dispensa layouts, modos, emulação e testes para telemóvel. Testa o som quando fizer parte da preview.
- Antes de gerar ou atualizar uma preview, ou de definir ou rever uma direção artística para o Shadyport, pede ao utilizador autorização explícita para avançar com o Astra 6.3 (`gpt-6.3-astra`). Aguarda a autorização antes de iniciar esse trabalho e usa obrigatoriamente esse modelo. Se a sessão usar outro modelo, delega o trabalho abrangido ao Astra 6.3 após a autorização. Se o modelo estiver indisponível, comunica o bloqueio e deixa o trabalho pendente.
- Usa obrigatoriamente o Astra 6.3 (`gpt-6.3-astra`) para criar ou rever sons do Shadyport. A regra inclui foley, geração, seleção de tomadas, edição e mistura para o jogo e para estudos de áudio. Se a sessão usar outro modelo, delega o trabalho sonoro ao Astra 6.3.
- **Sem movimento reduzido nas previews de browser:** nas previews web do Shadyport, nunca aplicar `prefers-reduced-motion` automaticamente nem arrancar com movimento reduzido ligado por defeito. Todas as animações, transições e efeitos atmosféricos devem correr completos para refletir a experiência real; se existir controlo `F1`, fica apenas como opção manual.
- **Explainers interativos (`interactive-explainer`):** quando forem geradas animações, estudos de *rigging*, IK, *blending*, *game feel* ou sistemas visuais 3D (iluminação, sombras, materiais, água, atmosfera, câmara), recomenda-se usar a skill `interactive-explainer` (em conjunto com `game-visual-direction` para vocabulário 3D) para criar guias visuais interativos com mini-demos, controlos ao vivo e modo `Debug` (ângulos articulares, vetores, limites e comparações). Guarda estes explainers numa subpasta dedicada em `output/`, valida em Chrome desktop com movimento completo e trata-os como apoio de estudo/comparação — não substituem a base do Estaleiro 07 nas previews de ações nem a validação final no Unreal.

## Identidade sonora obrigatória das armas

- Lê e aplica a [identidade sonora das armas](Docs/Identidade/Som-Armas.md) antes de criar, rever ou integrar qualquer som de arma no Shadyport. Usa as referências aprovadas dessa identidade como padrão obrigatório de timbre, dinâmica e sincronização. Nas recargas, usa o Direto 06 como referência principal e consulta o arquivo da seleção completa para comparar propostas.
- Importa as tomadas aprovadas a partir dos WAV da identidade e verifica a correspondência amostra a amostra antes de os integrar no jogo.

## Ícones internos · Bruma

- Usa por defeito os [ícones Bruma em Sal & Cobalto](Docs/Identidade/Icones.md). Reutiliza os cinco desenhos aprovados para a mala, o Maré GT, o ferry, o farol e a bússola. A variante **Cobalto** é a principal para o HUD e o mapa. A variante **Sal** destina-se a fundos claros.
- Para novos ícones internos, segue a mesma linguagem de traço, cantos arredondados e acentos de orientação. Guarda os SVG na família `Assets/Interface/HUD/BrumaIcons/` e verifica a leitura a 16, 24 e 32 px. No mapa mantém proteção escura por trás dos glifos claros.

## Ícones 2D de itens, armas e inventário

- **Regra obrigatória para qualquer item no jogo** (armas, granadas, munições, consumíveis, equipamento, saque e peças da loja): todos os ícones 2D colocados no inventário, barra rápida, loja ou Menu de Administrador (`K`) têm de seguir automaticamente a direção visual aprovada das armas ([`Assets/Equipamento/Armas/Icones2D/gerar_cartoes.py`](Assets/Equipamento/Armas/Icones2D/gerar_cartoes.py)) e das munições ([`Assets/Equipamento/Municoes/Icones2D/HANDOFF.md`](Assets/Equipamento/Municoes/Icones2D/HANDOFF.md)), sem o utilizador precisar de voltar a referir outras armas ou pedir o mesmo estilo.
- **Aspeto e recorte:** ilustração/pintura 2D semi-realista com contorno escuro nítido, materiais táteis com desgaste subtil e leitura imediata a 64 px (com símbolos/stencils táticos quando ajudem a distinguir o tipo de item, como nas granadas). Gerar o conceito 2D sobre fundo escuro sólido `#18181B` (sem sombra colada, texto de UI nem moldura) e recortar para PNG transparente sem orla escura pelo mesmo pipeline de `gerar_cartoes.py`. Quando o item também tiver malha 3D no Tripo, usar esse mesmo conceito 2D em **Image-to-3D** para o ícone e o modelo na mão coincidirem.
- **Fundos de cor e cartões (variante aprovada `Sombra`):**
  - **Itens com raridade** (armas e equivalentes): gerar os cartões na variante aprovada **`Sombra`** com a paleta e ordem oficiais (`Comum < Incomum < Rara < Épica < Covert < Lendária` — gradiente contido, sombra projetada e filete fino na base; a Lendária muda apenas a cor, sem halo nem moldura a brilhar).
  - **Itens sem raridade** (munições, granadas, consumíveis, equipamento): entregar o **recorte PNG transparente** (para slots onde o inventário ou a barra rápida desenham o fundo próprio) e o **cartão quadrado neutro `Sombra`** (para o Menu `K` e cartões de saque).
  - **Sem números no PNG:** nunca gravar quantidades, stacks ou munições na imagem; os números são desenhados em código por cima do ícone.
  - Nunca deixar ícones procedurais provisórios nem renders 3D crus que destoem da família ilustrada do inventário.

## Previews com ações

Segue a [regra partilhada de previews com ações](../AGENTS.md#previews-com-ações) e usa a [preview aprovada do Estaleiro 07](../.runtime/previews/fuga-estaleiro/index.html#norte) como base, com um painel de ações para as experimentar no browser. Mantém o visor, a coleção, o painel de ações sincronizadas e os controlos de audição e comparação. Apresenta cinco propostas distintas nas próximas comparações. Para som, oferece Direto, Cinema e três alternativas novas, com a versão anterior à parte. Os contactos iniciais são Ar, Personagem, Parede, Metal, Madeira e Vidro. No manequim do Estaleiro 07, distingue também Cabeça, Corpo e Proteção. Permite isolar o impacto. Nas comparações de impactos do Shadyport, inclui também Pedra, Desconhecido, Chapa, Janela, Pneu e Farol no painel e nos testes. Distingue a janela do veículo do vidro do cenário. Ao acrescentar objetos ou superfícies, atualiza os contactos aplicáveis na preview, nos testes e nos dois ficheiros `AGENTS.md`.

## Direção do jogo · 12 de dezembro de 2026

A [base e a Baía](Docs/BaiaAberta.md) são a referência do modo principal. A base é privada e fica fora dos servidores. A cidade tem três perfis jogáveis com objetivos próprios, ladrão, polícia e civil com trabalho e denúncias. O saque vende-se na faixa marcada do cais de carga ou no balcão lateral. Uma ponte no mapa não é uma saída de extração. Preserva as atividades dos outros jogadores quando alguém entra, sai ou extrai. Os testes de jogo da suite decorrem na Zona de Testes do Pátio da Foz, incluindo as sessões com vários clientes. Os únicos destinos jogáveis são a base privada, a Bahia, o Vestuário e o Pátio da Foz. Abre o menu com `Tools/Shadyport.ps1 Live -Menu` ou o atalho **Play Shadyport**. Usa `Tools/Shadyport.ps1 Live -Base` para entrar diretamente na base.

## Identidade obrigatória da câmara

- Preserva a [regra aprovada da câmara](Docs/Identidade/Camera.md) em todas as funcionalidades novas. O Shadyport joga-se só em **terceira pessoa**. A primeira pessoa foi retirada a 18 de dezembro de 2026 e as decisões estão arquivadas em [Futuro · Primeira pessoa](Docs/Futuro/PrimeiraPessoa/README.md). Não a reintroduzas sem pedido explícito do jogador.
- Ao apontar com o botão direito, a câmara aproxima-se sobre o ombro. O botão esquerdo, sozinho, dispara com a vista e o campo de visão atuais. Preserva **Segurar** como modo de mira predefinido e **Alternar** como opção. Em **Ombro**, **Direito** é a predefinição e **Direito** ou **Esquerdo** fixam o lado, sem troca automática junto a paredes. **N**, reatribuível em **Teclas**, troca de ombro durante a partida. O campo de visão é fixo em 94° para todos (85° a apontar), sem opção nas Definições nem tecla.
- Os veículos usam a vista exterior para todos os lugares e devolvem a vista sobre o ombro ao sair. Ao alterar a câmara, mira, controlos, HUD de mira, veículos ou Definições, verifica a parte afetada destes comportamentos no Unreal.

## Identidade da mira

- Preserva a [mira original](Docs/Identidade/Mira.md) como predefinição: a bolinha, também ao apontar sobre o ombro. O jogador pode trocá-la em **Definições → Mira**. Ao alterar o HUD, a câmara ou as armas, não mudes a predefinição nem a escolha guardada, e mantém válidos os códigos `FUGA…` já partilhados.

## Anatomia obrigatória das animações

- Nenhuma pose, chave ou fotograma intermédio pode ultrapassar a amplitude articular humana. Medem-se os ângulos a partir da pose de referência:

  | Articulação | Amplitude |
  | --- | --- |
  | Anca | flexão de -20° a 120°, abdução de -25° a 45°, rotação de ±40° |
  | Joelho | 0° a 150° |
  | Tornozelo | flexão de -20° a 50°, inclinação lateral de ±20° |
  | Ombro | extensão até 60°. A clavícula acompanha a elevação e a protração do braço (ritmo escapuloumeral) |
  | Cotovelo | 0° a 145° |
  | Punho | flexão de -70° a 75°, desvio de ±25°, prono-supinação de ±95° |
  | Pescoço | inclinação de -60° a 50°, rotação de ±75°, inclinação lateral de ±40° |
  | Coluna | inclinação de -35° a 70°, rotação de ±40°, inclinação lateral de ±35° |

- A torção do braço e da coxa reparte-se pelos ossos de torção. O antebraço e a canela nunca rodam sobre si próprios para lá do limite. Os pés e os dedos dos pés não torcem para compensar a perna.
- Nenhuma parte do corpo entra noutra parte do mesmo corpo, noutra personagem ou no chão. Valida as colisões na malha visível, com as proporções desse corpo e não só com as do esqueleto condutor, incluindo as mãos, os dedos, os pés e as pegas entre duas personagens. A tolerância é de 1,2 cm, que corresponde ao contacto de pele.
- Num contacto entre duas personagens, só uma persegue a outra. A outra mantém um alvo próprio, para os membros não se puxarem em círculo.
- Verifica todas as ações, fotograma a fotograma, antes de mostrar uma preview ou de integrar no Unreal. A referência é o verificador do estudo de knockdown (`anatomia.js` em `output/knock-anim-1217/preview/`, também no `Caido-Estudo01.zip`). Para explorar ou demonstrar amplitudes articulares, *blending*, IK ou transições de forma interativa antes da integração, recomenda-se usar a skill `interactive-explainer` com overlays de limites em modo `Debug`.

### Validação de animações novas ou alteradas

- Aplica esta regra a todas as animações. Usa o **GASPALS** como referência técnica para combinar gestos com locomoção sobre o mocap GASP. Separa as camadas por região do corpo, preserva a passada e resolve as pegas e contactos na pose final. Usa o [porte A/B](Docs/Identidade/Gesto11.md) como referência de teste. A variante B continua em avaliação e não é a predefinição.
- No Pátio da Foz, compara com a versão aprovada nas mesmas condições. Verifica a malha visível fotograma a fotograma, incluindo entradas, saídas e misturas. Usa `Tests/amplitudes.py` e `Tests/pele.py` quando compatíveis e mede as articulações e contactos em falta com um teste específico. Mantém o limite de 1,2 cm. Confirma que cada modelo previsto aparece na captura e que as mãos mantêm as pegas.
- Para cada ação, cobre os dois ombros e os estados aplicáveis, incluindo repouso, movimento, sprint e mira. Testa as armas, acessórios, mochilas, utilitários e corpos compatíveis. Regista as combinações verificadas, as ausências e as falhas.
- Nas ações de rede, confirma no Pátio com dois clientes que o jogador e o observador veem a animação e as transições corretas. Mede FPS e tempos de fotograma A/B com renderização ativa, após aquecimento, na mesma máquina, resolução, percurso e carga. Regista as condições, repetições e variação. Não declares uma aprovação global a partir de uma amostra ou de um teste só a solo.

## Inventário de Administrador e nomes de pastas

- **Regra obrigatória de itens:** sempre que for criado um novo item, arma, utilitário, peça de equipamento/loja, veículo ou objeto jogável no Shadyport, tem de ficar automaticamente visível e gerável/equipável no **Menu de Administrador** dentro de **A minha base** (`K`, implementado em `Source/Shadyport/UI/ShadyportAdminMenu.cpp`). Regista o novo item na respetiva tabela canónica (`Estaleiro::Designs`, `Caldeira`, `ShadyportTrade`, `ShadyportFleet::Catalog`) ou como asset sob `/Game/Shadyport/` — se introduzires uma nova família de itens que não passe por esses registos, liga-a também a `FShadyportAdminMenu::RefreshCatalog()` e `FShadyportAdminMenu::Execute()` no mesmo trabalho, sem o utilizador ter de pedir.
- **Nomes de pastas no código:** todas as pastas em `Source/Shadyport/` têm de usar nomes em inglês (ex.: `Equipment`, `Modes/Simulation`, `Modes/Gallery`, `Vehicles`, `Characters`). O projeto e os ficheiros mantêm o nome **Shadyport**.
- **Língua do jogo:** o inglês é a língua principal e o português de Portugal é a segunda. Escreve em inglês, no código, todos os textos que o jogador vê e acrescenta a tradução em `Source/Shadyport/Core/ShadyportPortuguese.inl` no mesmo trabalho. Desenha-os pelos auxiliares de texto existentes, que já traduzem com `ShadyportText::Show`, ou chama essa função num ponto de desenho novo. Nos letreiros do cenário usa `ShadyportText::Sign`. Mantém os identificadores internos. No fim corre `python Tests/idiomas.py`. Os nomes aprovados estão no [inventário](Docs/Inventario-Ingles.md) e o título do jogo é **Shadyport**.

## Desenvolvimento e entrega

- Todos os agentes usam a mesma fila de compilação de ShadyportEditor, incluindo para DLL com sufixo e cópias de teste. Não uses `-NoMutex` nem chames o UnrealBuildTool diretamente. O lançador acrescenta `-WaitMutex`, verifica as dependências dos objetos ligados e repete uma vez se os fontes mudarem durante a compilação. Se a validação falhar, deixa terminar as edições e volta a compilar pela fila. Nunca apagues o marcador `Intermediate/ShadyportEditor.pending` para conseguir abrir o jogo. Ao preparar uma cópia isolada, leva os quatro scripts `Bulk.py`, `Invoke-ShadyportEditor.ps1`, `Wait-ShadyportModule.ps1` e `Test-ShadyportObjects.ps1` de `Tools/`.

- Em Python, lança o jogo com `from shadyport_editor import launch_game` a partir de `Tests/`. Usa `launch_game(argumentos, cwd=ROOT, ...)` em vez de `subprocess.Popen`, incluindo para cada cliente de rede. O processo devolvido já confirmou a DLL em memória. Os testes de pacote usam Shadyport.exe.

- Nos testes em Development, incluindo scripts temporários da Bica e do Pátio, lança cada processo com `$p = & .\Tools\Invoke-ShadyportEditor.ps1 -FilePath $editor -ArgumentList $opts` na raiz. Devolve o processo após confirmar a DLL em memória. Compila com `Tools/Shadyport.ps1 Build` ou, para argumentos próprios, `& .\Tools\Invoke-ShadyportEditor.ps1 -Build -FilePath $build -ArgumentList $buildArgs`. O arranque e a compilação partilham o mesmo bloqueio. Não invoques diretamente UnrealEditor, UnrealEditor-Cmd ou Build.bat nos testes do jogo.

- Segue a [organização do projeto](Docs/Organizacao-FUGA.md). Guarda os originais em `Assets/` por família e o código em `Source/Shadyport/` por responsabilidade. Mantém só `Play Shadyport` na raiz. Os atalhos técnicos são opcionais e pertencem a `Tools/Atalhos/`.

- Abre sempre o jogo para o utilizador em **Development**, incluindo pelo **Play Shadyport** e em todas as sessões que iniciares manualmente. Usa `Tools/Shadyport.ps1 Live` com o destino pedido e confirma Development no título da janela. Nunca uses DebugGame como alternativa, mesmo que a DLL esteja bloqueada ou desatualizada.
- A revisão habitual é no Unreal. Em desenvolvimento usa a sessão nativa do projeto. Usa por defeito UnrealEditor em modo de jogo com Live Coding. Abre o Vestuário com `Tools/Shadyport.ps1 Live -Wardrobe` ou o Pátio da Foz com `Live -Patio`. O jogo usa apenas três mapas: `Menu` (menu, base e Vestuário), `Baia` e `Patio` (Zona de testes). O antigo Treino (campo de tiro e pista), o Mostruário e o nível de inspeção da Foz foram retirados a 14 de dezembro de 2026. Abre a interface completa do editor apenas a pedido. As janelas em modo de jogo usam UnrealEditor.exe com Live Coding. Para comparar com a entrega, abre o menu com `Live -Menu`.
- Para cada alteração escolhe a atualização mínima compatível. Usa o perfil do atelier para os parâmetros suportados, Live Coding para C++ compatível e reinicia apenas a sessão necessária para alterações estruturais. Verifica no motor o resultado e diz qual a janela atualizada. Preserva as sessões do utilizador. Não abras o browser por rotina para mostrar o jogo. Reserva capturas web para pedidos explícitos ou para consulta remota. Um jogo aberto nunca trava uma compilação: se uma sessão do utilizador bloquear a DLL, compila com Live Coding nessa janela (`LiveCoding.Compile` ou Ctrl+Alt+F11) sem parar nem perguntar, e diz qual janela foi atualizada. Só quando a alteração for estrutural e o Live Coding não a aceitar avisa o utilizador de que é preciso reiniciar essa sessão.
- **Compilações em paralelo:** compila sempre com `Tools/Compilar.ps1` (ou `Tools/Shadyport.ps1 Build`, que o usa). Numa cópia isolada indica `-Project <cópia>/Shadyport.uproject`. Nunca chames `Build.bat` nem o UnrealBuildTool diretamente, porque põem todas as sessões numa só fila da máquina. As regras da fila são estas:
  - Cópias diferentes compilam ao mesmo tempo, até duas, enquanto houver memória. As restantes esperam por vaga.
  - Na mesma cópia, nunca pares a compilação de outra sessão. Em Bulk só o coordenador pede a compilação. A fila junta os pedidos compatíveis que chegaram durante a compilação anterior.
  - Corre o comando em segundo plano e continua o trabalho que não dependa dele. Não mates processos `dotnet`, `cl` ou `cmd` de outras sessões para passar à frente. Se a compilação conjunta falhar num ficheiro de outra sessão, avisa essa sessão e não desfaças o trabalho dela.
  - Se alterares a fila, corre `Tests/Compilar.ps1`, que a verifica sem compilar o jogo.
- **Limite de Unreals de teste:** no máximo **quatro** instâncias de teste abertas em toda a máquina, somando todas as sessões. Lança qualquer teste que abra o Unreal com `python Tools/Testar.py -n <instâncias> -- <teste> <argumentos>`, em que `-n` é o máximo de Unreals que esse teste tem abertos ao mesmo tempo. Se não houver lugar, o teste fica em fila por ordem de chegada. Corre-o em segundo plano e não mates os testes de outras sessões para passar à frente. As janelas em que o utilizador joga não contam nem entram na fila.
- **Três cópias fixas:** quando precisares de isolar código, usa `output/copias/1` a `3` em vez de criar uma cópia nova. Reserva com `python Tools/Copia.py reservar "<tarefa>"`, traz o código atual da raiz com `atualizar <n>` e devolve com `libertar <n>` assim que acabares. `estado` mostra quem as tem. Se estiverem todas ocupadas, trabalha na raiz ou espera por uma. Não cries uma quarta.
  - Atualizar substitui o código da cópia pelo da raiz. As versões substituídas ficam em `output/copias/arquivo/`. Uma reserva parada há 12 horas pode ser retomada por outra sessão.
  - `Content` é uma ligação à pasta da raiz. O que gravares lá altera o projeto principal. Nunca apagues uma cópia de forma recursiva.
- **`Build.bat` bloqueado:** no Claude Code, `.claude/hooks/compilar.py` recusa as chamadas diretas ao `Build.bat` e ao UnrealBuildTool. Não contornes o bloqueio. No Codex e nas outras ferramentas, a proibição é a mesma, mesmo sem bloqueio automático. Se alterares o bloqueio, `Tools/Testar.py` ou `Tools/Copia.py`, corre `python Tests/filas.py`.
- Não empacotes por cada ajuste. O pacote Windows fica para entregas conjuntas, distribuição ou testes que precisem dele.
- **Arranque leve, plugins e VRAM de testes:** mantém `AllToolsets` e os plugins de motor não usados (mobile, XR, DCC/store, insights, sequenciador, PCG, cloth, etc.) desativados em `Shadyport.uproject` para evitar voltar aos 316 plugins por defeito. Para controlo vivo/MCP de agentes, usa o `-ModelContextProtocolPort` nativo do UE 5.9 (já ligado em `Tools/Shadyport.ps1 Live`, `Tests/Walkthrough.ps1` e `Tests/Gallery.ps1`) com o conjunto magro de toolsets (`SceneCaptureToolset`, `FileSystemToolset`, `LiveCodingToolset`, `CheatsToolset`, `PerfToolset`) — só ativa outro plugin no `.uproject` se uma funcionalidade concreta precisar dele. Em testes offscreen GPU (`Tests/Walkthrough.ps1 -Render`, `Tests/Gallery.ps1`, `Tests/teams.py`), mantém `-ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384` (e usa `Tools/Shadyport.ps1 ... -LowMem` em sessões paralelas ou leves quando quiseres poupar VRAM); em scripts Python/batch sem GPU, usa sempre `UnrealEditor-Cmd.exe -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics`. Nunca limites FPS em background globalmente no `Live`/`Pair` para não quebrar testes multijogador lado a lado.

- Trabalha na raiz de Shadyport. Usa os relatórios e a documentação das áreas integradas no projeto.
- Segue a [paleta oficial Sal & Cobalto](Docs/Identidade/Paleta-Sal-Cobalto.md) e, para o HUD, a [referência aprovada 05 · Bruma](Docs/Identidade/HUD.md). Testa alterações em desenvolvimento com `Tools/Shadyport.ps1 Play -FromSource` ou o modo relevante.
- Coordena um único empacotamento com `Tools/Shadyport.ps1 Package` em `Builds/Shadyport/Windows` por entrega conjunta. Valida o pacote comum com `Tools/Shadyport.ps1 Test -Suite All` e regista os resultados e limites na conversa de entrega.

## Lançar versão alpha tester

Quando o utilizador pedir «Lançar versão alpha tester», ou algo equivalente, segue os passos de [Lançar uma versão](Docs/Instalador.md#lançar-uma-versão). Entrega o jogo aos testers pelo instalador, com a mensagem no Discord.

- Lança a Alpha Tester sempre em **Development**. Mesmo com `-SkipPackage`, exige a confirmação do Unreal no teste do pacote e a correspondência SHA-256 do executável no ZIP.
- Lança só por ordem explícita do utilizador, quando houver razão para os testers atualizarem e o jogo estiver estável. Um commit, um ajuste ou um pacote de teste não são motivo para lançar. Cada versão obriga todos a descarregar o jogo inteiro e a ter o mesmo número.
- Parte da `main` sincronizada com `origin/main` e sem alterações por commitar em `Source/`, `Content/` ou `Config/`. Se houver trabalho de outra sessão, pára e diz de quem é ou que ficheiros são. Não o commites, guardes nem desfaças para poderes lançar.
- Prepara e testa primeiro, sem publicar. Se um teste falhar, não lances: explica a falha e o que falta para ficar estável.
- Antes de publicar, mostra a versão, as notas, os testes e os limites, com o texto do Discord, e pede um único sim. Esse sim cobre o commit da versão, a publicação no GitHub e a mensagem.
- Nunca substituas uma versão publicada. Corrige e lança o número seguinte.

## Ficheiros GLB e Blender

- Podes usar qualquer MCP do Blender para criar, alterar ou exportar ficheiros `.glb` ou `.blend`, incluindo o [MCP do Blender Lab](https://www.blender.org/lab/mcp-server/) e o [blender-mcp](https://github.com/ahujasid/blender-mcp) da comunidade. Também podes usar outros MCP e ferramentas. As [instruções de ligação](Docs/Organizacao-FUGA.md#blender-mcp) ajudam a trabalhar sem abrir a interface.

## Pipeline de assets 2D e 3D

- **Polimento obrigatório antes da primeira entrega de qualquer asset do Tripo.** Lê e aplica o [procedimento de polimento do Tripo](Docs/Polimento-Tripo.md) antes de reduzir a malha. Vale também para modelos fornecidos pelo jogador, itens, armas, roupa, personagens, edifícios e objetos do mapa. Usa o acabamento final do Lambo como referência técnica. Identifica as peças fixas e móveis, recorta as faces pelos limites reais dos materiais, separa as superfícies que precisam de edição independente e testa o objeto montado no Unreal, de perto, à distância e em uso. Se aparecer uma mistura de cor, uma fresta ou uma deformação, corrige a origem e repete a inspeção em todas as peças equivalentes antes de entregar. Regista no README do asset o que ficou separado, os testes e as limitações. O jogador não deve ter de descobrir os defeitos zona a zona.
- **Regra base (*Image-to-3D*):** para armas, veículos, personagens, roupa e props detalhados, não usar *Text-to-3D* isolado nem tentar modelar geometria complexa do zero apenas por código Python no Blender (reservar código no Blender para blockouts, formas simples e acabamento). Seguir sempre a cadeia **Conceito 2D limpo → Tripo 3D → Blender → Unreal Engine 5.9**.
- **1. Conceito 2D (Nano Banana / gerador 2D):** gerar uma vista ortográfica limpa (perfil lateral para armas e props; frente, lado e costas para veículos e personagens), em fundo liso neutro, com iluminação difusa uniforme e sem sombras coladas, texto ou UI. Para ícones 2D de inventário, usar estilo ilustrado semi-realista com contorno escuro nítido, leitura forte a tamanho pequeno e fundo escuro sólido (`#18181B`) para recorte em `.png` transparente.
- **2. Malha 3D (Tripo Studio / Tripo MCP) — rota HD com Nanite (referência das armas `Breaker`/M4 e `Ember`/USP-S):** gerar em **Image-to-3D (HD + PBR)** a partir do conceito 2D aprovado e descarregar logo o `.glb` original para `Assets/` (o histórico no Tripo Pro expira em 7 dias).
  - **Armas, granadas, ferramentas e itens equipáveis estáticos (Nanite):** seguir a rota aprovada nas sessões das 9 armas (`Assets/Equipamento/Armas/{Breaker,Ember,Crag,Dune,Riptide,Northwind,Brine,Basalt,Anchor}/HANDOFF.md`): usar a **malha HD original do Tripo** (descodificar `EXT_meshopt_compression` com `@gltf-transform/cli`), limpar no Blender (escala real, orientação, pivô na palma, remapeamento de roughness/metallic e separação apenas das peças que o jogo move, com tampas nos cortes) e importar no Unreal com **Nanite ativado** e texturas 2K (`BaseColor`, `Normal` DirectX e `RM`/`ORM`).
  - **Veículos, personagens *skinned* e malhas sem Nanite:** aplicar **Retopologia / Smart Mesh** e LODs obrigatórios no Unreal, dentro dos orçamentos em LOD0: veículos **35k – 75k** triângulos; personagens completos (corpo + roupa modular) **35k – 65k** triângulos com Normal/AO *baked*.
- **3. Acabamento no Blender, pegas e animações das mãos:** guardar o `.blend` editável e o `HANDOFF.md` em `Assets/` (como em `Assets/Equipamento/Armas/Ember/` e `Breaker/`). Acertar escala real, orientação frontal para o Unreal, pivô na mão (`HandGrip_R` / `BodyGrip`), separação de peças móveis e materiais PBR sem brilho plástico. No Unreal, ajustar e validar sempre o **encaixe real na mão e dedos** (sem interpenetração acima de 1,2 cm no corpo de rua) e as **animações do item** (equipar, segurar, apontar/preparar, disparar/arremessar, recarregar e guardar), seguindo a anatomia obrigatória e os ensaios de pegas das armas.
- **3b. Som das armas (ElevenLabs):** depois do acabamento no Blender, gerar com o gerador de efeitos sonoros do ElevenLabs (MCP `elevenlabs`) as tomadas de cada gesto da arma: disparo, disparo a vazio, saque, recarga (saída e encaixe do carregador, ferrolho) e, quando existir, troca de modo. Aplicar a [identidade sonora das armas](Docs/Identidade/Som-Armas.md): ouvir antes o gesto equivalente do Direto 06, pedir tomadas curtas e próximas, com ataque claro e cauda que se apaga antes do gesto seguinte, sem atrito contínuo nem tinidos. Gerar poucas tomadas por gesto (os créditos são do jogador) e nunca repetir uma geração para tentar de novo. Converter para WAV PCM 16 bits, mono, 48 kHz, guardar os originais com o prompt e os créditos em `Assets/Equipamento/Armas/<Arma>/Audio/` e sincronizar os contactos com os fotogramas da animação. Comparar as propostas na preview com ações (Direto, Cinema e três alternativas, igualação de volume) e só integrar no jogo depois da aprovação do jogador.
- **4. Importação, registo e validação no Unreal Engine 5.9:** importar em `Content/Shadyport/`, configurar colisão simples (*box/capsule/convex*), LODs e materiais à luz real da Baía. Registar o asset na tabela canónica respetiva para ficar visível no **Menu de Administrador (`K`)**, com texto em inglês no código e tradução PT-PT em `Source/Shadyport/Core/ShadyportPortuguese.inl`. Validar ao vivo com `.\Tools\Shadyport.ps1 Live -Patio` (ou `-Wardrobe`).
- **5. Animações 3D (mocap primeiro, Clay Graph para acabamento):** não animar locomoção, combate, saltos, quedas ou ações complexas de corpo inteiro do zero por keyframes via MCP. Seguir esta prioridade:
  - **Locomoção, armas, combate, saltos e aterragens:** usar animações mocap gratuitas da Epic (**Lyra Starter Game** e **Game Animation Sample / GASP** no Fab — já compatíveis com a convenção Manny/Quinn `thigh_l`/`calf_l`/`foot_l` do esqueleto do Shadyport) ou **Mixamo**, integradas com o **IK Retargeter** nativo do UE 5.9.
  - **GASP é a regra para o corpo inteiro (aprovado a 18 de dezembro de 2026):** o [salto GASP](Docs/Identidade/Gesto11.md#salto-gasp-aprovado-a-18-de-dezembro-de-2026) é a referência de qualidade das animações do Shadyport. Para locomoção, saltos, quedas, aterragens, escaladas, *vaults* e reações de corpo inteiro, parte primeiro do mocap do **Game Animation Sample** (projeto em `E:\EpicGames\Samples\GameAnimationSample`). Usa Lyra ou Mixamo só quando o GASP não tiver a ação. Segue o caminho do salto: exporta as tomadas com `Tools/Atelier/SaltoGASPExport.py`, adapta-as ao SK_Ladrao com um bake ao estilo de `Tools/Atelier/BakeSaltoGASP.py` (limites articulares, pés sem atravessar o chão, tempos próprios por fase) e liga-as como alternativa A/B à versão atual, alternável sem consola como em `Tools/Atelier/Salto.ps1`. O jogador aprova antes de passar a predefinição. Conserva a licença do Fab e regista a origem de cada tomada.
  - **Ações custom do Shadyport** (gestos, roubar, abrir bagageira/mala, reparações, interações): preferir *Video-to-Mocap* (**Rokoko Video**, **DeepMotion**, **Plask**) ou **Cascadeur** (*AutoPhysics*) exportados em `.fbx`.
  - **Clay Graph MCP / Blender:** reservar para poses curtas (1–2 s), ajuste fino de mãos/dedos/cotovelos em props e limpeza de clips vindos de mocap — começando sempre por *blocking* de 3–4 poses-chave e cumprindo a tabela de amplitudes anatómicas deste `AGENTS.md`.
- **6. Vídeo, trailers, teasers e cinemáticas (Google Flow vs. Unreal em tempo real):**
  - **Trailers, teasers, vídeos promocionais, intros pré-renderizadas da Baía e referências de *mood*/câmara:** usar **Google Flow** (Veo / Gemini Omni Flash / Nano Banana — preferindo *Image-to-Video* a partir de capturas reais do jogo para manter coerência visual).
  - **Cinemáticas *in-game* com a personagem do jogador** (ex.: entrada na criação de personagem / Vestuário com a placa, transições diretas para jogabilidade): manter sempre em **3D em tempo real no Unreal Engine 5.9**, nunca substituir por vídeo pré-renderizado de IA.

## Estúdio Shadyport

O jogador dirige a visão criativa e aprova os estudos que mudam a identidade do jogo. A produção executiva cabe ao orquestrador, que mantém esta conversa disponível, decide a ordem de integração e responde pelo resultado jogável. O jogador pode mudar prioridades a qualquer momento. Não o obrigar a gerir departamentos nem a repetir decisões.

### Como arrancar um trabalho

1. Consultar a conversa do Shadyport e a documentação da área para confirmar a versão entregue, as decisões e as pendências. Distinguir um pedido de estudo de um pedido de implementação.
2. Produção descreve a experiência que o jogador deve conseguir ter, o responsável principal, as dependências, os ficheiros, o teste de aceitação e os limites. Escolher a menor fatia que se possa experimentar no Unreal.
3. Ativar apenas os especialistas necessários. Em regra um, no máximo dois em simultâneo. Trabalhos pequenos e dependentes ficam com o orquestrador. As responsabilidades são estáveis, os agentes são temporários e não subdelegam. Um único responsável pode acumular áreas.
4. Num pedido transversal, combinar primeiro as interfaces entre departamentos. Por exemplo, Veículos define o estado da saída em movimento, Animação trata da transição e QA verifica em solo e em rede que o condutor fica a pé e o carro continua livre.
5. Cada especialista devolve alterações, evidência, limitações e dependências. Produção verifica o conjunto e regista o estado de cada entrega relevante. Se um pedido mudar, atualizar a tarefa e informar quem estiver a trabalhar nela.

### Departamentos

| Responsável | Área e limites | Evidência pedida |
| --- | --- | --- |
| Design de jogo | Objetivos, regras, economia, modos, ritmo da partida e equilíbrio. | Cenário jogável e critério mensurável para avaliar a alteração. |
| Direção de arte | Coerência visual, formas, paleta, luz e proporções. O barro mate (C2) foi retirado a 17 de dezembro de 2026 e a nova direção está por aprovar. Manter a referência aprovada do Maré GT verde. | Estudos comparáveis com luz e câmara equivalentes no Unreal. Validar mudanças de identidade com o jogador antes de as propagar. |
| QA | Testes de regressão, rede, orçamento de fotogramas e capturas nativas. Pode rejeitar uma integração com erro reproduzível. | Cenário, ambiente, hash e resultado. Registar o que ficou por testar. |
| Assets | Catálogo, modelos, materiais, personagens, provador e origem/licença dos recursos. | Entrada acessível no Menu de Administrador (`K`), escala e materiais validados no Unreal. |
| Veículos | Condução, derrapagem, saída, ocupantes, colisões, mala e replicação. | Testar ocupação, inércia, obstáculos e divergências em rede. Usar o Maré GT de Impacto como referência. |
| Combate e física dos impactos | Regras fictícias da partida, resposta visual aos eventos, sincronização, conforto e acessibilidade. | Testes com alvos de jogo, consistência de eventos cliente/servidor e legibilidade. |
| Animação | Mãos, rig, locomoção, transições e câmara. | Terceira pessoa em movimento, sobre os dois ombros. O jogo corre sempre com o movimento completo, sem opção de movimento reduzido. Preservar o ragdoll aprovado. |
| Interface | Navegação, HUD, menu e definições. | Capturas nativas em formatos distintos, rato e teclado. Dicas de teclas da partida só em Definições. |
| Áudio | Captação, licenças, mistura e variação. | Audição na partida. Não integrar as misturas de Assets/Partilhados/Audio/Estudos recusadas. |
| Engenharia e rede | Arquitetura Unreal, autoridade do servidor, replicação, persistência, desempenho e ferramentas. | Testar ligações, reconexão, perfis antigos e compatibilidade da entrega quando aplicável. |

### Revisão e entrega

Usar os estados **Pedido → Em produção → Em revisão → Validado → Entregue**. Uma falha reproduzível volta ao responsável com passos, resultado esperado e observado. Uma aprovação artística depende do jogador. Um teste técnico só confirma o que mediu. Identificar sempre os estudos que ainda não entram na partida.

Um dono por ficheiro de cada vez. Uma raiz, uma fila de compilação e um pacote Windows. Os agentes não publicam versões próprias. Produção valida o mesmo executável que promove, regista o hash e os testes na conversa de entrega e preserva as sessões abertas. Para revisão visual, usar o jogo nativo ou capturas do Unreal. O navegador pode apresentar as capturas sem recriar a cena.
