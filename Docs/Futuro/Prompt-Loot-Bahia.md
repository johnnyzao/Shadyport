# Prompt · Loot, assaltos e missões na Bahia

Abre uma sessão nova do Codex na raiz do Shadyport e cola tudo o que está abaixo da linha. Os pontos marcados **[assumido]** ainda não foram decididos pelo jogador. Apaga ou muda o que não quiseres antes de colar.

---

Implementa no Shadyport o sistema de loot da Bahia: sítios para assaltar, recipientes para abrir, ferramentas, alarmes, missões e o valor de tudo isto na economia. Usa nomes, formas e regras próprias.

## O que o jogador deve conseguir fazer

1. Entra num servidor e abre o mapa. Vê sítios para assaltar, com o risco e a ferramenta que cada um pede, e as missões disponíveis.
2. Começa por uma casa ou uma mercearia. Entra por uma porta a sério, abre gavetas, armários e um cofre pequeno, e escolhe o que cabe na mochila.
3. Encontra uma ferramenta, uma chave ou um cartão que lhe abre um sítio melhor.
4. Faz disparar um alarme. Os polícias do servidor recebem o aviso e ele tem de fugir.
5. Vende no cais, melhora o equipamento e tenta a joalharia, o hospital, a esquadra e o banco.

**O ciclo:** sítio fácil → ferramenta ou informação → sítio difícil → fuga → venda no cais.

## Decisões do jogador

- **O mapa fica como está.** A Bahia continua geométrica e sem texturas. Não mexas em ruas, relevo, água, pontes, entradas dos jogadores nem iluminação, e não faças acabamento artístico da cidade.
- **Os interiores são salas reais dentro da cidade**, em blocos simples, com portas e sem ecrã de carregamento. Os outros jogadores e a polícia entram atrás do ladrão.
- **Os recipientes são planeados já.** Todos ficam jogáveis em formas simples feitas no Blender, com conceito 2D e ficha. O **Tripo só entra depois de o jogador aprovar os conceitos**, porque gasta créditos dele.
- **Saquear é abrir um inventário e escolher.** O jogador abre o armário, o cofre ou a gaveta, vê o que está lá dentro ao lado da sua mochila e **clica no que quer levar**. O objeto passa para a mochila dele. O resto fica no recipiente, para ele ou para outro jogador. Vale para todos os recipientes deste documento. Nada entra sozinho na mochila.
- **Não há NPCs.** Nem lojistas, nem guardas, nem clientes, nem quem dê missões. As únicas pessoas na cidade são jogadores. As missões aceitam-se no mapa ou num quadro, e as entregas fazem-se em caixas e cacifos.
- **A defesa faz-se com alarmes, câmaras, tempo e avisos aos jogadores polícias.**

### Autorizações para esta execução

- Podes usar até **6 sessões em simultâneo**, contigo incluído. Substitui, só aqui, o limite de dois especialistas do `AGENTS.md` e das instruções globais.
- Autorizo o Astra 6.3 (`gpt-6.3-astra`) para os conceitos, as previews e o som deste trabalho, sem novo pedido.
- Não gastes créditos do Tripo, do ElevenLabs nem de outro serviço pago. Prepara os pedidos e deixa-os prontos.
- O resto do `AGENTS.md` mantém-se: trabalho na `main`, sem branches nem stashes, três cópias fixas, `Tools/Compilar.ps1` e `Tools/Testar.py`.

## Outras sessões

Este trabalho é independente do que está em `Docs/Futuro/Prompt-Lobby-Loja-BlackMarket.md` (lobby, loja, casa, máscara e perfil). Não o implementes nem esperes por ele. Os dois mexem em ficheiros próximos, por isso:

- No arranque, vê que sessões estão ativas, `git status`, `git log main..origin/main` e `python Tools/Copia.py estado`. Se a `main` local estiver atrás do remoto, integra primeiro, com cópia de segurança em `output/`, sem perder trabalho de ninguém.
- Põe quase tudo em **ficheiros novos**, em `Source/Shadyport/Gameplay/Heists/`. Nos ficheiros existentes, faz só ligações pequenas. Se outra sessão estiver a alterar um deles, combina a ordem com ela e continua noutra parte.
- Concentra numa só função a pergunta «este jogador pode roubar?». Hoje a resposta é o perfil `Thief`. Se a máscara já estiver integrada, passa a ser o bandido com a máscara posta. O resto do código não precisa de saber qual das regras está em vigor.
- O mesmo vale para a loja, o saldo e o perfil: usa o que existir na `main` quando chegares lá. Não cries uma segunda loja nem um segundo perfil.
- Se o sorteio dos recipientes já tiver sido feito pela outra sessão, aproveita-o como base e alarga-o.

