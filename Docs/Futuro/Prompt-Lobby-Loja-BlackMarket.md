# Prompt · Lobby, loja legal, casa e black market

Abre uma sessão nova do Codex na raiz do Shadyport e cola tudo o que está abaixo da linha. Essa sessão é o orquestrador e abre as outras. Os pontos marcados **[assumido]** ainda não foram decididos pelo jogador.

Antes de colar, fecha o jogo, o editor e as sessões que não precisem de ficar abertas. Cada Unreal ocupa cerca de 3,3 GB e o PC tem 32 GB.

---

Implementa no Shadyport o percurso inicial do jogador: chegada à cidade, lobby com loja legal, viagem pelo mapa, loot na Bahia, vida de bandido ou de polícia, compra de casa e black market.

**Isto não é trabalho para uma sessão.** És o orquestrador de um enxame: abres várias sessões do Codex em paralelo, distribuis as frentes abaixo, juntas o resultado e mantens esta conversa livre para o jogador. Não implementes tu as frentes.

## Execução em enxame

### Autorizações do jogador para esta execução

- Podes ter até 15 sessões em simultâneo: tu e as 14 frentes da tabela. Isto substitui, só nesta execução, o limite de dois especialistas do `AGENTS.md` e das instruções globais.
- Autorizo o Astra 6.3 (`gpt-6.3-astra`) para as previews, a direção artística e o som deste trabalho, sem novo pedido.
- Mantém-se tudo o resto do `AGENTS.md`: trabalho na `main`, sem branches nem stashes, três cópias fixas, `Tools/Compilar.ps1`, `Tools/Testar.py` e respeito pelo trabalho das outras sessões.

### Relógio

A janela vai das **22h32 às 00h00**. Confirma a hora do sistema em cada passagem.

| Hora | O que acontece |
| --- | --- |
| 22h32 | Arrancam logo D1, D2, D3, D4 e D6, que não dependem de código. O orquestrador faz a preparação e os contratos. |
| 22h47 | Contratos compilados e copiados para as três cópias. Arrancam as frentes A, B e C e o revisor D5. |
| 23h15 | Primeira integração na raiz, com o que já compilar. |
| 23h35 | Segunda integração. A partir daqui não se começa nada novo. |
| 23h45 | Só correções, testes do percurso completo e commits. |
| 00h00 | Relatório final, mesmo que falte trabalho. |

Se os contratos não estiverem prontos às 22h52, reduz-os ao que a frente A precisa e arranca. Não esperes por uma frente atrasada para integrar as outras.

**Se o tempo não chegar, vale esta ordem:** etapas 1 e 2, depois 4, 3, 5, 6 e 7. Mais vale o percurso perfil novo → loja → Bica → Bahia → cais a funcionar do que oito etapas a meio. Nunca declares pronta uma etapa que não passou nos critérios.

A intenção é aproveitar a quota até à meia-noite com trabalho útil. Quando uma sessão acabar, dá-lhe o seguinte da lista **Trabalho de reserva**. Não repitas trabalho nem lances agentes só para gastar.

### Como abrir sessões

O Codex deste PC limita cada sessão a dois agentes. Por isso, cada frente é uma **sessão própria**, lançada com `codex exec` em segundo plano. Os 14 pedidos já estão escritos em `output/enxame-1219/<frente>/pedido.md` e o lançador também:

```powershell
powershell -ExecutionPolicy Bypass -File output\enxame-1219\lancar.ps1 -Frente D1,D2,D3,D4,D6
```

O lançador escolhe a pasta, o modelo e o esforço de cada frente, espera 5 segundos entre elas e não abre duas vezes a mesma. O registo fica em `sessao-<hora>.log` e a resposta em `final.md`, na pasta da frente.

- Lança primeiro só D4 e confirma no registo que arrancou. Só depois lança as restantes.
- Se uma sessão parar, volta a lançar a mesma frente: continua a partir do `estado.md` dela. D5 faz uma revisão de cada vez. Relança-a depois de cada integração. Termina apenas processos que tu lançaste, pelo número guardado.
- Se o Codex recusar mais sessões por limite de uso, baixa o número e continua pela ordem de prioridade.

Se mudares a tabela das frentes, as regras de convivência ou a secção **Máquina**, corre `python output/enxame-1219/gerar.py` para refazer os pedidos antes de lançares.

### Frentes e donos dos ficheiros

Cada ficheiro tem **um só dono**. Confirma a tabela contra o código atual durante a preparação e corrige-a antes de lançares as sessões.

