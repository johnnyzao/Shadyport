# Shadyport · Bahia

**13 de dezembro de 2026.** A primeira opção do menu, **Jogar Bahia**, abre a cidade de loot em [Baia.umap](../Content/Shadyport/Maps/Baia.umap). A entrada direta usa o perfil e o carro da sessão. Para os alterar ou entrar num servidor, escolhe **A minha base**. O nível [Foz.umap](../Content/Shadyport/Maps/Foz.umap) continua reservado à inspeção.

### Entradas na periferia · revisão 04

O servidor baralha [oito entradas](../Source/Shadyport/Gameplay/ShadyportBahia.h) por visita ou regresso. O Porto combina Arriba e Nascente com as duas entradas da muralha. Gaia conserva 05 e 08, a Marina conserva 09 e 10. Os locais 06 e 07 têm apenas loot. A Ilha do Meio e as pontes ficam livres para circulação. O jogador e o carro partilham a entrada inicial. A base privada e os dados gravados mantêm-se. A missão do cofre está desativada na cidade.

As caixas têm coordenadas independentes. Entre os centros das entradas há pelo menos 132 m. A estimativa de percurso até à caixa mais próxima varia entre 99 e 111 m, com uma grelha de 1 m sobre o piso da cidade baixa. As distâncias estimadas não garantem tempos iguais em jogo. **E** abre a caixa, **B** mostra a mochila e **M** abre a carta.

Os valores seguintes são de ensaio. Uma entrada fica fora do sorteio se houver outro jogador ativo a menos de 80 m, se o servidor tiver linha de vista direta para outro jogador até 180 m, ou se a posição ficar a menos de 75 m de uma das dez caixas. Os tiros bloqueiam as entradas a menos de 100 m da trajetória durante 12 segundos, com mais 6,5 m de margem para a posição lateral. Quando não há local seguro para uma nova ligação, a cidade recusa a entrada com um aviso. No regresso após eliminação, volta a verificar a cada segundo.

Em Development, usa `-BahiaEntry=N` com N igual a 1, 2, 3, 4, 5, 8, 9 ou 10 para repetir uma entrada. Com `-BahiaReview=<pasta absoluta em output>`, o [ensaio](../Source/Shadyport/Tests/ShadyportBahiaTest.cpp) verifica piso, cápsula e espaço dos três carros e guarda a entrada e a vista aérea. A galeria 04 usa a mesma vista larga da carta. Para a carta usa `-BahiaChart` a 1920 × 1472, copia bahia.png para Assets/Interface/HUD/CartaBahia.png e executa Tools/import_hud.py no Unreal com `-BahiaChart`.

**Direção de jogo aprovada pelo jogador em 12 de dezembro de 2026.** A base pertence ao jogador e fica fora dos servidores da cidade. O jogador decide quando entra e escolhe **Ladrão**, **Polícia** ou **Civil**. Cada perfil tem objetivos próprios. Cada entrada e extração preserva a sessão dos restantes jogadores.

## Garagem da base

A garagem começa com o **Bica**. Abre **Garagem → Trocar de carro** para escolher o Bica, a Cais, a Trovão, o Vértice ou a Regente. Usa o rato ou as setas e Enter. A base mostra o modelo ativo e conserva a seleção durante a sessão, incluindo no regresso da Baía. **Jogar a solo** coloca o carro escolhido junto da personagem. Usa **F** para entrar, **WASD** para conduzir e **X** para abrir a caixa traseira da Cais. Com **W**, usa **Espaço** com **A** ou **D** para fazer drift sem perder o andamento. Larga o **Espaço** e a direção para o carro se endireitar. Sem **W**, **Espaço** prende as rodas de trás e faz o carro rodar. Trava com **S**.

