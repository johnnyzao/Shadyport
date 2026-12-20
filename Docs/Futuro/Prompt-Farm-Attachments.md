# Prompt · Plantação, bunker e fabrico de attachments

Antes de colar:

1. Guarda o GLB da planta em `C:\Users\guiga\Downloads`, de preferência com o nome `coca_plant.glb`.
2. Fecha o jogo, o editor e as sessões de que não precises. O PC tem 32 GB e cada Unreal ocupa cerca de 3,3 GB.
3. Abre uma sessão nova do Codex na raiz do Shadyport e cola tudo o que está abaixo da linha.

Os pontos **[assumido]** são escolhas de design que o jogador ainda não confirmou. Muda-os aqui antes de colar, se quiseres.

---

Implementa no Shadyport um sistema de plantação e fabrico. O jogador traz mudas e planos da Bahia, monta uma operação clandestina num bunker por baixo da base e volta mais tarde para recolher o que ela produziu, mesmo com o jogo fechado.

**Isto não é trabalho para uma sessão.** És o orquestrador de um enxame. Abres várias sessões do Codex em paralelo, distribuis as frentes abaixo, integras o resultado e manténs esta conversa livre para o jogador. Não implementas as frentes: escreves os contratos e fazes as ligações ao código comum.

Trabalha até os critérios de aceitação passarem. Não pares para pedir confirmação de pontos **[assumido]**. Pára apenas se faltar uma decisão que torne o trabalho inútil ou se houver risco de perder trabalho de alguém.

## A experiência

1. Na Bahia, o jogador arranca uma **muda de coca** ou abre um **cofre de armas** e encontra um **plano**.
2. Leva o plano ao **Zé Bitola**, um armeiro clandestino. Ele decifra-o e devolve uma **ficha de fabrico**.
3. Sai pelo cais com as mudas e a ficha. Se morrer pelo caminho, perde-as.
4. Na base, desce ao bunker: filas de vasos em cima de mesas, holofotes apontados às plantas, uma bancada de processamento, outra de armas e uma prateleira a encher.
5. Planta a muda. Pode colher e processar à mão para render mais, ou ir-se embora e deixar a operação trabalhar sozinha.
6. Mete a ficha na bancada de armas. A partir daí, a bancada sabe fabricar esse attachment e fá-lo sozinha.
7. Volta no dia seguinte, encontra a prateleira cheia, escolhe o que leva para a Bahia e vende a cocaína ao Bitola, usa-a ou perde-a numa emboscada.

## Regras decididas pelo jogador

- **Produção com o jogo fechado.** Conta o tempo real até encher um armazém com limite. Ninguém tem de ficar na base.
- **Trabalho manual opcional.** Fazer à mão rende mais. Deixar a operação sozinha rende menos, mas funciona sempre.
- **Attachments são itens físicos.** Ocupam inventário, montam-se na arma, vão com ela e perdem-se na morte. A ficha de fabrico fica aprendida para sempre.
- **Planta em 3D:** usa o GLB que o jogador deixou nas Transferências. É o único modelo fornecido. Constrói o resto no Blender, sem gastar créditos do Tripo.
- **Mapa:** é o jogador que vai espalhar as plantas e os cofres pela Bahia. Tu entregas os objetos prontos a colocar e uma tabela de posições fácil de editar, com poucas posições provisórias para se poder testar.
- **Cocaína:** o saco já existe no jogo, com modelo, ícone, som e animação. Não o refaças.
- **Upgrades:** há equipamento para pôr à volta das plantas que aumenta a produção.

### Nomes

| Coisa | No jogo (inglês) | Em português |
| --- | --- | --- |
| Planta apanhada na Bahia | Coca Cutting | Muda de coca |
| Planta no vaso | Coca Plant | Planta de coca |
| O que se colhe | Coca Leaves | Folhas de coca |
| Produto final, já existente | Cocaine | Cocaína |
| Plano encontrado no cofre | Weapon Blueprint | Plano de armas |
| O que o armeiro devolve | Job Card | Ficha de fabrico |
| Armeiro **[assumido]** | Zé Bitola | Zé Bitola |
| Sala subterrânea **[assumido]** | The Basement | A Cave |

O processamento é uma abstração de jogo: entram folhas, passa tempo, saem sacos. Não mostres nem escrevas receitas, reagentes, quantidades ou técnicas reais em textos, adereços, código ou documentação.

## Números iniciais [assumido]

Põe todos estes valores numa só tabela, em `ShadyportFarmRules.h`.

### Plantação