## O que já existe

Confirma estas referências antes de as usares.

- **Recipientes:** `Gameplay/ShadyportFieldCache.*` tem cinco tipos (`House`, `Locker`, `Crate`, `Safe`, `Person`), representados por cubos. Abrem com **E** e mostram uma grelha.
- **Conteúdo:** `SpawnFieldCaches` em `Gameplay/ShadyportFieldInventory.cpp` cria dez caixas na rua e três recipientes junto às lojas. O conteúdo é **fixo e não se repõe**.
- **Posições das caixas:** `LootSites` em `Gameplay/ShadyportBahia.h`. As entradas têm de ficar a pelo menos 75 m delas.
- **Lojas assaltáveis:** só a `FABRIC SHOP` e a `JEWELRY STORE`, em `Raids` de `Gameplay/ShadyportCity.h`. São balcões sem sala, que metem logo um item na mochila com **E**. Repõem-se ao fim de 60 segundos (`RefillAt` em `Gameplay/ShadyportTrade.cpp`). `Gameplay/ShadyportPort.cpp` desenha-os. Passam a ter recipientes onde se escolhe.
- **Banco:** `Vault`, `Card` e a cifra de três símbolos estão em `ShadyportCity.*`. Na Bahia essa missão está **desativada**. O mesmo código serve a TestZone, onde tem de continuar a funcionar. O balcão civil do banco continua ativo.
- **Saque vendável:** `Silk` (450), `Watch` (950) e `Cash` (1 por nota), em `ShadyportFieldGrid.*`. Há também contadores antigos `Cloth` e `Watches` no jogador. `IsValuable`, `FieldLootValue` e `SellFieldPouch` decidem o que se vende no cais.
- **Inventário:** a mochila do jogador e cada recipiente têm a sua própria grelha, e já se passam objetos entre as duas. Reutiliza esse ecrã (`UI/ShadyportFieldInventoryUI.*` e `UI/ShadyportFieldInventoryInput.cpp`) e **não mudes o espaço da mochila**.
- **Números dos itens:** 1–20 comércio, 32 em diante armas, 64–67 saque, 70–76 utilitários, 80–84 munições, 85–87 pouch. Usa um intervalo livre a partir de 100.
- **Procurado e denúncias:** `bWanted`, `Report` e `ReportUntil`. Uma denúncia marca uma posição fixa durante 30 segundos.
- **Edifícios:** são fachadas sem interior, geradas por `Tools/foz*.py` e `Tools/build_baia.py`, que apaga e volta a criar os atores com a marca `ShadyportGenerated`.
- **Testes:** `Tests/check.ps1`, `Tests/economia.py`, `Tests/field_inventory.py`, `Tests/baia_aberta.py` e `Tests/idiomas.py`.

## Sítios para assaltar

Os nomes em inglês são os que o jogador vê. Os valores são o total médio de um assalto completo, em créditos. **[assumido]** Todos os valores, tempos e quantidades são de ensaio e ficam numa única tabela.