| Sessão | Pasta | Missão | Ficheiros de que é dona |
| --- | --- | --- | --- |
| **A1** · capitã da cópia 1 | Cópia 1 | Perfil, gravação, viagem do inventário, créditos e venda (etapa 2) | `ShadyportBase.cpp`, `ShadyportTrade.*`, `ShadyportTradeRules.h`, `ShadyportTradeUse.cpp`, `ShadyportConnection.*`, `ShadyportGame.cpp`, `ShadyportGameMode.h`, novo `ShadyportProfile.*` |
| **A2** | Cópia 1 | Raridades, morte, pouch, sorteio do loot, inventário de testes (etapas 1 e 2) | `ShadyportFieldGrid.*`, `ShadyportFieldInventory.cpp`, `ShadyportFieldCache.*`, `ShadyportAlpha.*` |
| **A3** | Cópia 1 | Raridades e pouch nos ecrãs, Menu de Administrador, retirar a Casa da Maré da interface (etapa 1) | `ShadyportFieldInventoryUI.*`, `ShadyportFieldInventoryInput.cpp`, `ShadyportAdminMenu.*`, `ShadyportTradeUI.cpp` |
| **B1** · capitã da cópia 2 | Cópia 2 | Regras de civil e bandido, disparo, dano e verificação das munições na recarga (etapas 2 e 3) | `ShadyportCharacter.*`, `ShadyportCombat.cpp`, `ShadyportCaldeira.*`, `ShadyportSquad.cpp`, `ShadyportPlayerState.h`, `ShadyportKeys.*`, novo `ShadyportRoles.*` |
| **B2** | Cópia 2 | Polícia, vagas, detenção, salário, reputação, avisos e HUD (etapa 3) | `ShadyportCity.*`, `ShadyportHUD.cpp`, `ShadyportBrumaHUD.cpp`, `ShadyportNametags.*` |
| **B3** | Cópia 2 | Máscara no visual e a sua secção no editor (etapa 3) | `ShadyportStreet.*` |
| **C1** · capitã da cópia 3 | Cópia 3 | Lobby, vendedor, esquadra da polícia, entrega do Bica e bordas (etapa 4) | Novos ficheiros em `Gameplay/Modes/Lobby/` e o nível do lobby |
| **C2** | Cópia 3 | Mapa-mundo, menu, viagens, casa, arrumação, computador e catálogo das duas lojas (etapas 4 e 5) | `ShadyportWorldMap.*`, `ShadyportMenu.h`, `ShadyportHomeMode.*`, `ShadyportStore.*`, novos ficheiros em `Gameplay/Modes/Home/`, novos `ShadyportShops.*` e `ShadyportTravel.*` e o nível da casa |
| **D1** | `output/` | Preview com cinco propostas para o lobby e o vendedor | Só a sua pasta em `output/` |
| **D2** | `output/` | Estudo do gesto de pôr a máscara, com cinco propostas e uma máscara provisória (etapa 7) | Só a sua pasta em `output/` |
| **D3** | Raiz | Testes novos e adaptação dos existentes (etapa 8) | `Tests/` |
| **D4** | Raiz | Traduções e documentação (etapa 8) | `ShadyportPortuguese.inl`, `Docs/` e `AGENTS.md` |
| **D5** | Só leitura | Revisão contínua de duplicação de itens, autoridade do servidor e perdas na morte | Nenhum |
| **D6** | Raiz, só em pastas de estudo | Cinemática alternativa da chegada à cidade, só para o jogador comparar (versão B). Não entra no jogo | `output/enxame-1219/D6/` e `Content/Shadyport/Estudos/ChegadaB/` |

O orquestrador é o único que escreve código na raiz e que faz commits. D3 e D4 são exceção nos ficheiros da sua linha.

**Fora do enxame: a cinemática inicial.** Ainda não está feita. Tem um pedido próprio, `Docs/Futuro/Prompt-Cinematica-Chegada.md`, que o jogador lança noutra sessão quando quiser. Inclui a criação da personagem, o nome e a saída da Ficha da primeira entrada. É a versão A. D6 faz uma versão B à parte, como estudo, e as outras frentes não tratam de cinemáticas. Esse pedido reserva para a sua sessão `ShadyportFicha.*`, `ShadyportGalleryUI.cpp`, `ShadyportGallery.*`, `ShadyportGalleryStreet.cpp` e os novos `ShadyportArrival.*`. O enxame não os altera nas cópias nem os copia para a raiz. As frentes que precisem de uma mudança neles deixam o texto exato em `output/enxame-1219/cinematica/`. Antes de as aplicar, o orquestrador confirma com o jogador se a sessão da cinemática está ativa. Se não estiver, aplica-as na raiz durante a integração. Se estiver, combina a ordem com ela. Esta espera não atrasa as outras frentes.

O ponto de ligação é uma única função no fim da cinemática, que hoje passa para o menu. Quando o lobby existir, passa a abrir o lobby.

### Contratos antes do código

Já estão escritos em `output/enxame-1219/contratos/`, com a explicação em `output/enxame-1219/contratos.md`: perfil, papéis, lojas e viagem. Compilaram sem erros na cópia 2 a 19 de dezembro, com o código da raiz das 20h11. Não foram testados em jogo. Os corpos são mínimos e a raiz ainda não os tem.

Na preparação, copia-os para a raiz, compila e atualiza as três cópias. Se o código tiver mudado entretanto, adapta-os antes de lançar as frentes. Depois disso, só tu alteras as assinaturas.

### Regras de convivência, a copiar para todos os pedidos

