# HUD do Shadyport · Bruma

**Tambor na partida · 16 de dezembro de 2026.** Aprovado pelo jogador e feito com o Claude, com autorização expressa para dispensar o Astra 6.3. O HUD, as lojas e o inventário de administrador usam a linguagem da [entrada](Entry.md) e do [menu](Menu.md). Esta secção prevalece sobre as seguintes nas cores e nas formas.

![HUD a pé na Baía](Drum/HUD.jpg)

- **Cor.** O dourado `#FFC01A` é o foco: rumo, objetivo, destino, arma ativa e avisos. O Ciano Sinal fica só para as placas do colete e o escudo. A laranja continua a ser perigo.
- **Objetivo.** O modo leva uma bala dourada e o título usa a letra de título em maiúsculas, sobre uma faixa escura que se desvanece antes da bússola. O minimapa é redondo, com oito câmaras no aro e um dente dourado na direção do objetivo.
- **Arma.** O tambor roda uma câmara por tiro e enche durante a recarga. O número grande é a carga atual. O nome da arma ativa assenta numa bala no atalho.
- **Condução.** O mesmo tambor mostra a velocidade, com uma câmara acesa por cada 25 km/h. Ao lado ficam o nome do carro e a integridade.

  ![HUD a conduzir](Drum/Driving.jpg)

- **Avisos.** As mensagens informativas mantêm as faixas escuras que se desvanecem nas pontas. As ações temporizadas e confirmações seguem as duas regras abaixo.

### Confirmações · 02 Maré

Usar `Source/Shadyport/UI/ShadyportTide.h` em todos os diálogos de confirmar ou cancelar. A referência aprovada é a eliminação de 120 munições numa preview anterior (Estaleiro 07, já retirado). Escurecer o cenário, sem caixa azul. Mostrar a pergunta, o ícone e a quantidade quando aplicáveis e os dados necessários à decisão. Preservar os custos, o saldo, a duração de pressão e os atalhos reais.

Usar `Centered`, `Heading` e `Action` para a composição. Partilhar `FLayout::Button` entre desenho e clique. A operação continua no controlador do ecrã. Não criar uma confirmação nova onde a ação é direta.

### Ações com progresso · 01 Órbita

Usar `ShadyportOrbit::Draw` de `Source/Shadyport/UI/ShadyportOrbit.h`. Na partida, registar a ação em `Progress` de `ShadyportHUD.cpp` com o início e o fim no relógio do jogador. Alinhar a 50% da largura e 83,33% da altura. Nos painéis, colocar o indicador junto à ação. Não desenhar uma faixa de fundo. Manter a mira livre.

- Os consumíveis usam `Consuming`, `ConsumeStart` e `ConsumeEnd` replicados, o ícone `T_Field_<id>`, nome, segundos e barra. A placa usa ciano. O foco habitual é dourado. O fundo do aro, a pista da barra e a sombra do texto usam o cinzento dos atalhos livres (`#3A3438` a 65%). A espera entre doses aparece apenas no atalho, sem aviso central repetido. Ao retirar a mala omitir ícone e segundos.
- Esconder durante mapa, inventário ou loja. Uma interrupção retira o indicador imediatamente. Apenas após atingir 100% há um impulso de 190 ms. A recolha termina aos 250 ms, sem visto nem mensagem de conclusão.
- Valores persistentes de vida, proteção e recarga da arma continuam nos indicadores próprios. Não confundir tempo de espera com uma ação em curso.
- Validar no Unreal com `Tests/field_inventory.py --consumables` e `--delete-items` em execuções separadas via `Tools/RunTest.py`, com `--capture` em output.

### Lojas e inventário de administrador

![Casa da Maré](Drum/Shop.jpg)

![Inventário de administrador](Drum/Admin.jpg)

Todas as páginas são desenhadas por `ShadyportStore`. Cada dono preenche uma `FPage` com os cartões e mantém as suas regras de compra. As **setas** e a roda percorrem a grelha, **Tab** muda de secção, **Enter** confirma e **F** procura no administrador. No administrador e na TestZone, clicar num cartão confirma logo. Na Casa da Maré o cartão só escolhe, porque gasta créditos reais.