| Nível | Sítio | Quantos | O que lá está | Precisa de | Alarme | Valor médio | Volta em |
| --- | --- | ---: | --- | --- | --- | ---: | ---: |
| 1 | **Rua** · caixotes, cacifos e multibancos | 10 + 4 | As caixas atuais e quatro multibancos | Nada. Pé de cabra nos multibancos | Só multibancos | 300–900 | 6 min |
| 1 | **Small House** | 6 | Gavetas, roupeiro, cozinha e mealheiro | Porta aberta ou gazua | Silencioso, 1 em 3 | 1 200 | 10 min |
| 1 | **Corner Store** | 3 | Caixa registadora, prateleiras e cofre atrás do balcão | Nada. Chave para o cofre | Sensor, 20 s depois do primeiro roubo | 1 500 | 8 min |
| 1 | **Gas Station** | 2 | Caixa registadora, expositor, oficina com ferramentas | Nada. Pé de cabra na oficina | Sensor | 1 300 | 8 min |
| 2 | **Townhouse** | 3 | Escritório com cofre de parede escondido, quarto com joias | Gazua | Painel: 30 s para o desligar | 3 500 | 15 min |
| 2 | **Fabric Shop** (a atual) | 1 | Rolos de seda, caixa e armazém | Nada. Gazua no armazém | Sensor | 2 500 | 10 min |
| 2 | **Electronics Store** | 1 | Vitrinas, armário de telemóveis, servidor das câmaras | Pé de cabra | Vidro | 3 800 | 12 min |
| 2 | **Pawn Shop** | 1 | Objetos sorteados de todos os níveis e armário de armas | Gazua ou chave | Sensor | 4 000 | 15 min |
| 3 | **Hospital** | 1 | Farmácia, gabinetes, bloco operatório e arquivo | Cartão médico | Silencioso na farmácia | 6 000 | 20 min |
| 3 | **Jewelry Store** (a atual) | 1 | Vitrinas rápidas e cofre nas traseiras | Pé de cabra, broca no cofre | Sonoro, logo no primeiro vidro | 8 000 | 20 min |
| 3 | **Dock Warehouse** | 1 | Contentores, paletes e escritório do despacho | Pé de cabra, código do dia | Câmaras | 7 000 | 20 min |
| 3 | **Marina Yacht** | 1 | Camarotes, bar e cofre do dono | Gazua, broca | Silencioso | 7 500 | 25 min |
| 4 | **Police Station** | 1 | Sala de provas, cacifos e armaria | Cartão da polícia | Sonoro e aviso imediato | 12 000 | 35 min |
| 4 | **Bay Bank** | 1 | Caixas, cofres de aluguer e casa-forte | Cartão do banco, broca | Silencioso, depois sonoro | 30 000 | 45 min |

Cada sítio tem de ter a sua decisão, para não serem todos a mesma sala com outro nome:

- **Small House:** pode estar vazia. Pela janela vê-se se já foi assaltada.
- **Corner Store:** levar a caixa e sair logo, ou arriscar mais tempo pelo cofre.
- **Townhouse:** procurar o painel e desligar o alarme, ou fugir com o que der em 30 segundos.
- **Electronics Store:** desligar o servidor das câmaras apaga também as câmaras dos sítios vizinhos durante 3 minutos.
- **Hospital:** entra-se livremente pela receção, sem ser procurado. O crime só começa ao passar a porta reservada. Dá sobretudo material médico, que serve para usar ou vender.
- **Jewelry Store:** rápida e barulhenta. Cada vitrina partida mostra o que tem para levar e faz mais ruído. O cofre obriga a ficar.
- **Dock Warehouse:** a carga valiosa é grande e vai na bagageira. Vale a pena levar carro.
- **Police Station:** está no território dos adversários. A sala de provas contém parte do saque apreendido nas detenções dessa sessão.
- **Bay Bank:** feito a pensar em três pessoas, mas possível para uma. Descreve-se abaixo.

### O banco, por fases

1. **Preparar:** obter o cartão do banco e uma broca. O cartão aparece no hospital, na Townhouse e numa missão.
2. **Entrar:** pela porta principal, com alarme ao fim de 30 segundos, ou pelas traseiras com o cartão, com mais 60 segundos de silêncio.
3. **Átrio:** caixas registadoras e 12 cofres de aluguer, abertos um a um com gazua.
4. **Casa-forte:** a cifra de três símbolos que já existe abre a grade. A broca demora 90 segundos, pode encravar duas vezes e avisa com som e luz.
5. **Saída:** o ouro é pesado. Quem o leva na mão não corre e não dispara. Precisa de um carro ou de várias viagens.

O balcão do civil funciona sempre, menos durante o alarme. Ninguém fica preso dentro do banco quando ele volta a fechar.

## Recipientes e peças dos interiores

Esta é a lista para o design. Cada peça tem **ficha** (medidas, partes móveis, pivot, colisão e triângulos), **conceito 2D** e **versão em blocos jogável**. Os estados são fechado, a abrir, aberto, vazio e, quando fizer sentido, partido. O estado vê-se à distância, sem texto.