- Edita só os ficheiros de que és dono. Para mudar outro, escreve o pedido exato em `output/enxame-1219/<dona>/pedidos/` e continua com o contrato.
- Nas cópias, **não corras `Tools/Copia.py atualizar` a meio do trabalho**: substitui o teu código pelo da raiz. `Content` é comum às três cópias e à raiz. Só o dono de cada nível ou asset o grava.
- Só a capitã de cada cópia compila. As outras avisam-na quando os seus ficheiros estão coerentes.
- Textos novos: escreve-os em inglês no código e junta a tradução em `output/enxame-1219/textos/<frente>.txt`. Só D4 mexe no `.inl`.
- Atualiza `estado.md` a cada 10 minutos: feito, a fazer, bloqueio e ficheiros prontos para integrar. Não esperes mais de 5 minutos por uma resposta.
- Não abras outras sessões. Não faças commits. Não desfaças alterações que não são tuas.

### Máquina

O estrangulamento é a compilação e a RAM, não o número de agentes. Uma compilação completa demora entre 4 e 8 minutos e uma incremental cerca de 1.

- Compila sempre com `Tools/Compilar.ps1`, até duas cópias ao mesmo tempo. Junta alterações, não compiles a cada ficheiro.
- As cópias não têm a pasta `Tools`. Usa a da raiz e indica o projeto: `powershell -ExecutionPolicy Bypass -File C:\Users\guiga\Projects\Shadyport\Tools\Compilar.ps1 -Project C:\Users\guiga\Projects\Shadyport\output\copias\<n>\Shadyport.uproject`. Os testes lançam-se com o `Tools/Testar.py` da raiz e os ficheiros de `Tests/` da cópia.
- Com uma compilação a decorrer, no máximo dois Unreals de teste. Sem nenhuma, até quatro, sempre por `Tools/Testar.py`.
- Abaixo de 5 GB de RAM livre, não abras outro Unreal. Se a memória se esgotar, o PC passa a usar o disco e todas as frentes abrandam.
- Os testes de regras puras não precisam do Unreal. Corre-os primeiro.

### Integração

1. No arranque, guarda a lista e o SHA-256 dos ficheiros de cada cópia. Serve para saber o que cada frente mudou.
2. Para integrar, copia para a raiz só os ficheiros alterados pelos seus donos. Se a raiz mudou entretanto no mesmo ficheiro, junta as duas versões à mão.
3. Compila a raiz, corre `Tests/check.ps1` e o teste da frente integrada. Se falhar, devolve a falha à dona e conserva na raiz a última versão boa.
4. Só depois de uma integração completa atualizas as cópias, com as frentes paradas e o trabalho delas já entregue.
5. Faz um commit por etapa validada, só com os ficheiros deste trabalho. Integra o que os colegas publicaram, sem forçar, e envia para `origin/main`.

### Aprovações do jogador

As paragens das etapas 6 e 7 só prendem o acabamento visual. Assim que uma preview estiver pronta, mostra-a nesta conversa e continua com o resto. Sem resposta até às 23h35, fica a versão provisória.

### Trabalho de reserva

Por esta ordem: corrigir o que D5 encontrou; testes de rede com dois e três clientes; casos de fecho do jogo e quebra de ligação a meio da visita; leitura da interface em 16:9, 16:10 e 21:9; traduções em falta; medição de FPS no lobby e na Bahia; segunda revisão independente do perfil e da gravação.

## A experiência

1. O jogador novo cria a personagem, um **civil**, escolhe a máscara que usará como bandido e o nome.
2. Vê essa mesma personagem chegar à cidade numa cinemática.
3. Entra no **lobby** com 10 000 créditos. O vendedor, **Ksum Nole**, tem a loja legal e entrega-lhe o primeiro carro, o Bica.
4. Conduz o Bica até à borda do lobby. O mapa-mundo abre-se sozinho e o jogador escolhe o destino. Sem casa, só tem a Bahia e o lobby.
5. Na Bahia anda como civil, mesmo armado, até **equipar a máscara**. Nesse momento começa a vida de bandido: pode usar a arma e assaltar. Em alternativa, torna-se polícia e ganha por apreensão.
6. Vende o loot no cais e sai com o que conseguir. Se morrer, perde o que leva, exceto o que está na pouch.
7. Junta 100 000 créditos e compra a casa. É lá que tem arrumação e um computador com acesso ao **black market**.

## Regras decididas

- **Âmbito:** estas regras valem para o jogo principal (lobby, Bahia e casa). A Zona de Testes (Pátio da Foz) e as salas Alpha-Tester continuam a dar o inventário completo à entrada e nunca gravam nada no perfil. Aí também se dispara sem máscara.
- **Bahia:** serve para lootear. Não tem nenhuma loja onde se compre. Retira a Casa da Maré do mapa, incluindo balcão, marcador, aviso de interação e textos.
- **Início:** cada perfil novo recebe 10 000 créditos, uma só vez. Não recebe armas, utilitários nem consumíveis. Depois só ganha dinheiro a assaltar ou como polícia.
- **Civil:** toda a gente começa civil. Não se entra na Bahia diretamente pelo menu, passa-se pelo lobby e pelo mapa.
- **Máscara:** faz parte do visual da personagem e **não é um item**. Escolhe-se ao criar a personagem e troca-se no mesmo editor. Não ocupa inventário, não se compra, não se perde e não se saqueia.
- **De civil a bandido:** um civil pode comprar, transportar e equipar armas e andar normalmente pela cidade, mas não as pode usar. Ao pôr a máscara torna-se bandido. Há uma animação para a pôr, visível para os outros jogadores.
- **O que exige máscara:** disparar, lançar utilitários, assaltar lojas e abrir os recipientes de loot.
- **Sem volta atrás:** depois de posta, a máscara não se tira na cidade. Só sai quando o jogador sai da cidade. Na visita seguinte volta a entrar como civil.
- **Procurado:** pôr a máscara não torna o jogador procurado. Só o primeiro crime o faz.
- **Civis e dano:** os bandidos podem ferir civis, mas perdem reputação. A polícia não os pode ferir.
- **Polícia:** o jogador alista-se na esquadra da polícia, um edifício do lobby. Vale para a visita seguinte. Usa a arma sem máscara.
- **Pagamento da polícia:** 10 000 créditos a cada 30 minutos e, por detenção, 20% do valor do que foi apreendido ao ladrão.
- **Limite de polícias:** um por cada quatro jogadores na cidade, contando os próprios polícias, arredondado para baixo e com um mínimo de um. Com a sala cheia, de 24 jogadores, são seis.