A condução é arcade, com o [GTA V como referência](Identidade/Veiculos.md#comportamento). O drift estabiliza nos 42°. Se saíres com **F** durante uma derrapagem acentuada, o carro perde velocidade ao longo da trajetória de deslize. Em linha reta continua a rolar por inércia. Os impactos na chapa e nos vidros deixam marcas no ponto atingido e acompanham o movimento da peça. A reparação remove as marcas e os danos.

O seletor da base dá acesso imediato aos quatro modelos da garagem. Ao escolheres **Entrar no servidor**, a Baía reserva um lugar para o teu carro e os outros jogadores veem o mesmo modelo. O carro aparece junto ao ponto de entrada. Se não houver um lugar livre, a entrada é recusada com uma mensagem. Todos os jogadores e o servidor precisam da mesma compilação. As compras ficam para uma fase posterior.

Os seis modelos podem ser gerados no menu de Administrador (`K`). Usa **O** com a Cais parada para abrir ou fechar as portas de carga. O [conversor da frota](../Tools/exportar_frota.mjs) gera os recursos de jogo, já incluídos no projeto.

### Classes de condução

Cada modelo usa a afinação completa da sua classe. Dois modelos da mesma classe aceleram, travam e curvam da mesma forma e têm os mesmos limites de velocidade. À mesma velocidade de aproximação perpendicular e contra o mesmo tipo de obstáculo, perdem a mesma integridade. A forma da carroçaria determina onde se dá o contacto e que painel fica amolgado.

A [identidade dos veículos](Identidade/Veiculos.md) reúne a tabela de acelerações, velocidades e distâncias de travagem.

Ao adicionar um modelo em [ShadyportPlayableFleet.cpp](../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp), escolhe a classe existente. Ajusta os valores comuns em [ShadyportDriving.h](../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h). Para comparar as colisões em rede na Baía, corre `Tests/Walkthrough.ps1 -Scenario FleetNet -Pair -Render -NoCapture`. O ensaio compara a integridade, as amolgadelas, as dobras laterais e os vértices da carroçaria no servidor e no cliente.

**Colisões em cadeia.** O intervalo de 0,54 s que evita contar duas vezes a pressão entre para-choques aplica-se a cada par. Se um carro for empurrado contra outro, esse novo contacto pode causar danos imediatamente. O ensaio `Tests/Walkthrough.ps1 -Scenario FleetChain -Pair -Render -NoCapture` alterna os quatro modelos entre as três posições. Só o primeiro carro arranca. Os três ficam livres até estabilizarem. O teste exige danos na traseira e na frente do carro intermédio, dobras laterais no último e resultados iguais nos dois processos. Acrescenta `-LagMs 60` para repetir com atraso simulado.

## Uma ida à cidade

O [guia de comércio e equipamento](Economia.md) reúne a loja da garagem de Poente, os preços, a carga e a venda no cais. As compras ficam com o jogador mesmo após queda ou detenção.

Na base, escolhe um perfil e entra num servidor pelo IPv4 e pela porta. Podes também experimentar a Baía a solo. O saldo, as malas extraídas, as detenções e as entregas ficam no cofre deste PC. A encomenda e o saque por extrair pertencem à visita em curso. **Home** abandona a visita sem os depositar. **Esc → Controlos** mostra os comandos. Mantém **M** para te orientares ou **Tab** para consultar a população.

| Perfil | O que fazes | Quando recebes |
| --- | --- | --- |
| Ladrão | Explora as duas margens, a ilha e a Marina. Recolhe saque nas caixas com **E**. | Vende a seda e os relógios no cais. |
| Ladrão nas lojas | Usa **E** na retrosaria ou na ourivesaria. Consulta a carga com **B**. | Recebes 450 por seda e 950 por relógio após dois segundos de venda no cais. |
| Polícia | Patrulha o banco e as lojas, investiga as últimas posições denunciadas e usa **E** junto de um suspeito visível a pé, até 2,1 m. A detenção só apreende o saque da visita. | Cada detenção vale 450 créditos. Não é preciso haver uma denúncia para deter um procurado. |
| Civil | Usa **E** no balcão verde do banco para aceitar a encomenda e outra vez no posto verde do cais para a entregar. Usa **C** para denunciar um suspeito visível a pé até 25 m. A polícia recebe uma posição fixa durante 30 segundos. | A entrega vale 300 créditos. O trabalho continua disponível mesmo sem crime ou polícia na cidade. |

A carga pode viajar na bagageira. **F** entra ou sai do carro e **X** move a tampa. Usa **E** na traseira do carro para transferir objetos entre a mochila e a bagageira.

Vende o saque a pé na faixa marcada do cais de carga. Estar fora da faixa ou dentro de um veículo não conta. Sair da zona antes dos dois segundos interrompe a entrega. A ponte pode existir na paisagem e na circulação da cidade. Atravessá-la nunca deposita o saque.

## Transferir inventário durante a visita

**B** abre a mochila, o equipamento e a Hotbar. Usa **Interagir** (**E** por defeito) junto de uma casa, armário, caixa ou carga largada por outro jogador para consultar o saque. Para abrir a bagageira, usa a mesma interação a pé junto à traseira do veículo parado. Podes depois entrar e conduzir com o painel aberto. O rato fica disponível para escolher e arrastar, e **Esc** fecha o painel. As teclas de **Inventário pessoal** e **Interagir** são editáveis em **Definições → Controlos**.

Em **Definições → Teclas**, cada ação tem um atalho principal e um secundário opcional. Com o inventário aberto, Ctrl não inicia agachamento nem deslize. Usa **Ctrl + clique esquerdo** para transferir um objeto entre a mochila e o recipiente aberto. Em **Mover rapidamente**, podes atribuir os dois sentidos da roda para transferir diretamente sobre o objeto.

A mochila e as origens têm 24 células cada. As peças ocupam uma área contínua. Um Calafate ocupa duas células lado a lado. Se preferires, seleciona um objeto e usa a ação de transferência para encontrar espaço automaticamente. A Hotbar no canto inferior direito mostra os cinco atalhos escolhidos. Arrasta um objeto para atribuir o número e usa o botão direito sobre um atalho para o libertar. Também funciona com um saque ou a bagageira aberta. Um objeto arrastado do recipiente para a Hotbar passa primeiro para a mochila. As armas têm de estar equipadas. O atalho acompanha a peça enquanto a transportas.

O mapa tem recipientes com conteúdo próprio e a bagageira guarda os objetos que lhe forem carregados. A cidade valida alcance, espaço e posse. A venda de seda e relógios mantém os valores da economia da Baía. O saque solto e o conteúdo de uma bagageira pertencem à visita em curso.

**Integração de 13 de dezembro de 2026.** A primeira proposta de cada grupo aprovada pelo jogador entrou na Baía como Cais, Janelas e Doca. A prova `python -B Tests/field_inventory.py` confirmou em Unreal 5.9 a corrida com o menu aberto, o disparo após fechar, a mudança de arma, a Hotbar, os 16 artigos da casa, a rejeição de limites e colisões e as transferências com o carro a andar. Durante a integração também passaram `Tests/check.ps1` e a regressão da Baía com três jogadores.

## Executar em desenvolvimento

Abre **Play Shadyport** e escolhe **A minha base**. O atalho técnico opcional **Shadyport Live** entra diretamente na base. Se não houver um servidor local a correr, na raiz do Shadyport, com o módulo de editor atualizado, executa uma vez `Tools/Shadyport.ps1 Live -CityServer` para criar uma Baía independente neste PC. A consola mostra o PID do processo e o endereço local. Abre `Tools/Shadyport.ps1 Live -Base` e escolhe **Entrar no servidor**. O endereço inicial é `127.0.0.1:7777`. Usa a opção `-Port` se a porta estiver ocupada.

Para jogar em LAN com anfitrião, inicia `UnrealEditor-Win64-DebugGame.exe` com o caminho absoluto de `Shadyport.uproject` seguido de `/Game/Shadyport/Maps/Baia?listen?Profile=0 -port=17931 -game`. Os restantes jogadores usam o endereço IPv4 desse PC e a porta 17931 na base. Todos têm de usar a mesma compilação. O anfitrião de uma sessão listen mantém a cidade aberta e regressa à garagem após a extração. No servidor independente todos podem voltar à base. O executável Windows 0.4 anterior ainda usa as regras antigas.

Para testar combate entre dois jogadores sem passar pela base, usa o modo [Alpha-Tester](Equipa.md#alpha-tester).

## Limites atuais e testes

O banco mantém o trabalho civil. O limite configurado de 24 ligações é provisório. Os valores de pagamento e os tempos são parâmetros de ensaio. A base atual é a interface privada da garagem com cofre local em `Saved/SaveGames/Base-v1.txt`. A cidade valida as ações. A gravação é local e editável, sem contas nem economia online protegida. Ficam por desenvolver uma base mobilável, armazenamento persistente de objetos individuais, outros alvos e trabalhos, destruição extensa.

**Hipótese de jogo.** Um civil que vai entregar uma encomenda pode ver o roubo do cartão, avisar a polícia e ainda assim ganhar o salário. Se o civil precisar de um crime para trabalhar, se o agente puder seguir o ladrão através de paredes ou se o embarque de um jogador reiniciar o trabalho dos outros, a experiência falha.

**Regressão.** `Tests/check.ps1` verifica as regras puras. `python -B Tests/baia_aberta.py` usa três instâncias DebugGame do Unreal com perfis isolados. A prova coloca os jogadores em pontos de encontro, injeta input e observa estado replicado e os depósitos. Para ver a cifra, a entrada no cais e o regresso à base, usa `--capture` com uma pasta temporária existente. A prova humana deve incluir encontrar o banco desde a garagem, escolher o caminho com o mercado a bloquear a reta do cais e decidir se vale a pena denunciar.

## Knockdown, esquadras e seringa

**Pedido de 17 de dezembro de 2026.** Quando a vida chega a zero por dano, o jogador cai em knock se tiver um colega de esquadra de pé. Caído, tem mais **100 de vida** para o finalizarem, que se esvaem em cerca de **30 s**. Rasteja devagar e não dispara, não aponta, não conduz nem interage. As placas deixam de proteger. Quem o finaliza fica com a eliminação.

- **Último de pé:** sem colega de pé, morre logo. Quando o último de pé cai, os caídos da esquadra morrem também, a não ser que um deles tenha a seringa.
- **Desistir:** enquanto estás caído, mantém a barra de espaço durante 3 s para antecipar a eliminação por sangramento. Largar a tecla, começar a usar a seringa ou receber ajuda de um colega cancela a desistência.
- **Reviver:** junto de um colega caído, mantém **Interagir** (**E**) durante **5 s**. Os dois podem mexer-se desde que fiquem ao alcance. Ao largar a tecla, o sangramento recomeça e o progresso recua um segundo por segundo até zero. Qualquer colega da esquadra pode retomar o progresso restante. Afastar-se durante a reanimação ou deixar de estar de pé interrompe e apaga o progresso. O revivido volta com **75 de vida**. O sangramento para durante o reviver.
- **Seringa (lendária):** só se usa caído. Com a seringa no inventário, mantém a tecla de interação (E por defeito) sem a equipar. Largar interrompe a injeção sem gastar a seringa. O progresso recua um segundo por segundo até zero e, ao voltar a manter a tecla, a injeção retoma do ponto restante. Também podes usá-la pela barra rápida ou pela mochila. Demora **4 s**, pode tomar-se a rastejar, interrompe-se com dano e levanta o jogador com **100 de vida**. Um jogador sem esquadra que tenha a seringa cai em knock em vez de morrer, para poder usá-la, a não ser que o finalizem. Por agora só se obtém no Menu de Administrador (**K**). A loja e o saque ficam por decidir.
- **Sem recuperação automática (19 de dezembro de 2026):** em todos os modos, a vida e as placas não voltam com o tempo, mesmo fora de combate. A vida recupera-se com itens de cura, ao ser reanimado ou ao renascer. As placas recuperam-se ao aplicar outra ou ao renascer com o kit. Quem é reposicionado ainda vivo (queda fora do mapa, saída de um carro sem espaço, venda concluída) mantém a vida, as placas, o knock e os consumíveis que tinha.
- **Esquadras na sala:** até 3 jogadores do mesmo lado. Vira-te para um colega a menos de 2,5 m e carrega em **Interagir** para o convidar. Quem recebe o convite faz o mesmo, em 20 s, para aceitar. Quem sai da sala sai também da esquadra. As guildas vão formar estas esquadras pelo menu, num trabalho à parte.
- **Regras:** `Source/Shadyport/Gameplay/ShadyportDownRules.h`, testadas em `Tests/DownRules.cpp` pela `Tests/check.ps1`. Lógica no servidor em `Gameplay/ShadyportSquad.cpp`.

## Caldeira

O atalho [Shadyport - Caldeira na Baia](Organizacao-FUGA.md#atalhos-técnicos) abre a Doca 09 como ladrão no projeto principal. A [sala Caldeira](Organizacao-FUGA.md#atalhos-técnicos) preserva o estudo original para comparar os modelos e os efeitos.

Na seleção de utilitários, usa **U** para equipar ou guardar e **1–7** ou a roda para escolher. Com o inventário de campo ativo, usa o atalho atribuído à granada.

O botão direito aproxima a mira sobre o ombro. Mantém o esquerdo premido para preparar a granada e larga-o para lançar. Podes largar o direito antes do esquerdo sem perder a preparação. Um clique rápido também lança ao largar. A trajetória vermelha aparece ao mirar ou preparar o lançamento. A personagem vira-se para lançar mesmo quando corre de lado ou para trás. A granada sai da mão no fim do avanço do braço.

Cada peça tem o seu próprio tempo de recuperação. Depois do lançamento, a personagem volta ao equipamento do Estaleiro. O perfil civil mantém o trabalho e as denúncias.

| Tecla | Peça | Efeito na partida |
| --- | --- | --- |
| 1 | Névoa | Oculta o cenário, as personagens e os seus indicadores. O HUD do jogador mantém-se, também ao apontar dentro da nuvem. O fumo fecha as aberturas deixadas pelos tiros e pela Sismo. |
| 2 | Sismo | Dano imediato, reação e queda quando a vida chega a zero. |
| 3 | Lume | Cobre o ecrã de branco e recupera a visão gradualmente. A opção de conforto usa um tom escuro com a mesma oclusão. |
| 4 | Breu | Cria uma zona de fogo com dano periódico. |
| 5 | Farol | Ilumina o chão e deixa uma coluna de sinalização visível na cena. |
| 6 | Alga | Cria uma nuvem verde que tira vida enquanto a personagem estiver exposta. |
| 7 | Eco | Atrai personagens autónomas adversárias que estejam livres para investigar. |

O dano e a flash afetam o próprio e os adversários a pé. Os aliados, civis e jogadores com proteção de reaparecimento ficam a salvo. O fumo afeta a visão de todos. A recuperação individual varia entre 10 e 16 segundos e continua durante o reaparecimento.

Para repetir a validação, usa `python -B Tests/caldeira.py --capture output/caldeira-rede` e `python -B Tests/caldeira.py --dock --capture output/caldeira-doca` com o módulo DebugGame atualizado e Pillow instalado. Para verificar só o HUD ao apontar dentro do fumo, usa `python -B Tests/caldeira.py --mist --capture output/caldeira-fumo`. Os ensaios usam entrada do jogo, processos locais e perfis temporários. O posicionamento controlado requer os argumentos de teste de desenvolvimento.

O teste confirma no registo do Unreal qual o módulo carregado em cada processo e verifica o seu SHA-256. Se uma compilação trocar o módulo entre o arranque do servidor e o do cliente, repete o ensaio quando a compilação terminar.