| Peça | Grelha | Abrir | Com quê | Ruído | Onde |
| --- | ---: | ---: | --- | --- | --- |
| Gaveteiro | 4 | 1 s | Mãos | Baixo | Casas, hospital |
| Mesa de cabeceira | 2 | 1 s | Mãos | Baixo | Casas, iate |
| Roupeiro de duas portas | 8 | 2 s | Mãos | Baixo | Casas, iate |
| Armário de cozinha | 4 | 1 s | Mãos | Baixo | Casas, iate |
| Frigorífico | 4 | 1 s | Mãos | Baixo | Casas, mercearia |
| Estante de livros | 4 | 2 s | Mãos | Baixo | Casas. Pode esconder o cofre de parede |
| Quadro com cofre de parede | 6 | 25 s | Gazua ou chave | Médio | Townhouse, iate |
| Cofre pequeno | 6 | 20 s | Gazua ou chave | Médio | Casas, lojas |
| Cofre grande | 12 | 60 s | Broca | Alto | Joalharia, casa de penhores |
| Caixa registadora | 2 | 3 s | Mãos | Médio | Lojas, banco |
| Prateleira de loja | 6 | 2 s | Mãos | Baixo | Mercearia, bomba |
| Vitrina de vidro | 2 | 1 s | Pé de cabra | Alto | Joalharia, eletrónica |
| Balcão de joalharia | 4 | 2 s | Pé de cabra | Alto | Joalharia |
| Multibanco | 4 | 25 s | Pé de cabra | Alto | Rua |
| Cacifo metálico | 6 | 4 s | Gazua | Médio | Esquadra, hospital, armazém |
| Arquivador | 4 | 2 s | Mãos | Baixo | Escritórios, hospital |
| Secretária com gaveta trancada | 4 | 5 s | Gazua | Baixo | Escritórios |
| Armário de farmácia | 8 | 6 s | Cartão médico ou pé de cabra | Baixo ou alto | Hospital |
| Carrinho de enfermagem | 4 | 1 s | Mãos | Baixo | Hospital |
| Caixa de provas | 6 | 3 s | Mãos | Baixo | Esquadra |
| Armário de armas | 8 | 30 s | Cartão da polícia ou broca | Alto | Esquadra, casa de penhores |
| Caixote de madeira | 12 | 4 s | Pé de cabra | Médio | Armazém, rua |
| Contentor marítimo | 30 | 10 s | Código do dia ou broca | Alto | Armazém |
| Parede de 12 cofres de aluguer | 2 cada | 4 s cada | Gazua | Médio | Banco |
| Porta da casa-forte | – | 90 s | Broca | Alto | Banco |
| Carrinho de ouro | 12 | 2 s | Mãos | Baixo | Banco |

**Peças que não guardam nada, mas fazem falta:** porta simples, porta trancada, porta com leitor de cartão, janela que se parte, grade, painel de alarme, sirene, câmara, servidor das câmaras, sensor de alarme, balcão, cama, sofá, mesa, cama de hospital e quadro de missões.

Constrói um **kit** e não peças soltas: mesma grelha de 10 cm, mesmas dobradiças, puxadores e fechaduras. Orçamento de 2 a 10 mil triângulos no modelo final. Guarda fontes em `Assets/Ambientes/Interiores/<Peca>/` e importa para `/Game/Shadyport/Ambientes/Interiores/`. Cada uma aparece no Menu de Administrador.

## Saque

**[assumido]** Cerca de 30 itens novos. O tamanho na mochila é parte da decisão: um item grande tem de valer a viagem.

| Raridade | Itens | Espaço | Valor |
| --- | --- | --- | ---: |
| Verde | Talheres de prata, rádio, garrafa de licor, tabaco, perfume, seda | 1–2 | 60–450 |
| Azul | Telemóvel, câmara fotográfica, anel, consola, caixa de medicamentos | 1–2 | 450–800 |
| Roxo | Relógio, colar, portátil, moedas antigas, material cirúrgico, documentos | 1–4 | 900–2 200 |
| Vermelho | Diamantes, quadro, estatueta, servidor, caixa de antibióticos | 1–6 | 2 500–5 000 |
| Dourado | Barra de ouro, violino antigo, coroa da Bahia | 2–6 | 6 000–15 000 |