| Jogadores na cidade | 1 a 7 | 8 a 11 | 12 a 15 | 16 a 19 | 20 a 23 | 24 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Polícias | 1 | 2 | 3 | 4 | 5 | 6 |

- **Detenção:** o detido perde o mesmo que perderia ao morrer, mas conserva a pouch e os itens legais, como placas, kits médicos e kits de reparação.
- **Sem casa não há arrumação.** O jogador só tem o que leva consigo.
- **Morte:** perde-se todo o inventário e equipamento, incluindo armas, mochila e colete. Salva-se o que está na pouch. O jogador volta ao lobby, ou a casa se a tiver.
- **Pouch:** cada perfil começa com uma de 4 espaços. Só guarda consumíveis, com os limites da tabela **Pouch** abaixo. Dinheiro, seda e restante saque ficam de fora e correm risco até ao cais.
- **A pouch é uma extensão do inventário:** o que está lá dentro usa-se como se estivesse na mochila. Responde às teclas rápidas, as munições servem para recarregar e a seringa fica logo disponível em knock.
- **Fechar o jogo na Bahia** conta como morte.
- **Venda do loot:** continua no cais da Bahia.
- **Lobby:** é local. Cada jogador tem o seu.
- **Munições:** recarregar gasta munições da mochila em todos os modos, incluindo a Zona de Testes.
- **Granadas e restantes utilitários:** vendem-se só no black market.
- **Perfis atuais:** limpam-se, sem conversão nem cópia. Apaga só os dados do perfil de jogo. Mantém definições, teclas, mira e guilda.
- **Casa:** há uma, a inicial, por 100 000 créditos.
- **Raridades:** remove o cinzento. A ordem passa a verde, azul, roxo, vermelho e dourado.
- **Dano por raridade:** faz parte do conceito, mas fica fora deste trabalho. Não alteres o dano.

| | Loja legal · Ksum Nole, no lobby | Black market · computador, em casa |
| --- | --- | --- |
| Acesso | Todos | Só quem tem casa |
| Armas, mochilas e coletes | Verde e azul | Roxo, vermelho e dourado |
| Placas, kits médicos e de reparação | Preço normal | 30% mais baratos |
| Munições | Sim | Não **[assumido]** |
| Cocaína e seringa | Não | Sim |

O kit de reparação passa de roxo a azul. A Dune e a Breaker começam no roxo e a Crag no vermelho, por isso só aparecem no black market. O black market é uma loja simples: sem stock rotativo, entregas ou emboscadas.

### Pouch

Cada pouch tem dois espaços para básicos (verdes). Os outros espaços gastam pontos conforme a raridade do item: azul 1, roxo 2, dourado 4.

| Pouch | Espaços | Básicos | Pontos | O que cabe além dos 2 básicos |
| --- | ---: | ---: | ---: | --- |
| Roxa | 2 | 2 | 0 | Nada |
| Vermelha, a inicial | 4 | 2 | 2 | 1 roxo ou 2 azuis |
| Dourada | 6 | 2 | 4 | 1 dourado, 2 roxos, 1 roxo e 2 azuis, ou 4 azuis |

| Raridade | Consumíveis que entram |
| --- | --- |
| Verde | Placa, comprimidos, Fonte, Conserva e munições de todos os calibres |
| Azul | Kit médico e kit de reparação |
| Roxo | Cocaína |
| Dourado | Seringa |

Usa a raridade que o item tem depois da etapa 1. O servidor valida os limites e o inventário mostra os pontos e os básicos ocupados.

- **[assumido] Pilhas:** uma pilha ocupa um espaço e conta uma vez, com o limite atual. Por exemplo, 10 doses de cocaína contam como 1 roxo.
- **[assumido] Kits de duas células:** o kit médico e o de reparação ocupam um só espaço na pouch. Na mochila continuam a ocupar duas células.
- **[assumido] Básicos:** nunca entram mais de dois, mesmo com pontos por gastar.
- **[assumido] Vermelho:** custa 3 pontos. Hoje não há nenhum consumível desta raridade.
- **[assumido] Utilitários e aparelhos:** granadas e restantes utilitários, Escuta e Norteiro não são consumíveis e ficam de fora.

## Pontos assumidos

Aplica-os tal como estão, isola os valores numa tabela e lista-os na entrega.