| Regra | Valor |
| --- | --- |
| Vasos iniciais | 4 |
| Oferta inicial | 1 muda, uma única vez, para experimentar logo o ciclo |
| Crescimento | 60 min |
| Colheita manual | 10 folhas por planta |
| Colheita automática | 15 min depois de a planta estar pronta, 6 folhas |
| Vida da planta | 24 colheitas, cerca de 30 horas sem ninguém. Depois seca e o vaso fica livre para outra muda |
| Processamento automático | 5 folhas dão 1 saco em 5 min |
| Processamento manual | Manter **Interagir** 3 s termina o saco em curso |
| Armazém de folhas | 120 |
| Prateleira | 40 sacos |

Com a colheita automática e os 4 vasos, isto dá cerca de 4,8 sacos a cada 75 minutos, e a prateleira enche em cerca de 11 horas. Com a prateleira cheia, o processamento pára. Com o armazém de folhas cheio, a colheita automática espera e as folhas não se perdem.

### Upgrades

| Upgrade | Preço | Efeito | O que aparece no bunker |
| --- | ---: | --- | --- |
| Mais vasos, 2 níveis | 5 000 cada | +4 vasos, até 12 | Outra mesa com vasos |
| Holofotes fortes | 7 500 | Crescimento em 48 min | Armaduras maiores e luz mais intensa |
| Ventilação | 5 000 | +1 folha por colheita automática | Ventoinhas e condutas |
| Rega | 10 000 | +2 folhas por colheita automática | Depósito e tubos até aos vasos |
| Segunda mesa de processamento | 12 000 | 1 saco em 2,5 min | Segunda bancada |
| Prateleira grande | 8 000 | 80 sacos | Estante maior |

### Itens no inventário

| Item | Células | Pilha | Raridade | Na pouch |
| --- | --- | ---: | --- | --- |
| Muda de coca | 1 × 2 | 1 | Incomum | Não |
| Plano de armas | 2 × 1 | 1 | Rara | Não |
| Ficha de fabrico | 1 × 1 | 1 | Épica | Não |
| Attachment | 1 × 1 | 1 | Rara, ou épica para Astrolabe, Sunset e Low Mist | Não |

As folhas nunca saem da base, por isso não são um item de inventário. `FitsPouch` aceita hoje qualquer objeto de uma célula: exclui estes, para o transporte ter risco.

### Cocaína e economia

- O Bitola compra cada saco por **110 créditos**. A loja vende-o a 180 e o futuro black market pode vendê-lo com 30% de desconto, a 126. O preço de compra tem de ficar sempre abaixo do preço de venda mais baixo, para ninguém lucrar a revender. Escreve um teste para isso.
- Os sacos levados da base entram na Bahia como itens de campo normais, com `bPersonal=false`. Ocupam espaço, empilham até 10, podem usar-se e perdem-se na morte.

### Attachments

| Regra | Valor |
| --- | --- |
| Decifrar um plano no Bitola | 500 créditos |
| Plano de uma peça já aprendida | O Bitola compra-o por 500 créditos |
| Fabrico | 90 min por peça |
| Custo | 600 créditos por peça, pagos ao iniciar |
| Fila | 3 peças, que podem ser repetidas |
| Cacifo | 12 peças prontas |

Usa as nove peças que já existem em `ShadyportAccessories`. Cada uma tem o seu plano, a sua ficha e o seu item.

| Linha | Peças | Efeito |
| --- | --- | --- |
| Mira | Buoy, Lighthouse Keeper, Astrolabe | Reduz o abanão visual ao disparar com mira: 10%, 15% e 20% |
| Punho | Dockside Wrap, Double Stow, Sunset | Reduz a dispersão em movimento: 6%, 9% e 12% |
| Boca | Seashell, Backwash, Low Mist | Reduz o abanão visual em 8% e 12%. A Low Mist abafa o disparo, como já faz |

- O dano, a munição, a cadência e o campo de visão não mudam. A câmara é fixa em 94° e 85° por regra aprovada. Nenhuma peça altera a mira escolhida pelo jogador.
- O efeito na dispersão tem de ser igual no servidor e no cliente.
- A Crag já tem luneta própria e recusa miras. As restantes combinações têm de ser vistas e aprovadas uma a uma. Uma peça que não assente bem numa arma fica incompatível, com aviso, em vez de aparecer a flutuar.

## O que já existe

Verificado a 19 de dezembro de 2026. Há trabalho ativo nestes ficheiros, por isso confirma cada referência antes de a usares.