- Seda e relógio mantêm os valores atuais. Converte os contadores antigos `Cloth` e `Watches` para a grelha, se isso não partir o perfil nem os testes. Caso contrário, regista-o.
- Os sítios dão também dinheiro vivo, munições e consumíveis. **Armas** só na casa de penhores e na esquadra, e raramente.
- Deixa de haver mochilas douradas em caixas da rua.
- Há uma lista por tipo de recipiente e por nível do sítio. Cada recipiente sorteia o conteúdo no servidor quando o sítio se repõe. Um frigorífico nunca tem diamantes, salvo se for uma piada rara e intencional.
- Cada item tem ícone provisório legível a 64 px, peso visual claro na grelha e nome em inglês com tradução.

### Ferramentas e chaves

| Item | Espaço | Gasta-se | Onde se arranja |
| --- | ---: | --- | --- |
| Pé de cabra | 2 | Não | Bomba, armazém, caixotes |
| Gazua | 1 | Uma por fechadura, em pilhas de 5 | Casas, mercearia, caixotes |
| Broca | 4 | Três utilizações | Armazém, casa de penhores e missões |
| Chave de cofre | 1 | Sim. Diz de que sítio é | Gavetas de outros sítios |
| Cartão médico | 1 | Sim | Casas, gabinetes do hospital |
| Cartão da polícia | 1 | Sim | Hospital, missões |
| Cartão do banco | 1 | Sim | Townhouse, hospital, missões |
| Código do dia | – | Muda em cada reposição | Escritório do despacho |

**[assumido]** Pé de cabra, gazuas e broca entram no catálogo de compra que existir, por 400, 100 e 6 000. Todos os sítios de nível 1 se fazem sem ferramentas, para ninguém ficar bloqueado a zeros.

## Regras dos assaltos

- **Manda o servidor:** posição, linha de vista, ferramenta, tempo, sorteio e posse. O cliente só mostra.
- **Abrir demora.** Mantém-se **E**. Largar, levar dano ou afastar-se interrompe. O progresso das fechaduras recua devagar e o da broca fica guardado, porque trabalha sozinha depois de montada.
- **Abrir e escolher são dois passos.** Primeiro abre-se a porta, a fechadura ou o vidro, com o tempo da tabela. Depois aparece o inventário do recipiente ao lado da mochila. **Um clique** passa o objeto inteiro, com a pilha, e arrastar continua a servir para escolher a posição. Se não couber, fica onde está e o jogo diz porquê. Também se pode pôr objetos no recipiente.
- **Um recipiente aberto é de quem chegar.** Dois jogadores podem vê-lo ao mesmo tempo e nunca recebem o mesmo item.
- **Crime:** entrar numa casa ou loja não é crime. É crime abrir, partir, arrombar ou passar uma porta reservada. A partir daí o jogador fica procurado.
- **Alarme silencioso:** os polícias recebem o sítio ao fim de 15 segundos. O ladrão não ouve nada, mas vê uma luz no painel se olhar para ele.
- **Alarme sonoro:** ouve-se até 120 m e mostra logo o sítio no mapa dos polícias. Dura 90 segundos.
- **Câmaras:** se virem um crime, marcam a última posição do ladrão. Partem-se com um tiro.
- **Sem polícias ligados:** os tempos e alarmes funcionam na mesma. O alarme fecha as portas automáticas dos sítios de nível 3 e 4 ao fim de 60 segundos, que depois só abrem por dentro. Nunca prendem ninguém.
- **Polícia:** **E** no painel de um sítio em alarme, depois de o ladrão sair ou ser detido, fecha a ocorrência e paga **[assumido]** 200. Só uma vez por alarme e só se tiver havido crime de outro jogador. Uma detenção mantém os 450 atuais.
- **Civil:** pode entrar nos sítios e denunciar. Não abre recipientes.
- **Reposição:** só começa depois do último roubo e só acontece sem jogadores a menos de 80 m. Portas, vidros, alarmes e conteúdo voltam juntos. O sítio mostra no mapa se está pronto, assaltado ou em alarme.
- **Distância:** nenhum sítio fica tão perto de uma entrada que permita assaltar no segundo em que se nasce. Revê as entradas com a regra atual dos 75 m.
- **Morte, detenção e saída** seguem as regras que estiverem em vigor na `main`.