- **[assumido] Máscara predefinida:** quem não escolher nenhuma fica com a primeira da lista, para todos poderem ser bandidos.
- **[assumido] Pôr a máscara:** usa-se uma tecla própria, reatribuível em **Teclas**. Demora cerca de 2 segundos e é interrompido por dano. Um civil que tente uma ação proibida vê um aviso com essa tecla.
- **[assumido] Fim do estado de procurado:** acaba ao vender, morrer, ser detido ou sair da cidade.
- **[assumido] Reputação:** é um valor novo no perfil, começa em 0 e vê-se no inventário. Ferir um civil tira 5 pontos, no máximo uma vez por minuto e por vítima. Matá-lo tira 25. Conta só civis sem máscara. Nesta fase não tem outras consequências nem forma de subir.
- **[assumido] Vagas da polícia:** o lobby é local e não sabe quem está na cidade, por isso a vaga decide-se no servidor, à entrada e já contando quem entra. Se não houver, o jogador entra como civil, com o aviso «Police is full». Quem já é polícia mantém o lugar se a cidade esvaziar. A vaga liberta-se quando ele sai.
- **[assumido] Equipamento do polícia:** começa com o que levar e não pode pôr a máscara.
- **[assumido] Valor da detenção:** o saque conta pelo preço de venda, as notas pelo valor facial e o resto pelo preço normal de loja. A pouch e os itens que o detido conserva não contam, para dois amigos não ganharem dinheiro a repetir detenções. Sem nada apreendido, não há pagamento. A percentagem fica numa constante.
- **[assumido] Salário:** conta só o tempo como polícia dentro da Bahia e acumula entre visitas. O servidor deixa de contar ao fim de 5 minutos sem atividade, para ninguém receber parado. O valor e o intervalo ficam numa tabela.
- **[assumido] Itens legais na detenção:** são os consumíveis vendidos na loja legal. Armas, munições, utilitários, loot e artigos do black market são sempre apreendidos, também as armas verdes e azuis. O detido conserva a mochila e o colete se forem verdes ou azuis. Se perder a mochila, fica com os consumíveis que couberem nos bolsos. Corrige o aviso atual, que diz que o equipamento fica com ele.
- **[assumido] Saldo:** os créditos da conta não se perdem. As notas apanhadas como item perdem-se.
- **[assumido] Modelos de pouch:** já existem três, com 2, 4 e 6 espaços. A inicial é a vermelha, de 4. A dourada, de 6, vende-se no black market por 25 000. A roxa, de 2, deixa de aparecer no saque. A pouch equipada e o seu conteúdo não podem ser saqueados nem apreendidos.
- **[assumido] Sair da Bahia:** a saída é o cais, para todos os papéis e também sem loot. Ficar na zona 2 segundos vende o loot, se houver, e abre o mapa-mundo com o resto do inventário intacto. A tecla atual de abandonar a visita passa a contar como morte. Se a ligação falhar com o jogo aberto, recupera-se o estado da entrada.
- **[assumido] Knock:** quem tem seringa ou esquadra mantém as regras atuais. A perda só acontece na morte.
- **[assumido] Bica:** é gratuito e volta sempre a estar disponível no lobby.
- **[assumido] Nome do lobby:** provisório, `Southgate`, «Porta Sul» em português.
- **[assumido] Utilitários:** mantêm o tempo de recuperação atual.
- **[assumido] Restantes artigos:** Fonte, Conserva e Escuta na loja legal. Norteiro no black market.

### Preços iniciais [assumido]

Mantém os preços atuais de mochilas, coletes e consumíveis de `ShadyportTradeRules.h`. O kit médico custa 350 no código e 9 350 em `Docs/Economia.md`. Vale o código. Corrige o documento.

| Arma | Verde | Azul | Roxo | Vermelho | Dourado |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ember | 1 500 | 3 000 | 6 000 | 12 000 | 24 000 |
| Anchor | 2 000 | 4 000 | 8 000 | 16 000 | 32 000 |
| Northwind, Riptide | 3 500 | 7 000 | 14 000 | 28 000 | 56 000 |
| Brine, Basalt | 4 000 | 8 000 | 16 000 | 32 000 | 64 000 |
| Breaker, Dune | – | – | 18 000 | 36 000 | 72 000 |
| Crag | – | – | – | 50 000 | 100 000 |

Cada pilha completa de munições custa 200. Cada utilitário custa 1 500.

## O que já existe

Confirma estas referências antes de as usares, porque há trabalho em curso nestes ficheiros.