- **Base:** `Core/ShadyportHomeMode.*`. É um terreno vazio no mapa `Menu`, criado por código, onde já se anda a pé. O HUD está desligado na base (`UI/ShadyportHUD.cpp`) e `Bay()` desliga lá o inventário de campo.
- **Queda na base:** `AShadyportHomeMode::Tick` teletransporta quem estiver abaixo de Z −350, e o chão ocupa de Z −312 a −12. Um bunker subterrâneo precisa de mudar essa regra. Não abras um buraco no chão: usa uma porta ou um alçapão com uma passagem curta a negro.
- **Cofre local:** `FBase` em `Gameplay/ShadyportBase.cpp` grava `Saved/SaveGames/Base-v1.txt`. O formato aceita só 4 ou 9 campos e 130 caracteres. Guarda créditos, mochila, colete e consumíveis. **Não metas a plantação neste ficheiro.**
- **Bits do inventário comprado:** `ShadyportTradeRules.h` usa 4 bits por consumível em 64 bits. **Não acrescentes os itens novos ao enum `ShadyportTrade::Item`.** Usa tipos próprios em `ShadyportFieldGrid`, no intervalo **150 a 189**: uma muda, nove planos, nove fichas e nove attachments. A pouch acaba no 87 e o trabalho do loot reserva de 100 em diante. Confirma que o intervalo continua livre e acrescenta um `static_assert`.
- **Itens de campo:** `FShadyportFieldItem` em `Gameplay/ShadyportFieldGrid.h`, com grelha de 6 × 5, pilhas, raridade e pouch. As transferências estão em `ShadyportFieldInventory.cpp`.
- **Venda no cais:** há dois caminhos, `TradeStep` em `ShadyportTrade.cpp` e `CityTick` em `ShadyportCity.cpp`. Só começam se houver seda, relógio, dinheiro ou a mala do banco. `CityReward` com o perfil de ladrão abre logo o mapa da base no cliente. **Tudo o resto que estava na mochila desaparece.**
- **Recipientes:** `AShadyportFieldCache`, com as posições em `ShadyportBahia::LootSites`.
- **Acessórios:** `Visuals/Characters/ShadyportAccessories.*`, com nove malhas em `/Game/Shadyport/Estaleiro/Acessorios/`. A escolha vem de um ficheiro de definições, por modelo de arma, em 6 bits. Chega ao servidor por `ServerAccessorySet` e fica bloqueada na visita. Hoje nenhum ecrã a permite mudar. Só a Low Mist tem efeito, no som.
- **Encaixes:** as posições foram afinadas para armas que entretanto foram substituídas. Conta com ajustes em várias.
- **Cocaína:** `ShadyportTrade::Cocaine`, com uso, som e gesto aprovados. A malha está em `/Game/Shadyport/Equipamento/Cocaine/SM_Cocaine`.
- **Interface:** página de loja `UI/ShadyportStore.h` e linguagem visual do menu Tambor.
- **Menu de Administrador:** `UI/ShadyportAdminMenu.cpp`, com `RefreshCatalog`, `Execute` e `Apply`.
- **Nada disto existe ainda:** plantas, planos, armeiro, bancadas, produção com o tempo ou gravação de itens trazidos da Bahia.

## Arquitetura obrigatória

### Regras puras e tempo

- `Gameplay/Farm/ShadyportFarmRules.h` é C++ simples, sem Unreal, como `ShadyportTradeRules.h`. Uma única função avança o estado de um instante para outro. O jogo aberto, o regresso após horas e os testes usam todos essa função.
- Avança por acontecimentos (planta pronta, colheita, saco feito, peça feita) e não por fotogramas. Uma ausência de uma semana calcula-se num instante.
- Avançar 10 horas de uma vez dá exatamente o mesmo que avançar 600 vezes um minuto.
- Guarda a hora em UTC. Se o relógio do PC recuar, conta zero e continua a partir da hora nova. Adiantar o relógio permite batota. É um limite aceite enquanto a gravação for local.
- A produção continua durante uma visita à Bahia.

### Gravação

- Ficheiro próprio, `Saved/SaveGames/Farm-v1.json`, com versão. Respeita `-ShadyportBayProbe` nos testes, como `VaultFile()`, para nunca tocarem no perfil do jogador.
- Escrita atómica, com ficheiro temporário e cópia anterior. Um ficheiro danificado nunca é substituído por um vazio: usa a cópia ou mostra um aviso e suspende a plantação.
- Se outra janela do jogo mudou o ficheiro, recusa gravar por cima, como faz `LastSavedBase`.
- Os créditos continuam no cofre existente. Comprar um upgrade ou fabricar mexe em dois ficheiros. Regista primeiro a operação pendente com o saldo antes e depois, debita e só então conclui. No arranque, compara o saldo e conclui ou cancela. Fechar o jogo a meio nunca cobra duas vezes nem oferece a peça.
- Acede aos créditos e ao inventário por uma interface pequena. Se o perfil novo do enxame do lobby já existir na raiz, usa-o. Se não existir, usa `FBase`.