## Missões

**[assumido]** Uma missão pessoal ativa de cada vez, mais um acontecimento da cidade visível para todos. Aceitam-se numa página do mapa (**M**) ou nos quadros da cidade, sem tecla nova. A esquadra partilha o progresso e cada membro recebe a sua parte. O servidor oferece três à escolha, adequadas ao perfil e ao que o jogador leva. Quem cancela espera 2 minutos.

### Ladrão

| Missão | O que se faz | Prémio |
| --- | --- | ---: |
| **First Night** | Assaltar uma casa e vender no cais. É o tutorial | 500 e 3 gazuas |
| **Shopping List** | Trazer três itens indicados, de sítios diferentes | 1 500 |
| **Quiet Hands** | Limpar uma casa sem disparar o alarme | 1 200 |
| **Smash and Run** | Partir quatro vitrinas e sair da joalharia em 45 segundos | 2 500 |
| **Night Shift** | Tirar uma caixa de antibióticos do hospital sem ser visto por uma câmara | 3 000 e cartão da polícia |
| **The Wrong Painting** | Encontrar o quadro certo entre três casas, pela descrição | 2 800 |
| **Special Delivery** | Levar um contentor pequeno numa carrinha, sem amolgar a carga | 3 500 |
| **Lost Evidence** | Recuperar um saco na sala de provas da esquadra | 5 000 |
| **Inside Job** | Três passos que terminam com o cartão do banco | Cartão e 1 000 |
| **Captain's Safe** | Entrar no iate, abrir o cofre e sair pela Marina | 4 000 |

### Polícia

| Missão | O que se faz | Prémio |
| --- | --- | ---: |
| **Patrol** | Passar por quatro sítios marcados, a pé ou de carro | 600 |
| **Alarm Response** | Chegar a um alarme em menos de 60 segundos | 500 |
| **Recovered Goods** | Devolver saque apreendido à esquadra | 10% do valor |
| **Stakeout** | Guardar um sítio apontado como próximo alvo durante 3 minutos | 900 |

### Civil

| Missão | O que se faz | Prémio |
| --- | --- | ---: |
| **Bank Parcel** | A encomenda atual, do banco ao cais | 300 |
| **Pharmacy Run** | Levar medicamentos do hospital às caixas de entrega de duas casas | 500 |
| **Shop Restock** | Levar mercadoria do cais ao armazém de uma loja assaltada, que se repõe mais cedo | 600 |
| **Good Witness** | Denunciar um crime que acabe em detenção | 400 |

### Acontecimentos da cidade

Um a cada 12 a 15 minutos, anunciado 60 segundos antes.

- **Armoured Van:** uma carrinha parada com a porta encravada, num de cinco sítios. Broca de 60 segundos e 10 000 créditos.
- **Blackout:** as câmaras e os alarmes de uma zona ficam desligados durante 3 minutos.
- **Hot Goods:** uma categoria de saque vale mais 50% no cais durante 10 minutos.
- **Auction Night:** aparece um item dourado na casa de penhores e todos sabem.
- **Shipment:** chega um contentor ao armazém com o código escondido noutro ponto do mapa.

Cada missão tem de se poder acabar. Se o sítio estiver em reposição, escolhe outro. Se o objetivo desaparecer ou for destruído, termina sem castigo. O mesmo prémio nunca é pago duas vezes.

## Economia

**[assumido]** Metas para afinar a tabela:

| Jogador | Ganho por hora, já com perdas |
| --- | ---: |
| Novo, sozinho, sem ferramentas | 12 000–18 000 |
| Com mochila e ferramentas, sozinho | 25 000–35 000 |
| Esquadra de três, por pessoa | 30 000–45 000 |
| Polícia ativo | 12 000–20 000 |
| Civil ativo | 8 000–12 000 |

- Cria uma simulação sem Unreal, com semente fixa e pelo menos 10 000 assaltos por sítio. Mostra valor médio, pior e melhor décimo, ganho por minuto com viagem incluída, espaço ocupado e tempo até comprar cada mochila.
- Nenhum sítio pode render mais por minuto do que outro de risco superior. Se um de nível 1 for a melhor forma de ganhar dinheiro, a tabela está errada.
- A simulação usa as **mesmas tabelas** do jogo.
- Se os valores acima não respeitarem as metas, muda-os e explica a mudança. As metas mandam nos valores.