- **Raridades:** `ERarity` e `LowestRarity` em `Gameplay/ShadyportFieldGrid.h/.cpp`. Há listas repetidas de nomes e cores em `UI/ShadyportFieldInventoryUI.cpp`, `UI/ShadyportAdminMenu.cpp` e `UI/ShadyportTradeUI.cpp`. Esta última só tem cinco níveis e não inclui o vermelho.
- **Cartas das armas:** `T_Weapon_<Nome>_<número>`, em que o número é o valor da raridade.
- **Inventário oferecido:** `BeginField` em `Gameplay/ShadyportFieldInventory.cpp` dá hoje utilitários a todos e as oito armas a quem não é civil, também na Bahia. `ShadyportAlpha::Equips` só cobre as salas Alpha e o Pátio a solo com `Kit`. Não o uses como única condição para reconhecer a Zona de Testes.
- **Compras e perfil:** `ShadyportTradeRules.h`, `ShadyportTrade.cpp` e `FBase` em `ShadyportBase.cpp`. O ficheiro `Saved/SaveGames/Base-v1.txt` guarda saldo, mochila, colete e consumíveis. Não guarda armas, raridades nem posições na grelha.
- **Itens pessoais:** `bPersonal` protege hoje as compras na morte, em `ClearFieldLoot`.
- **Máscara:** não existe no Shadyport. Também não há nenhuma no catálogo do projeto local `../humanoit`, que para a cabeça só tem o gorro `beanie`.
- **Visual da personagem:** `ShadyportStreet` em `Visuals/Characters/`, com o editor em `ShadyportGalleryStreet.cpp`. Guarda-se em `Saved/Rua.ini` e já é enviado ao servidor e aos outros jogadores. As personagens vêm do Humanoit, com cabelos e barbas presos ao osso `head`. Ver `Assets/Personagens/Modelos/Rua/README.md`.
- **Pacote Windows:** hoje não inclui estas personagens, por causa da licença dos recursos. As máscaras do mesmo pacote têm a mesma limitação. Regista-o na entrega e não o contornes.
- **Perfil:** `Thief`, `Police` ou `Civil` é fixado à entrada, em `EProfile`. Passa a poder mudar durante a visita, decidido pelo servidor e replicado.
- **Reputação e salário:** não existem. As detenções pagam hoje 450 fixos. Troca esse valor pela percentagem.
- **Munições:** outra sessão já pôs a recarga a gastar munições da mochila, com `TakeFieldAmmo` e `SyncMagazines`, e `RestockFieldAmmo` para os testes. Não o refaças. Confirma que funciona e completa só o que faltar.
- **Civil:** as restrições estão espalhadas por `ShadyportCharacter.cpp`, `ShadyportCombat.cpp`, `ShadyportCaldeira.cpp`, `ShadyportFieldInventory.cpp`, `ShadyportSquad.cpp` e `ShadyportTrade.cpp`.
- **Página de loja:** `UI/ShadyportStore.h`, já na linguagem do menu Tambor. Reutiliza-a nas duas lojas.
- **Mapa-mundo:** `UI/ShadyportWorldMap.h/.cpp`, com a Bahia e a base. Falta-lhe o lobby.
- **Cinemática atual:** `UI/ShadyportFicha.h/.cpp`, um filme com um ladrão fichado na esquadra, onde também se escreve o nome.
- **Pouch:** já existe, feita por outra sessão a 19 de dezembro. Equipa-se, guarda objetos de uma célula e conserva-os na morte. Não a refaças. O código está em `FitsPouch`, `CanPouch` e `PouchSpaces` (`ShadyportFieldGrid.*`) e em `MoveToFieldPouch`, `ClearFieldLoot` e `SellFieldPouch` (`ShadyportFieldInventory.cpp`). O resumo está em `Assets/Equipamento/Pouch/Icones2D/HANDOFF.md`. A mesma sessão já pôs na raiz, com testes a solo e em rede, a restrição a consumíveis, o uso a partir da pouch (`FieldCarried`), os kits de duas células num só espaço e a perda na morte dos consumíveis que estejam fora dela. Confirma que as três cópias têm esta versão antes de lançares as frentes. Ficam para ti os limites por raridade da tabela **Pouch**, gravá-la no perfil e dá-la ao jogador novo.
- **Lobby:** não existe.

## Etapas

Descrevem o que se entrega e quando está pronto. A ordem de execução é a das frentes, acima.

### 0 · Preparação
Lê `Docs/Economia.md`, `Docs/BaiaAberta.md`, `Docs/Identidade/Entrada.md` e `Docs/Identidade/Menu.md`. Vê `git status`, as sessões ativas e `python Tools/Copia.py estado`. Precisas das três cópias: se alguma estiver ocupada por trabalho ativo, avisa o jogador de imediato e junta as frentes nas que houver.

A pasta da raiz tem trabalho por commitar e a `main` local pode estar atrás de `origin/main`. Integra primeiro o remoto, com cópia de segurança em `output/`, sem perder nenhum dos lados. Se outra sessão estiver a alterar um ficheiro de que precisas, combina a ordem com ela. Não desfaças nem incluas nos teus commits trabalho alheio.

### 1 · Remover o cinzento
Fica com A2 e A3. É a primeira entrega da cópia 1.

- Os itens cinzentos passam a verdes e o kit de reparação passa a azul. As restantes raridades mantêm a cor.
- Conserva os valores numéricos existentes, com `Uncommon = 1` como mínimo, para as cartas e os dados continuarem certos. Qualquer raridade 0 lida ou recebida passa a 1.
- Usa uma única fonte para nomes e cores em todos os ecrãs.
- Os coletes Lota e Barra continuam a precisar de quatro placas.
- Retira do jogo as cartas `_0` depois de confirmares que nada as usa.

**Aceite quando:** nenhum ecrã, item, saque ou entrada do Menu de Administrador mostra cinzento ou «Common».