### Da Bahia para a base e de volta

- **Sair pelo cais:** mudas, fichas, planos, attachments soltos e attachments montados em armas vão para o armazém da base. Sacos de cocaína por vender também voltam. Vale para os dois caminhos de venda e também para quem não leva nada que se venda.
- O servidor envia ao dono um recibo com um identificador único **antes** de `CityReward`, porque essa chamada muda de mapa. O cliente grava-o e ignora recibos repetidos.
- **Entrar na Bahia:** no bunker, o jogador prepara a carga numa lista. Ao entrar, o cliente retira-a do armazém e o servidor valida tipos, quantidades e espaço antes de a criar. Se a ligação falhar antes de o servidor aceitar, a carga volta.
- Depois de aceite, morrer, ser detido, abandonar a visita ou fechar o jogo perde a carga. O que o jogador largou pode ser apanhado por outros, uma só vez.
- A cidade continua a confiar no ficheiro local do jogador, como já faz com o cofre. Não tentes resolver isso aqui, mas limita tudo o que chega do cliente.

### Attachments nas armas

- Cada arma passa a guardar as suas três peças no próprio item, com os mesmos 6 bits de `ShadyportAccessories::Kit`. Inclui-as em `operator==` e na replicação.
- Na Bahia, o servidor deriva `AccessorySet` das armas equipadas e ignora a escolha guardada no PC.
- Arrastar uma peça para a arma monta-a. Se já houver outra, trocam. Desmontar exige espaço. Não se mexe em peças durante uma recarga.
- As peças seguem a arma quando é largada, guardada na bagageira, saqueada ou trocada.
- No Vestuário, na Zona de Testes e nas salas Alpha, todas as peças estão disponíveis e nada é gravado.

## A planta: do GLB ao jogo

Aplica `Docs/Polimento-Tripo.md` por inteiro, com o mesmo cuidado que tiveram a Ember, a Crag, a Northwind e o Lambo. Antes de começares, lê `Assets/Veiculos/Lambo/README.md` e um `HANDOFF.md` recente em `Assets/Equipamento/Armas/`. O jogador não pode ser quem descobre os defeitos.

1. **Encontra o ficheiro** em `C:\Users\guiga\Downloads`. Procura `coca_plant.glb` e, se não existir, os GLB mais recentes com `coca`, `plant` ou `planta` no nome. Abre-o e confirma que é uma planta. `black duffel bag 3d model.glb` e `white sports car 3d model.glb` são de outros trabalhos. Se houver dúvida entre dois, pergunta ao jogador e continua o resto.
2. **Se ainda não estiver lá,** usa uma planta provisória simples, avisa uma vez e volta a verificar em cada integração. Não geres uma no Tripo.
3. **Guarda o original** intacto em `Assets/Ambientes/Farm/Coca/Original/`, com SHA-256 e origem. Copia, não movas. Trabalha sempre sobre cópias. Se o GLB usar `EXT_meshopt`, que o Blender 4.5 não lê, converte-o primeiro.
4. **Inspeciona** de seis lados, em cinzento, só com a cor base e com luz rasante. Regista os defeitos no README antes de corrigires.
5. **Separa** vaso, terra, caule, folhas e frutos, com materiais próprios e cortes pelos limites reais. O vaso e a terra são fixos. As folhas desaparecem na colheita.
6. **Corrige** manchas de cor, sombras coladas na textura, fendas, faces invertidas, folhas soltas e brilho a mais. Dá às folhas material de duas faces, com alguma passagem de luz.
7. **Cria cinco estados** a partir do mesmo modelo: muda, jovem, pronta, colhida e seca. Têm de se distinguir a 5 metros, sem texto.
8. **Orçamento:** até 10 000 triângulos em LOD0, com LOD1 a LOD3. São 12 plantas na mesma sala, por isso usa instâncias.
9. **Pivô** no centro da base do vaso, escala real (perto de 90 cm com vaso) e colisão simples. Para a Bahia, faz uma versão sem vaso, com a base assente no chão.
10. **Movimento** muito leve das folhas, só com a ventilação ligada, feito no material.
11. **Valida no Unreal** de perto, à distância, sob os holofotes do bunker e à luz da Bahia. Se aparecer um defeito, corrige a origem e repete a inspeção completa.
12. **Entrega** `.blend`, `.glb`, `.fbx`, texturas, script reproduzível e README com os testes e os limites.

## O bunker

Direção: a cave de alguém que começou com quatro vasos e perdeu a noção. É cinematográfico e exagerado, mas legível. Não é um laboratório limpo nem uma caverna.