As fotografias vêm de `ShadyportStudio`. O jogo põe o modelo real num cenário próprio, com as mesmas luzes, lente e fundo, e fotografa-o quando o cartão aparece pela primeira vez. Guarda as 72 mais recentes. Um item novo com modelo não precisa de imagem. Se o modelo faltar, o cartão mostra «Sem fotografia» e o registo do jogo escreve `SHADYPORT_PHOTO missing`. As peças da Casa da Maré importam-se com `Tools/import_equipment.py`. `SHADYPORT_EQUIPAMENTO=Faltam` importa só as que ainda não existem.

**Bruma Refinado · 16 de dezembro de 2026.** A proposta 01 foi escolhida para a pé e condução. Preserva a composição do Bruma. Usa Ciano Sinal no modo do objetivo, no rumo central, no contorno do destino e na velocidade. A vida e a integridade do veículo usam barras arredondadas. O minimapa tem contorno duplo e os atalhos inativos têm uma linha inferior discreta. A captura abaixo documenta a versão anterior.

**Reforço de contraste · 16 de dezembro de 2026.** Pedido pelo jogador depois de experimentar o Refinado na Baía e feito com o Claude, com autorização expressa para dispensar o Astra 6.3. O objetivo assenta num fundo Cobalto Noite que prolonga o minimapa e se desvanece antes da bússola. A velocidade, o nome do carro e a integridade ficam num cartão escuro alinhado com os atalhos. A velocidade passa a tamanho 50 e o objetivo a 44. O nome do carro e o detalhe do objetivo usam Branco Sal.

**Direção visual aprovada pelo jogador em 12 de dezembro de 2026 · Série 02, proposta 05.** As palavras que orientam a escolha são «discreta, cinematográfica». A Baía ocupa o ecrã. O olhar encontra cada sinal perto daquilo a que diz respeito.

![Bruma na Baía, com o objetivo à esquerda, a bússola ao centro e a zona à direita](Haze/InGame/scenes/bay/HUD.png)

## O que preservar

- **A cena em primeiro plano.** Deixar o centro livre para a ação. Usar texto diretamente sobre a imagem, com sombra suave para se ler tanto na garagem como ao sol. Reservar as superfícies maiores para consultas.
- **Orientação.** Colocar o objetivo e a distância no canto superior esquerdo, a bússola ao centro e o farol junto ao nome do lugar no canto superior direito. Mostrar o relógio quando a atividade o justificar. O marcador de destino usa o símbolo da mala ou do ferry conforme o objetivo. Os restantes destinos usam um losango em Ciano Sinal.
- **Estado do jogador.** Em baixo à esquerda, combinar o valor da vida com uma linha fina. Cada arma mostra as munições dentro do próprio cartão, em primeira e terceira pessoa. A recarga preenche uma linha ciano na base do cartão ativo. Ao transportar a mala, o gesto de entrega passa a ter prioridade.
- **Letra e cor.** Usar a [tipografia Contentor](Typography.md) com a [paleta oficial Sal & Cobalto](Salt-Cobalt-Palette.md): Branco Sal (`#FFFFFF`) para texto principal, Ciano Sinal (`#4AD8E8`) para orientação e foco, Laranja Alerta (`#FF6B3D`) para vida crítica, Lima Tático (`#B8F25A`) para estado ativo/Poente, Névoa (`#A8BDD0`) para metadados e Cobalto Noite (`#0C1726`) para superfícies. Distinguir o valor principal da legenda pelo tamanho e pelo peso.
- **Mapa, classificações e definições.** Conservar a cena visível nas margens, com fundo translúcido e uma hierarquia clara de títulos, valores e seleção. Na demonstração, experimentar **M**, **Tab** e **Esc**.

## Mira

A [mira original](Crosshair.md) é a bolinha sem apontar e o ponto mais pequeno ao apontar pela mira da arma. Cada jogador pode editar a sua em **Definições → Mira**.

## Voz de proximidade

Mantém **V** premido para falar. **Z** lança a mala. Podes mudar ambas em **Definições → Teclas**. O jogo preserva os atalhos personalizados. O ícone aparece junto ao teu nome ou na órbita do colega quando há áudio acima do limiar de voz. Premir em silêncio mantém o ícone escondido.

O servidor só envia a voz a jogadores a menos de 25 metros, incluindo colegas de equipa. O volume mantém-se até aos 3 metros e diminui linearmente até ao silêncio aos 25 metros. Ao largar a tecla, abrir o chat de texto, perder o foco ou mudar de equipa, o jogo interrompe a captura. O teste `python -B Tests/voice.py --render` usa três jogadores locais na TestZone e áudio sintético, sem depender de microfones ou auscultadores.

## Barras inferiores · 13 de dezembro de 2026