### 2 · Perfil, pouch e morte
- Cria um formato de perfil novo, com versão, e limpa o antigo no primeiro arranque. O novo guarda saldo, inventário, equipamento, raridades, quantidades, posições, pouch, arrumação da casa, posse da casa e se a chegada já foi vista.
- O que o jogador leva passa entre lobby, Bahia e casa, e mantém-se ao fechar o jogo fora da Bahia.
- Na Bahia manda o servidor. O perfil é atualizado na entrada, na venda, na saída e na morte. Grava de forma atómica, sem duplicar nem perder itens.
- Aplica as regras da tabela **Pouch**. A2 trata das regras, no servidor, e A3 do inventário: pontos e básicos ocupados, espaços recusados durante o arrasto e um aviso com o motivo da recusa. Os limites valem também ao juntar pilhas e ao trocar de pouch. Uma troca que não respeite a nova pouch é recusada, sem perder nada.
- Atualiza as descrições das três pouches, que hoje só dizem quantos itens protegem.
- As compras deixam de estar protegidas na morte e passam a poder entrar na pouch. O que se perde fica na caixa do jogador caído, uma só vez, e os outros podem levá-lo.
- Tira o inventário oferecido da Bahia e conserva-o na Zona de Testes e nas salas Alpha.
- Verifica que a recarga gasta munições do calibre certo, incluindo recargas parciais, interrompidas e cartucho a cartucho. O HUD mostra o que resta. Acrescenta ao inventário predefinido dos testes munições para as armas que ele oferece.
- Os recipientes da Bahia têm hoje conteúdo fixo, com uma mochila dourada Calafate em vários deles. Troca-o por um sorteio por raridade, com o dourado muito raro, para a loja fazer sentido. Regista as probabilidades numa tabela.

**Aceite quando:** com dois clientes, um jogador morre, perde tudo menos a pouch, o outro recolhe a caixa e nenhum item aparece duplicado depois de ambos reiniciarem o jogo. Os testes cobrem cada linha da tabela **Pouch** no limite e um item acima dele, a recusa de dinheiro, seda, armas e utilitários, e o uso de um consumível, uma recarga e a reanimação em knock com a seringa, sempre a partir da pouch. O item gasto sai da pouch uma só vez. Se `Tests/field_inventory.py --pouch` ou `Tests/AlphaNet.ps1` ainda guardarem dinheiro ou seda na pouch, passa-os a consumíveis.

### 3 · Máscara, bandido e polícia
- Implementa a passagem de civil a bandido no servidor, com uma máscara e um gesto provisórios. Testa primeiro as regras.
- Acrescenta a máscara como campo do visual, com uma lista pronta a receber as máscaras finais. Visuais já guardados continuam válidos.
- Na Bahia, o campo só diz qual é a máscara. Se está posta ou não é um estado da visita, guardado no servidor.
- Acrescenta a reputação, o salário da polícia, o limite de vagas e a nova regra de detenção, com a percentagem calculada no servidor antes de retirar os itens.
- Um civil pode ter a arma na mão, mas não dispara nem aponta a outros jogadores com efeito. O servidor recusa o disparo, não basta esconder o botão.
- Revê cada regra que hoje depende do perfil: dano, loot, denúncias, detenções, esquadras, guildas, nametags e HUD.
- Quem está longe ou entra a meio da partida vê corretamente quem tem máscara.

**Aceite quando:** com três clientes, um civil armado não consegue disparar, põe a máscara e passa a conseguir, os outros dois veem a mudança e o polícia detém-no depois de um crime. O detido fica com a pouch e os itens legais. Ao sair e voltar à cidade, entra como civil. Um teste com o relógio acelerado confirma que o salário é pago uma só vez por cada 30 minutos. O polícia recebe 20% do valor apreendido, uma só vez. Com a vaga ocupada, um segundo alistado entra como civil e vê o aviso.

### 4 · Lobby, loja legal e viagem
- Cria o nível do lobby com formas provisórias e escala certa: ponto de chegada, loja, vendedor, esquadra da polícia, lugar do Bica e estradas até às bordas.
- **E** no balcão da esquadra alista o jogador na polícia. Repetir anula. O HUD mostra que está alistado.
- **E** junto de Ksum Nole abre a loja. Mostra saldo, preço, raridade e espaço livre. A compra só desconta se o artigo couber.
- Na primeira conversa, ele entrega o Bica.
- Ao chegar à borda de carro, abre o mapa-mundo. Cancelar devolve o jogador ao lobby, virado para dentro.
- Acrescenta o lobby ao mapa-mundo. A casa aparece trancada, com o preço.
- O menu principal passa a entrar no lobby, ou em casa para quem a tem. Mantém os acessos diretos de desenvolvimento e de testes. As entradas pelas guildas usam o mesmo perfil e inventário.

**Aceite quando:** um perfil novo consegue comprar uma arma verde, pegar no Bica, chegar à Bahia, vender loot e voltar ao lobby com o saldo certo, sem consola.

### 5 · Casa e black market
- Compra-se no mapa-mundo, com confirmação. Desconta 100 000 uma só vez.
- A casa é um espaço pequeno onde se anda a pé, com saída para o mapa, lugar do carro, arrumação de 60 células e computador.
- **E** no computador abre o black market, com a página de loja existente e o catálogo indicado acima. O desconto calcula-se a partir do preço legal, sem uma segunda tabela.