## Interiores na cidade

1. **Levantamento primeiro.** Propõe um local para cada sítio, distribuído por Porto, Gaia, Marina e cais, com coordenadas, área, acesso de carro, duas saídas e distância às entradas e ao cais. Mostra-o numa vista aérea da carta.
2. Usa espaço livre ou um edifício simples que já lá esteja. Se for preciso abrir uma fachada, retira só esse volume no gerador e põe uma casca com as mesmas medidas exteriores. A silhueta da cidade mantém-se.
3. Constrói as salas com módulos: parede, porta, janela, chão, teto e degrau. Corredores com pelo menos 1,5 m, portas com 1,2 m e teto com 3 m, para a câmara sobre o ombro caber nos dois lados.
4. Todos os sítios de nível 2 ou superior têm duas saídas.
5. As posições dos recipientes ficam numa tabela, com marcas no interior. Recriar a cidade com `build_baia.py` não pode apagar este trabalho.
6. `Baia.umap` só tem um dono de cada vez. Verifica que mais ninguém o está a alterar antes de o gravar.

## Organização do trabalho

Tu és o orquestrador: escreves os contratos, juntas, compilas a raiz, fazes os commits e respondes ao jogador. Abre as outras sessões com `codex exec`, em segundo plano, com um `pedido.md` completo em `output/loot-bahia/<frente>/`. Arranca primeiro uma e confirma que funciona.

| Frente | Missão | Dona de |
| --- | --- | --- |
| **L1 · Regras** | Sítios, recipientes, sorteio, ferramentas, alarmes e reposição. Regras puras, testáveis sem Unreal | Novos `Gameplay/Heists/*`, `ShadyportFieldCache.*` |
| **L2 · Missões** | Missões, acontecimentos, prémios e partilha na esquadra | Novos `Gameplay/Heists/Missions/*` |
| **L3 · Interface** | Mapa, missões, progresso de abertura, alarmes, ícones provisórios e Menu de Administrador | Novos `UI/ShadyportHeist*`, ligações na UI |
| **L4 · Peças e salas** | Fichas, kit em blocos, módulos, levantamento e montagem dos interiores | `Assets/Ambientes/Interiores/`, novos scripts em `Tools/`, `Baia.umap` |
| **L5 · Conceitos e testes** | Primeiro os conceitos 2D e a preview, com Astra em `low`. Depois a simulação e os testes de rede | `output/loot-bahia/`, novos ficheiros em `Tests/` |

- Cada ficheiro tem um só dono. As ligações em `ShadyportFieldGrid.*`, `ShadyportFieldInventory.cpp`, `ShadyportTrade.cpp`, `ShadyportCity.*`, `ShadyportPort.cpp` e `ShadyportPortuguese.inl` são tuas.
- Antes de lançares as frentes, escreve e compila os contratos: definição de sítio, de recipiente e de item, estado do alarme, «pode roubar?», acontecimentos que as missões ouvem e a operação única de pagar um prémio.
- Usa esforço `high` em L1 e L2 e `medium` em L3, L4 e nos testes. As frentes não abrem outras sessões e não fazem commits.
- Compila em conjunto, não a cada ficheiro. Com menos de 5 GB de RAM livre não abras outro Unreal.
- Cada frente atualiza o seu `estado.md`. Se parar, relança-a a partir daí. Termina só processos que tu lançaste.

## Etapas

Trabalha por fatias jogáveis. Não passes à seguinte sem a anterior validada no Unreal. Os conceitos e as peças podem ir avançando em paralelo.

### 1 · Uma casa do princípio ao fim
Uma Small House com porta, gaveteiro, roupeiro e cofre pequeno. Conteúdo sorteado, gazua, alarme silencioso, reposição e venda no cais.

**Aceite quando:** com dois clientes, um ladrão abre um armário, clica em dois objetos e deixa o resto, o outro abre o mesmo armário e vê só o que sobrou, nenhum item se duplica quando ambos tiram ao mesmo tempo, um polícia recebe o aviso, o ladrão vende com o valor certo e a casa volta a encher.