À esquerda, cada aliado tem nome, ponto de cor, vida e estado de regresso. A cruz identifica a vida do jogador. O grupo indica quantos estão ativos. O escudo surge durante a proteção de regresso e a exclamação indica que o jogador é procurado. Na Baía, a moeda mostra o saldo e o café indica o bónus de movimento enquanto dura.

À direita, o nome e as munições partilham o rodapé do cartão. Nos espaços compactos, a contagem tem prioridade sobre o nome. Se a arma equipada perder o atalho, o seu cartão continua visível junto à mochila. O inventário de campo apresenta dois espaços largos e três compactos. A mochila mostra as células ocupadas na grelha pessoal de 24 células. A linha junto à zona da cidade continua a indicar a capacidade comercial. O primeiro número do contador são as balas no carregador e o segundo são as que tens na mochila para essa arma. Cada arma guarda as suas balas.

[Avaliação de funções para o Shadyport](HUD-Functions.md)

## Acertos Bruma e eliminações · Séries 13

As partículas e o halo de Acertos 03 rodeiam a mira num diâmetro de referência de 6° a 84° de campo horizontal. Seis pontos quentes assinalam a cabeça e quatro frios o corpo. Os algarismos Ubuntu mostram a vida retirada na partida. Na Doca 07, **N** ativa o manequim e os exemplos de 48 e 24.

A confirmação local de dano usa [Direto 11 · corpo 01](../../Assets/Interface/HUD/Feedback11/Direto11_body_01.wav) a 0,88 e [Cinema 10 · cabeça 01](../../Assets/Interface/HUD/Feedback11/Cinema10_head_01.wav) a 1,05. Cada evento confirmado pelo servidor toca uma vez em 2D, com a zona indicada pelo servidor e sem atenuação por distância. Respeita a opção de confirmação e o volume de impactos. O impacto espacial continua para os outros jogadores e para quem acertou se desligar a confirmação. Nas eliminações, a Laura 1 entra 78 ms depois.

Para verificar no Unreal em modo autónomo, abre `/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1` com `-game -ShadyportHitDistanceProbe -ShadyportAudioProbeVolume=100 -ShadyportAudioProbe=<pasta-absoluta>`. O ensaio usa os bots 6 e 7 a 3 e 65 metros, primeiro corpo e depois cabeça. Repete os quatro contactos com áudio de disparo. Na Baía, o mesmo teste compara o corpo com a confirmação ligada e desligada.

Cada eliminação confirmada pelo servidor conta uma vez para o jogador que a conseguiu. A série recomeça ao renascer ou quando passam mais de cinco segundos entre eliminações. Um acerto sem eliminação não prolonga a janela. A Doca 07 simula uma eliminação por contacto na cabeça e reinicia a série ao repor o treino.

A voz e a caveira avançam por **Elimination → Double Kill → Multi Kill → Ultra Kill → Fantastic → Unbelievable**. Da sexta em diante repetem-se a mesma gravação e animação, enquanto o contador continua a subir. A voz anterior desvanece-se em 25 ms quando começa outra. A pausa de 75 ms afeta apenas a animação.

A interpretação aprovada em 14/12/2026 é [Laura 1](../../Assets/Interface/HUD/Series13/Source/ElevenLabs/Laura-1.mp3). O jogo carrega as seis falas de `/Game/Shadyport/Audio/Laura1`. Para gravar a sequência no Unreal em desenvolvimento, abre Menu com `-game -ShadyportWardrobe -ShadyportAudioProbe=<pasta-absoluta> -ShadyportAudioProbeSeries` e som ativo. A sessão de teste grava ShadyportAudioProbe.wav e termina. A opção `-ShadyportFirstKill` troca apenas a abertura do treino por «First Kill».

[Originais e reprodução](../../Assets/Interface/HUD/Series13/Credits.txt) · [Animação comum ao HUD e à Doca 07](../../Source/Shadyport/UI/ShadyportHitFeedback.h)

## Bruma em jogo · Aprovado para a Baía aberta em 12 de dezembro de 2026

Os [ícones Bruma em Sal & Cobalto](Icons.md) são a referência aprovada para a mala, o Maré GT, o ferry, o farol e a bússola. No HUD e na carta, a variante Cobalto usa traço branco e detalhes em ciano. A carta tem uma base cinzenta ligeiramente arrefecida e protege os glifos sobre o mapa com uma placa escura. A variante Sal está guardada para interfaces de fundo claro.