**Aceite quando:** sem casa não há forma de abrir o black market, e com casa as compras podem ir para o inventário ou para a arrumação e continuam lá depois de reiniciar.

### 6 · Criação da personagem e chegada
**Fora do enxame.** Os três primeiros pontos são do pedido `Docs/Futuro/Prompt-Cinematica-Chegada.md` e servem só de contexto. A escolha da máscara no editor fica com B3.

- Reutiliza o Vestuário e as personagens de rua aprovadas para criar o civil e escolher o nome, com as regras de nome atuais.
- Faz a chegada à cidade em tempo real no Unreal, com a personagem que o jogador criou. Dura 20 a 30 segundos, pode saltar-se e termina no lobby, sem ecrã de menu pelo meio.
- A Ficha na esquadra deixa de correr na primeira entrada. Conserva os ficheiros e o código para uso futuro.
- Ksum Nole é uma personagem original e de ficção. Não lhe dês a cara, a voz nem marcas de uma pessoa real.

**Paragem obrigatória:** antes do acabamento, mostra ao jogador uma preview com cinco propostas para o lobby e o vendedor. Espera pela aprovação. As etapas 1 a 5 não dependem dela.

**Versão B, da frente D6.** É um estudo independente para o jogador comparar com a versão A e escolher. Mostra a mesma história, a personagem criada pelo jogador a chegar à cidade, com realização própria: enquadramentos, ritmo, luz e transições diferentes.

- Dura 20 a 30 segundos, é feita com a cena em tempo real do Unreal e usa uma das personagens de rua aprovadas como exemplo. Não uses vídeo gerado por IA.
- Passa pela viagem ou chegada, pelo momento em que o jogador escreve o nome, pela fotografia do documento e por um plano próximo da cara. Termina à entrada da cidade, pronta para passar ao jogo.
- Parte do mocap do GASP para o corpo inteiro e cumpre as amplitudes do `AGENTS.md`.
- Não a ligues ao menu, ao código nem aos mapas do jogo, e não a incluas nos commits. O orquestrador também não a integra. Só se implementa se o jogador a escolher.

**Aceite quando:** há um MP4 renderizado no Unreal, uma preview para o ver e a cena editável para o repetir. Se não houver tempo, entrega os planos já renderizados e o guião em imagens, marcados como provisórios.

### 7 · Máscara final e animação
- As máscaras são assets do Humanoit fornecidos ou escolhidos pelo jogador. **Não inventes nenhuma por tua conta.** Enquanto não existirem, mantém a provisória e deixa esta etapa pendente.
- Importa-as como malhas separadas, presas ao osso `head`, pelo mesmo caminho dos cabelos e das barbas. Acompanham os morphs do rosto.
- No editor da personagem, mostra-as numa secção própria, com miniaturas e pré-visualização no rosto.
- Ajusta-as a todos os rostos, cabelos e barbas disponíveis e aos corpos Lean e Slim. Esconde o cabelo ou a barba quando a máscara os cobre. Nada pode atravessar a malha.
- Anima o gesto de pôr a máscara depois de aprovada a direção. As mãos tocam mesmo na máscara, a arma é guardada antes e volta no fim. Deve funcionar parado e a andar.
- Verifica amplitudes, contactos e pele fotograma a fotograma, e a vista do jogador e de um observador.

**Paragem obrigatória:** mostra ao jogador uma preview com cinco propostas para o gesto, com a máscara real, e espera pela aprovação.

### 8 · Fecho
- Textos em inglês no código, com tradução em `ShadyportPortuguese.inl`. Corre `python Tests/idiomas.py`.
- Garante que todos os artigos e o Bica aparecem no Menu de Administrador, e que aí se pode pôr a máscara e mudar de papel para testar.
- Adapta os testes que compravam na Casa da Maré ou contavam com armas oferecidas na Bahia. Não os apagues para os pôr a passar.
- Acrescenta testes para preços e catálogos, compra sem saldo ou sem espaço, pouch, morte, detenção, fecho do jogo na Bahia, máscara, reputação, salário, percentagem da detenção, vagas da polícia, munições, perfil danificado, limpeza do perfil antigo e mudança de nível.
- Confirma com dois clientes a Bahia e confirma que a Zona de Testes continua a dar o inventário completo.
- Atualiza `Docs/Economia.md`, `Docs/BaiaAberta.md`, `Docs/Identidade/Entrada.md` e a lista de mapas e destinos do `AGENTS.md`.

## Fora do âmbito

Dano por raridade, lobby partilhado, efeitos da reputação, outras casas, stock rotativo, venda de armas usadas, contas online e proteção contra edição do ficheiro local. Não acrescentes nada disto. Regista o que for necessário para mais tarde.

## Entrega

Começa por uma tabela com as etapas e o estado de cada uma: validada, por validar ou por fazer. Por cada etapa, diz o que se pode experimentar e como, que testes correram e com que resultado, e o que ficou por verificar. No fim, junta a lista dos pontos **[assumido]** para o jogador confirmar. Liberta as cópias, confirma que nenhuma sessão ou Unreal que lançaste ficou aberto e guarda em `output/enxame-1219/continuar.md` o que falta, para a sessão seguinte. Não lances nenhuma versão para os testers.