- **Entrada:** um alçapão ou uma porta metálica discreta à superfície. Dentro, uma escada curta e a sala inteira à vista logo no primeiro olhar.
- **Forma:** cerca de 18 × 12 m, com 3,5 m de altura. Betão, colunas, canos, cabos à vista e poças de luz. A câmara de terceira pessoa tem de circular sem bater em nada. Corredores com 1,8 m no mínimo.
- **Plantação, no centro:** mesas metálicas com vasos em filas e um lugar marcado para cada vaso por comprar. Holofotes em tripés e armaduras suspensas apontam às plantas, com luz quente magenta e branca, feixe visível e ventoinhas a rodar.
- **Processamento, de um lado:** bancada comprida, balança, tabuleiros, sacos, fita, candeeiro baixo e uma caixa de notas. Nada que ensine um processo real.
- **Armas, do outro lado:** bancada pesada com torno, painel de ferramentas, desenhos presos com fita e luz branca fria. A peça em fabrico aparece no torno.
- **Prateleira:** mostra os sacos a acumular, em cinco níveis de enchimento. O cacifo mostra os attachments prontos.
- **Quadro elétrico:** ponto onde se compram os upgrades. Cada compra muda a sala à vista do jogador.
- **Vida:** zumbido dos transformadores, ventoinhas, gotas e um rádio ao longe. Reutiliza sons já aprovados do projeto. Não gastes créditos do ElevenLabs. Regista o que ficou por sonorizar.
- **Cor:** segue a paleta Sal & Cobalto nos ecrãs e nas sinaléticas. O magenta fica reservado às plantas.

Constrói o mobiliário no Blender, por peças modulares, com origem em `Assets/Ambientes/Farm/`. Orçamento de 2 000 a 10 000 triângulos por peça. Limita as luzes dinâmicas com sombra a quatro e usa as restantes sem sombra. Mede os FPS da base antes e depois, nas mesmas condições.

**Aprovação visual:** quando a sala tiver formas, luz e câmara certas, mostra ao jogador cinco capturas do Unreal com propostas de luz e disposição diferentes, dentro desta direção. Continua com a proposta 1 enquanto ele não responder. O jogador autoriza desde já o Astra 6.3 para este trabalho.

## Interação e ecrãs

- **E** (Interagir) em cada ponto: alçapão, vaso, bancada de processamento, bancada de armas, prateleira, cacifo e quadro elétrico. Respeita a tecla reatribuída em **Teclas**.
- Vaso vazio: plantar. Planta pronta: colher. Planta a crescer: mostra o tempo que falta. Planta seca: limpar.
- Um painel por bancada, na linguagem do Tambor, com rato, teclado e **Esc**. Mostra o que está a ser feito, o tempo que falta, o limite e o motivo de uma paragem.
- Ao entrar na base depois de uma ausência, mostra um resumo curto: folhas colhidas, sacos feitos, peças prontas e o que parou por falta de espaço.
- O painel **Carga** prepara o que vai para a Bahia: sacos, attachments e planos por decifrar.
- Nunca mostres um número que não venha do estado real.
- Escreve os textos em inglês no código, com tradução para português de Portugal.

## Na Bahia

- **Planta selvagem:** **E** durante 2 s dá uma muda e o local fica vazio 20 minutos para todos. O servidor decide.
- **Cofre de armas:** **E** durante 6 s, interrompido por dano ou por se afastar. Contém um plano ao acaso, com mais probabilidade para as peças simples, e saque normal. Volta a encher ao fim de 30 minutos. Não uses o cofre do banco nem mudes a missão dele.
- **Zé Bitola:** personagem original e fictícia, feita com as personagens de rua já aprovadas, numa banca simples. Decifra planos, compra planos repetidos e compra cocaína. Não ataca nem pode morrer nesta fase.
- **Quem pode:** só o perfil de ladrão. Se a máscara de bandido do enxame do lobby já existir, exige-a também. A detenção apreende mudas, planos, fichas, cocaína e attachments soltos.
- **Vender ao Bitola** não pode usar `CityReward` com o perfil de ladrão, porque isso tira o jogador da cidade. Usa a via das compras, `ClientStatement` com o código −2.
- **Posições:** uma só tabela, `Gameplay/Farm/ShadyportFarmSites.h`, com tipo, coordenadas e rotação. Põe três plantas, três cofres e um Bitola, provisórios, em locais acessíveis e a mais de 30 m das entradas. Explica no topo do ficheiro, em três linhas, como acrescentar outro. No Menu de Administrador, uma ação copia a posição atual já no formato da tabela, para o jogador os espalhar depressa.
- As plantas e os cofres não aparecem no mapa.

## Execução em enxame