### 2 · Nível 1 completo
Rua, seis casas, mercearias, bombas e o kit das suas peças. A simulação da economia já funciona.

**Aceite quando:** um jogador novo, a zeros e sem ferramentas, consegue fazer três assaltos diferentes e comprar a primeira mochila em menos de 15 minutos.

### 3 · Nível 2 e missões base
Townhouse, Fabric Shop, Electronics Store e Pawn Shop. Página de missões com **First Night**, **Shopping List**, **Quiet Hands**, **Patrol**, **Alarm Response** e **Pharmacy Run**, esta com entregas provisórias até haver hospital.

**Aceite quando:** cada perfil aceita, cumpre, cancela e falha uma missão, e entrar ou sair um jogador não reinicia as dos outros.

### 4 · Nível 3
Hospital, Jewelry Store, Dock Warehouse e Marina Yacht, com câmaras e portas automáticas.

**Aceite quando:** cada sítio foi feito por um jogador sozinho e por dois, com e sem polícia, e todas as saídas funcionam durante o alarme.

### 5 · Esquadra, banco e acontecimentos
Nível 4, restantes missões e os cinco acontecimentos.

**Aceite quando:** três clientes fazem o banco completo, com uma broca encravada, um ladrão eliminado a meio com ouro na mão e um a entrar no servidor durante o assalto. A TestZone mantém o seu assalto antigo.

### 6 · Conceitos para aprovação
- Uma preview pela base do Estaleiro 07, só para PC, com todas as peças, medidas e estados. Painel de ações para abrir, fechar, arrombar e esvaziar.
- **Cinco linguagens de forma** para o kit, mostradas no cofre pequeno, no roupeiro e na vitrina. Depois de o jogador escolher uma, aplica-a às restantes.
- Para cada peça, o conceito limpo em fundo liso e o pedido para o Tripo, já escrito, com a estimativa de créditos se for possível consultá-la sem gastar.
- Lista dos sons necessários, com os pedidos prontos. Nesta fase usa só sons que já existam no projeto.

**Paragem obrigatória:** espera pela escolha do jogador antes de gerar qualquer modelo final. As etapas 1 a 5 não dependem disto.

### 7 · Fecho
- Textos em inglês, com tradução em `ShadyportPortuguese.inl`. Corre `python Tests/idiomas.py`.
- Menu de Administrador: criar qualquer recipiente, item ou ferramenta, repor um sítio, disparar e parar um alarme, iniciar uma missão e um acontecimento.
- Testes de regras, sorteio, capacidade, pilhas, corrida entre dois jogadores, prémio repetido, desligar a meio, entrada tardia, morte, detenção e reposição. Corre também os testes antigos de economia e inventário.
- FPS e tempo de servidor antes e depois, no mesmo percurso e com os mesmos jogadores. Recipientes distantes não podem custar atualizações constantes.
- Atualiza `Docs/Economia.md` e `Docs/BaiaAberta.md`, e cria `Docs/Assaltos.md` com as tabelas e a forma de acrescentar um sítio.

## Se sobrar quota

Por esta ordem: corrigir falhas encontradas; segunda revisão independente da duplicação de itens e da autoridade do servidor; sessões completas com três clientes e atraso simulado de 60 e 120 ms; segunda variante de planta para as casas; afinar a economia com os tempos medidos no jogo; mais três missões por perfil. Não repitas trabalho nem lances sessões só para gastar.

## Fora do âmbito

Texturas e acabamento da cidade, NPCs de qualquer tipo, lobby, casa do jogador, black market, máscara, assaltos a bases, fabrico de itens, contas online e modelos finais sem aprovação. Não lances nenhuma versão para os testers.

## Entrega

Começa por uma tabela com as etapas e o estado de cada uma: validada, por validar ou por fazer. Para cada sítio, diz como lá chegar e o que experimentar. Junta o resultado dos testes e da simulação, a lista dos pontos **[assumido]** com os valores finais, e o que precisa de decisão do jogador. Faz um commit por etapa validada, só com os ficheiros deste trabalho, e envia para `origin/main` sem forçar. Liberta as cópias, confirma que nada do que lançaste ficou aberto e deixa em `output/loot-bahia/continuar.md` o que falta.