[Varanda no Unreal](Haze/Unreal.png) · [Rever as capturas nativas](Haze/InGame/index.html#bruma) · [Comparar com o original](Haze/InGame/index.html#original) · [Ver o arsenal](Haze/InGame/index.html#arsenal)

A [Baía aberta](../OpenBay.md) é a referência oficial do HUD. A cidade continua ativa quando alguém entra, sai ou extrai. O perfil e a atividade determinam os objetivos. O minimapa fica no canto superior esquerdo com o objetivo ao lado. Em baixo à esquerda, a vida dos aliados presentes aparece acima da vida do jogador, sem lugares predefinidos. **Tab** mostra a população por perfil. Os testes de regressão do jogo decorrem na TestZone.

A faixa no canto inferior direito identifica a seleção a ciano. Os itens sem munições mantêm o seu ícone. No campo da Doca 07 aparecem os dez modelos do catálogo de treino em duas filas de cinco. O arsenal do campo continua independente do equipamento da Baía. Na simulação da Doca 09, a faixa segue as escolhas da loja pela ordem dos atalhos. Na galeria, compara [um espaço](Haze/InGame/index.html#primeira), [três escolhas no inventário](Haze/InGame/index.html#inventario) e [dez atalhos](Haze/InGame/index.html#atalhos).

Quando o jogador perde vida, os quatro bordos do ecrã ficam coral e desvanecem em cerca de 0,65 s. O centro fica livre. O sinal aparece também com dano de granadas.

### Marcar um local

Na Baía e na simulação da Doca 09, prime a roda do rato ou **Y** (predefinições de **Ping** e **Ping · 2.ª tecla**) para marcar o ponto da mira. **M** abre o mapa e liberta o cursor. Clica com o botão esquerdo, ou usa uma das teclas de ping sobre a carta. Volta com **M** ou **Esc**. As duas teclas escolhem-se em **Definições → Teclas**, incluindo os botões laterais do rato. O botão escolhido antes em Controlos é recuperado. No campo de tiro da Doca 07, **M** continua reservado aos alvos e **Tab** ao inventário.

- Cada jogador pode manter uma marca durante 20 segundos. Um ponto novo substitui o anterior. Repetir a menos de 2,5 m apaga a marca. O servidor aplica um intervalo mínimo de 250 ms.
- A posição é fixa. A seta lateral indica a direção quando o ponto sai do enquadramento.
- O servidor envia a posição ao autor e aos aliados autorizados. Na cidade, os polícias partilham entre si. Ladrões e civis têm marcas pessoais enquanto não existirem grupos privados.
- O cenário e as métricas vêm da partida. O filtro da carta é aplicado quando se gera a textura. A sobreposição do Unreal usa sombreado e transparência. A demonstração HTML original usava desfoque CSS.

### Reproduzir no Unreal 5.9

A projeção comum fica em `ShadyportChart.h`, o desenho em `ShadyportHazeHUD.cpp` e `ShadyportHUDViews.cpp`, a marcação em `ShadyportPings.cpp` e as teclas em `ShadyportKeys.cpp`. A carta da Doca 09 está importada e o gerador dela saiu com a Baía antiga. Para as cartas das cidades, segue [Dois mapas de cidade](../OpenBay.md#dois-mapas-de-cidade). A textura importada é `Content/Shadyport/Art/Barro/HUD/CartaBruma.uasset`.

Compilar ShadyportEditor Win64 DebugGame. Executar `Tests/HUD.ps1 -DebugGame -City -CaptureDirectory Bruma/Baia -Width 1600 -Height 900` para captar o HUD de referência. Executar `python -B Tests/haze_pings.py` para a prova local em rede, com `--engine` se a instalação estiver noutro disco. Para os dez espaços da Doca 07, usar `Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Fps 30 -Width 1600 -Height 900 -CaptureDirectory Bruma/Arsenal`. Cada captura abre no visor através de um endereço próprio.

## Inventário e provador

O [Vestuário](../../Assets/Characters/Models/Street/README.md) abre pelo menu e mostra só as personagens de rua. À esquerda ficam as secções e as opções, com a personagem à direita.

O primeiro [editor de personagem](Haze/Character/index.html), com Duarte e Leonor, fica como registo. Esses modelos saíram do jogo em dezembro de 2026.

A [base partilhada de Bruma](../../Source/Shadyport/UI/ShadyportHaze.h) reúne a paleta, a tipografia e o desenho dos controlos do inventário e do Vestuário.