### Autorizações do jogador, só para esta execução

- Até **11 sessões** em simultâneo: tu e as dez frentes. Substitui o limite de dois agentes do `AGENTS.md` e das instruções globais.
- Uso do Astra 6.3 (`gpt-6.3-astra`) nas previews, na direção artística e no som, sem novo pedido.
- Commits na `main` e envio para `origin/main`, uma vez por etapa validada.
- Tudo o resto do `AGENTS.md` mantém-se: sem branches, sem stashes, três cópias fixas, `Tools/Compilar.ps1`, `Tools/Testar.py`, anatomia, câmara e língua.

### Outros enxames podem estar a correr

Há mais dois trabalhos, cada um com a sua sessão, que podem correr na mesma noite. **São independentes.** Não implementes nada deles, não esperes que acabem e não lhes mexas nos ficheiros.

| Documento em `Docs/Futuro/` | O que faz | Pasta |
| --- | --- | --- |
| `Prompt-Lobby-Loja-BlackMarket.md` | Lobby, perfil gravado, casa, máscara e black market. Quer as três cópias | `output/enxame-1219/` |
| `Prompt-Loot-Bahia.md` | Assaltos, recipientes, missões e interiores na Bahia | `output/loot-bahia/` |

- Os teus cofres de armas são objetos próprios. Se o sistema de recipientes do loot já estiver na raiz, usa-o por baixo e junta-lhe só o plano no conteúdo. Se ele tiver uma função única que decide quem pode roubar, usa-a também.
- Não graves `Baia.umap`. As plantas, os cofres e o Bitola nascem por código, a partir da tabela de posições.
- Verifica essas duas pastas, os processos do Codex e `python Tools/Copia.py estado` ao arrancar e antes de cada integração.
- **Reserva no máximo uma cópia.** Se não houver nenhuma livre, avança com tudo o que não precisa dela: regras puras com testes nativos, planta, mobiliário, ecrãs e textos, guardados em `output/farm-1219/`. Volta a tentar a cada 10 minutos. Não retires uma cópia a ninguém.
- Não ponhas código incompleto na raiz, nem em ficheiros novos. O Unreal compila tudo o que lá estiver e partirias a compilação dos outros.
- Se um ficheiro comum estiver a ser alterado por outro enxame, prepara a tua ligação como um bloco pequeno em `output/farm-1219/ligacoes/`, combina a ordem com o orquestrador desse trabalho e aplica-a quando o ficheiro estiver livre.
- Se a casa nova já estiver na raiz, a entrada do bunker fica nela. Se não, fica na base atual. Isola o ponto de entrada numa só função, para se mudar depois numa linha.

### Como abrir sessões

Cada frente é uma sessão própria, lançada com `codex exec` em segundo plano. Cria `output/farm-1219/<frente>/` e escreve lá o `pedido.md`.

```powershell
$f='C:\Users\guiga\Projects\Shadyport\output\farm-1219\F1'
$dir='C:\Users\guiga\Projects\Shadyport\output\copias\2'  # a cópia que reservaste
$p=Start-Process codex.exe -PassThru -WindowStyle Hidden -ArgumentList @('exec','-C',"`"$dir`"",'--skip-git-repo-check','-m','gpt-6.3-astra','-c','model_reasoning_effort=high','-o',"`"$f\final.md`"",'-') -RedirectStandardInput "$f\pedido.md" -RedirectStandardOutput "$f\sessao.log" -RedirectStandardError "$f\erros.log"
$p.Id | Set-Content "$f\pid.txt"
```

- Lança uma sessão, confirma no registo que arrancou e só depois lança as outras, com 5 segundos de intervalo.
- Se uma parar, lança outra com o mesmo pedido e o último `estado.md`. Termina apenas processos que lançaste, pelo número guardado.
- Se o Codex recusar mais sessões por limite de uso, reduz o número e segue a ordem de prioridade.
- Cada `pedido.md` basta por si: caminho deste documento, frente, pasta, ficheiros de que é dona, contratos, critérios de aceitação e regras de convivência.

### Frentes e donos

Cada ficheiro tem um só dono. Confirma a tabela contra o código antes de lançares.

| Frente | Esforço | Missão | Ficheiros de que é dona |
| --- | --- | --- | --- |
| **F1 · Regras** | high | Tempo, plantação, processamento, fabrico e upgrades, com testes nativos | `Gameplay/Farm/ShadyportFarmRules.h`, `Tests/FarmRules.cpp` |
| **F2 · Gravação** | high | Ficheiro da plantação, operações pendentes, recibos e carga | `Gameplay/Farm/ShadyportFarmStore.*` |
| **F3 · Bunker** (capitã da cópia) | high | Sala, entrada, luzes, objetos com que se interage e estados visuais | `Gameplay/Farm/ShadyportBunker.*`, `Gameplay/Farm/ShadyportFarmStations.*` |
| **F4 · Ecrãs** | high | Painéis das bancadas, upgrades, carga e resumo do regresso | `UI/ShadyportFarmPanel.*` |
| **F5 · Bahia** | high | Planta selvagem, cofre, Bitola e tabela de posições | `Gameplay/Farm/ShadyportFarmWorld.*`, `Gameplay/Farm/ShadyportFarmSites.h` |
| **F6 · Attachments** | high | Itens, montagem, efeitos e encaixe em cada arma | `Gameplay/Farm/ShadyportAttachments.*`, `Visuals/Characters/ShadyportAccessories.*` |
| **F7 · Planta** | low | GLB das Transferências, polimento, estados e importação | `Assets/Ambientes/Farm/Coca/`, `Content/Shadyport/Ambientes/Farm/Coca/` |
| **F8 · Mobiliário** | low | Mesas, holofotes, bancadas, upgrades, cofre, banca, planos e ícones | Resto de `Assets/Ambientes/Farm/` e de `Content/Shadyport/Ambientes/Farm/` |
| **F9 · Testes e textos** | medium | Inclusão de `Tests/FarmRules.cpp` em `Tests/rules.cpp`, ensaios no Unreal e em rede, traduções e documentação | `Tests/farm*.py`, `Docs/Plantacao.md`, textos em `output/farm-1219/textos/` |
| **F10 · Revisor** | high | Só leitura. Procura duplicação, perdas, confiança no cliente e corridas entre ficheiros | Nenhum |

F7 e F8 usam esforço `low` porque o `AGENTS.md` o pede para direção artística. Compensa com inspeções repetidas.

**Só o orquestrador altera os ficheiros comuns:** `ShadyportFieldGrid.*`, `ShadyportFieldInventory.cpp`, `ShadyportFieldInventoryUI.*`, `ShadyportTrade.cpp`, `ShadyportCity.cpp`, `ShadyportConnection.*`, `ShadyportHomeMode.*`, `ShadyportHUD.cpp`, `ShadyportCharacter.*`, `ShadyportCombat.cpp`, `ShadyportRig.cpp`, `ShadyportAdminMenu.*`, `ShadyportPortuguese.inl` e `AGENTS.md`. As frentes entregam-lhe cada ligação como um bloco exato, com o sítio e o motivo. Mantém essas alterações pequenas: chamam o código novo, não o contêm.

### Ordem

1. **Arranque.** Lê `AGENTS.md`, `Docs/BaiaAberta.md`, `Docs/Economia.md`, `Docs/Polimento-Tripo.md`, `Docs/Identidade/Menu.md`, `Docs/Identidade/HUD.md`, `Docs/Identidade/Camera.md` e `Docs/Identidade/Icones.md`. A raiz tem muito trabalho por commitar e a `main` local estava 25 commits atrás de `origin/main`. Esclarece isso primeiro, com cópia de segurança em `output/` e sem perder nenhum dos lados. F7 e F8 podem arrancar já.
2. **Contratos.** Escreve e compila só as interfaces partilhadas: estado da plantação, função de avanço, operações de gravação, recibo, carga, tipos de item e montagem de peças. Guarda-as em `output/farm-1219/contratos.md`. Depois de as frentes arrancarem, só tu as mudas.
3. **Frentes em paralelo.** F1 e F6 primeiro, depois F2 a F5, F9 e F10.
4. **Primeira integração jogável:** plantar, esperar com o tempo acelerado, colher, processar e encontrar sacos na prateleira depois de reiniciar o jogo.
5. **Segunda:** Bahia, cais e regresso. **Terceira:** attachments. **Quarta:** arte final, upgrades e acabamento.

**Se a quota não chegar,** vale esta ordem: ciclo da plantação na base, gravação e produção com o jogo fechado, planta final, mudas da Bahia e venda, attachments, upgrades. Mais vale uma plantação completa do que seis sistemas a meio.

### Regras de convivência, a copiar para todos os pedidos

- Edita só os ficheiros de que és dono. Para mudar outro, deixa o pedido exato em `output/farm-1219/<dona>/pedidos/` e continua com o contrato.
- Só a capitã da cópia compila. As outras avisam quando os seus ficheiros estão coerentes.
- Não corras `Tools/Copia.py atualizar` a meio do trabalho, porque substitui o teu código pelo da raiz. `Content` é comum a todas as cópias. Só o dono de um asset o grava.
- Textos novos: inglês no código e tradução em `output/farm-1219/textos/<frente>.txt`.
- Atualiza `estado.md` a cada 10 minutos: feito, a fazer, bloqueio e ficheiros prontos. Não esperes mais de 5 minutos por uma resposta.
- Não abras outras sessões, não faças commits e não desfaças alterações alheias.
- Guarda temporários só em `output/farm-1219/` e limpa os teus no fim.

### Máquina

- Compila só com `Tools/Compilar.ps1`, juntando alterações. Nunca chames `Build.bat` nem mates compilações de outros.
- Abre o Unreal de teste só com `Tools/Testar.py`. O limite de quatro é da máquina inteira, incluindo os outros enxames. Usa no máximo dois enquanto algum deles estiver ativo. Abaixo de 5 GB de RAM livre, não abras mais nenhum.
- As regras puras testam-se sem o Unreal. É por aí que se começa.
- A janela em que o jogador estiver a jogar não se fecha.

### Integração

1. No arranque, guarda a lista e o SHA-256 dos ficheiros da cópia.
2. Leva para a raiz só os ficheiros alterados pelos seus donos. Se a raiz mudou no mesmo ficheiro, junta as duas versões à mão.
3. Compila a raiz, corre `Tests/check.ps1` e o ensaio da etapa. Se falhar, devolve à dona e conserva na raiz a última versão boa.
4. Um commit por etapa validada, só com ficheiros deste trabalho. Integra o remoto sem forçar, envia e confirma que `origin/main` tem os commits.

## Aceite quando

**Plantação**
- Um perfil novo planta a muda oferecida, colhe à mão, processa e fica com cocaína utilizável, sem consola.
- Com o jogo fechado 10 horas, simuladas pelo relógio de teste, o resultado é igual ao de o ter deixado aberto. Com uma semana, pára nos limites e nada fica negativo.
- Recuar o relógio não dá produção nem bloqueia a plantação.
- Fechar o processo durante uma compra, uma colheita e uma gravação não perde nem duplica nada.

**Bahia**, com servidor e dois clientes
- Dois jogadores arrancam a mesma planta ao mesmo tempo e só um recebe a muda.
- Quem sai pelo cais só com uma muda, sem nada para vender, encontra-a no bunker. Um recibo repetido não a duplica.
- Quem morre perde a carga, o outro recolhe-a e leva-a para a sua base.
- Vender ao Bitola paga 110 por saco e o jogador continua na cidade.

**Attachments**
- O percurso completo funciona: cofre, plano, Bitola, ficha, cais, bancada, 90 minutos, peça no cacifo, arma na Bahia e perda na morte.
- O outro jogador vê a peça certa, na arma certa, incluindo quem entra a meio.
- Há uma captura de cada combinação permitida de peça e arma, nos dois ombros e a apontar, sem peças a flutuar nem a atravessar a arma ou a mão.
- A Zona de Testes e as salas Alpha continuam a dar tudo e não gravam nada.

**Bunker e planta**
- Os cinco estados da planta e cada upgrade distinguem-se à vista. Há capturas de perto e à distância.
- A câmara não atravessa paredes e o jogador não fica preso, com a sala no nível máximo.
- Há medição de FPS antes e depois, com as condições registadas.

**Geral**
- Mudas, planos, fichas, attachments, planta, cofre e mobiliário aparecem no Menu de Administrador (`K`). Aí também se pode avançar o tempo da plantação em 1 e 10 horas. Esse avanço não existe na versão final para jogadores.
- `python Tests/idiomas.py`, `Tests/check.ps1` e `Tests/field_inventory.py` passam.
- `Docs/Plantacao.md` explica as regras e onde mudar os números. `Docs/Economia.md`, que diz não haver receitas de fabrico, fica atualizado.

## Fora do âmbito

Outras plantas, rusgas à base, roubo da plantação de outro jogador, trabalhadores contratados, qualidade do produto, vício, contas online, proteção contra edição dos ficheiros locais, lobby, casa e black market. Deixa o tipo de planta numa tabela, para se acrescentar outra mais tarde, mas não cries nenhuma.

## Entrega

Abre o jogo na base com `Tools/Shadyport.ps1 Live -Base`, em Development, e diz ao jogador onde é o alçapão. Começa a mensagem por uma tabela com cada etapa e o seu estado: validada, por validar ou por fazer. Para cada uma, diz como experimentar, que testes correram e com que resultado. Mostra a planta antes e depois do polimento. Lista os pontos **[assumido]** para ele confirmar e as posições provisórias que tem de mudar no mapa.

No fim, liberta a cópia, confirma que nenhuma sessão ou Unreal que lançaste ficou aberto e guarda em `output/farm-1219/continuar.md` o que falta. Não lances nenhuma versão para os testers.
