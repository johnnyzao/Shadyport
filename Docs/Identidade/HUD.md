# HUD do FUGA · Bruma

**Direção visual aprovada pelo jogador em 12 de dezembro de 2026 · Série 02, proposta 05.** As palavras que orientam a escolha são «discreta, cinematográfica». A Baía ocupa o ecrã. O olhar encontra cada sinal perto daquilo a que diz respeito.

![Bruma na Varanda, com o objetivo à esquerda, a bússola ao centro e a zona à direita](Bruma/Bruma.jpg)

## O que preservar

- **A cena em primeiro plano.** Deixar o centro livre para a ação. Usar texto diretamente sobre a imagem, com sombra suave para se ler tanto na garagem como ao sol. Reservar as superfícies maiores para consultas.
- **Orientação.** Colocar o objetivo e a distância no canto superior esquerdo, a bússola ao centro e o farol junto ao nome do lugar no canto superior direito. Mostrar o relógio quando a atividade o justificar. O marcador de destino usa o símbolo da mala ou do ferry conforme o objetivo. Os restantes destinos usam um losango em Ciano Sinal.
- **Estado do jogador.** Em baixo à esquerda, combinar o valor da vida com uma linha fina. Cada arma mostra as munições dentro do próprio cartão, em primeira e terceira pessoa. A recarga preenche uma linha ciano na base do cartão ativo. Ao transportar a mala, o gesto de entrega passa a ter prioridade.
- **Letra e cor.** Usar Bricolage Grotesque com a [paleta oficial Sal & Cobalto](Paleta-Sal-Cobalto.md): Branco Sal (`#FFFFFF`) para texto principal, Ciano Sinal (`#4AD8E8`) para orientação e foco, Laranja Alerta (`#FF6B3D`) para vida crítica, Lima Tático (`#B8F25A`) para estado ativo/Poente, Névoa (`#A8BDD0`) para metadados e Cobalto Noite (`#0C1726`) para superfícies. Distinguir o valor principal da legenda pelo tamanho e pelo peso.
- **Mapa, classificações e definições.** Conservar a cena visível nas margens, com fundo translúcido e uma hierarquia clara de títulos, valores e seleção. Na demonstração, experimentar **M**, **Tab** e **Esc**.

## Barras inferiores · 13 de dezembro de 2026

À esquerda, cada aliado tem nome, ponto de cor, vida e estado de regresso. A cruz identifica a vida do jogador. O grupo indica quantos estão ativos. O escudo surge durante a proteção de regresso e a exclamação indica que o jogador é procurado. Na Baía, a moeda mostra o saldo e o café indica o bónus de movimento enquanto dura.

À direita, o nome e as munições partilham o rodapé do cartão. Nos espaços compactos, a contagem tem prioridade sobre o nome. Se a arma equipada perder o atalho, o seu cartão continua visível junto à mochila. O inventário de campo apresenta dois espaços largos e três compactos. A mochila mostra as células ocupadas na grelha pessoal de 24 células. A linha junto à zona da cidade continua a indicar a capacidade comercial. Na Doca 07, o segundo número do contador é a reserva. Na Baía, é a capacidade com os acessórios aplicados. A Brasa tem uma contagem própria. Os modelos principais partilham a carga da posição principal, limitada à capacidade de cada modelo.

[Avaliação de funções para o FUGA](HUD-Funcoes.md)

## Acertos Bruma e eliminações · Séries 13

As partículas e o halo de Acertos 03 rodeiam a mira num diâmetro de referência de 6° a 84° de campo horizontal. Seis pontos quentes assinalam a cabeça e quatro frios o corpo. Os algarismos Ubuntu mostram a vida retirada na partida. Na Doca 07, **N** ativa o manequim e os exemplos de 48 e 24.

A confirmação local de dano usa [Direto 11 · corpo 01](../../Assets/Interface/HUD/Feedback11/Direto11_body_01.wav) a 0,88 e [Cinema 10 · cabeça 01](../../Assets/Interface/HUD/Feedback11/Cinema10_head_01.wav) a 1,05. Cada evento confirmado pelo servidor toca uma vez em 2D, com a zona indicada pelo servidor e sem atenuação por distância. Respeita a opção de confirmação e o volume de impactos. O impacto espacial continua para os outros jogadores e para quem acertou se desligar a confirmação. Nas eliminações, a Laura 1 entra 78 ms depois.

Para verificar no Unreal em modo autónomo, abre `/Game/Fuga/Maps/Patio?Admin?Parque?Profile=1` com `-game -FugaTraining -FugaHitDistanceProbe -FugaAudioProbeVolume=100 -FugaAudioProbe=<pasta-absoluta>`. O ensaio usa os bots 6 e 7 a 3 e 65 metros, primeiro corpo e depois cabeça. Repete os quatro contactos com áudio de disparo. Na Baía, o mesmo teste compara o corpo com a confirmação ligada e desligada.

Cada eliminação confirmada pelo servidor conta uma vez para o jogador que a conseguiu. A série recomeça ao renascer ou quando passam mais de cinco segundos entre eliminações. Um acerto sem eliminação não prolonga a janela. A Doca 07 simula uma eliminação por contacto na cabeça e reinicia a série ao repor o treino.

A voz e a caveira avançam por **Elimination → Double Kill → Multi Kill → Ultra Kill → Fantastic → Unbelievable**. Da sexta em diante repetem-se a mesma gravação e animação, enquanto o contador continua a subir. A voz anterior desvanece-se em 25 ms quando começa outra. A pausa de 75 ms afeta apenas a animação. O movimento reduzido fixa a caveira, retira as partículas de acerto e fixa os algarismos.

A interpretação aprovada em 14/12/2026 é [Laura 1](../../Assets/Interface/HUD/Series13/Source/ElevenLabs/Laura-1.mp3). O jogo carrega as seis falas de `/Game/Fuga/Audio/Laura1`. Para gravar a sequência no Unreal em desenvolvimento, abre Menu com `-game -FugaWardrobe -FugaAudioProbe=<pasta-absoluta> -FugaAudioProbeSeries` e som ativo. A sessão de teste grava FugaAudioProbe.wav e termina. A opção `-FugaFirstKill` troca apenas a abertura do treino por «First Kill».

[Originais e reprodução](../../Assets/Interface/HUD/Series13/Creditos.txt) · [Animação comum ao HUD e à Doca 07](../../Source/Fuga/UI/FugaHitFeedback.h)

## Bruma em jogo · Aprovado para a Baía aberta em 12 de dezembro de 2026

Os [ícones Bruma em Sal & Cobalto](Icones.md) são a referência aprovada para a mala, o Maré GT, o ferry, o farol e a bússola. No HUD e na carta, a variante Cobalto usa traço branco e detalhes em ciano. A carta tem uma base cinzenta ligeiramente arrefecida e protege os glifos sobre o mapa com uma placa escura. A variante Sal está guardada para interfaces de fundo claro.

[Varanda no Unreal](Bruma/Unreal.png) · [Rever as capturas nativas](Bruma/EmJogo/index.html#bruma) · [Comparar com o original](Bruma/EmJogo/index.html#original) · [Ver o arsenal](Bruma/EmJogo/index.html#arsenal)

A [Baía aberta](../BaiaAberta.md) é a referência oficial do HUD. A cidade continua ativa quando alguém entra, sai ou extrai. O perfil e a atividade determinam os objetivos. O minimapa fica no canto superior esquerdo com o objetivo ao lado. Em baixo à esquerda, a vida dos aliados presentes aparece acima da vida do jogador, sem lugares predefinidos. **Tab** mostra a população por perfil. O antigo 3×3 fica reservado a testes de regressão.

A faixa no canto inferior direito identifica a seleção a ciano. Os itens sem munições mantêm o seu ícone. No campo da Doca 07 aparecem os dez modelos do catálogo de treino em duas filas de cinco. O arsenal do campo continua independente do equipamento da Baía. Na simulação da Doca 09, a faixa segue as escolhas da loja pela ordem dos atalhos. Na galeria, compara [um espaço](Bruma/EmJogo/index.html#primeira), [três escolhas no inventário](Bruma/EmJogo/index.html#inventario) e [dez atalhos](Bruma/EmJogo/index.html#atalhos).

Quando o jogador perde vida, os quatro bordos do ecrã ficam coral e desvanecem em cerca de 0,65 s. O centro fica livre. O sinal aparece também com dano de granadas e continua visível com movimento reduzido, com menor intensidade.

### Marcar um local

Na Baía e na simulação da Doca 09, prime a roda do rato ou **Y** para marcar o ponto da mira. **M** abre o mapa e liberta o cursor. Clica com o botão esquerdo, usa o botão de ping escolhido ou prime **Y** sobre a carta. Volta com **M** ou **Esc**. Nas definições, abre **Controlos · Ping** e prime o botão pretendido, ou alterna entre a roda e os dois botões laterais pelas setas. A escolha fica no perfil local. No campo de tiro da Doca 07, **M** continua reservado aos alvos e **Tab** ao inventário.

- Cada jogador pode manter uma marca durante 20 segundos. Um ponto novo substitui o anterior. Repetir a menos de 2,5 m apaga a marca. O servidor aplica um intervalo mínimo de 250 ms.
- A posição é fixa. A seta lateral indica a direção quando o ponto sai do enquadramento. O movimento reduzido desativa o pulso.
- O servidor envia a posição ao autor e aos aliados autorizados. Na cidade, os polícias partilham entre si. Ladrões e civis têm marcas pessoais enquanto não existirem grupos privados.
- O cenário e as métricas vêm da partida. O filtro da carta é aplicado quando se gera a textura. A sobreposição do Unreal usa sombreado e transparência. A demonstração HTML original usava desfoque CSS.

### Reproduzir no Unreal 5.9

A projeção comum fica em `FugaChart.h`, o desenho em `FugaBrumaHUD.cpp` e `FugaHUDViews.cpp`, a marcação em `FugaPings.cpp` e a escolha do botão em `FugaSettings.cpp`. Para regenerar a carta, executar `python -B Tools/hud_baia.py --bruma` e depois o comando de importação histórico com `-BrumaChart`. A textura importada é `Content/Fuga/Art/Barro/HUD/CartaBruma.uasset`.

Compilar FugaEditor Win64 DebugGame. Executar `Tests/HUD.ps1 -DebugGame -City -CaptureDirectory Bruma/Baia -Width 1600 -Height 900` para captar o HUD de referência. Executar `python -B Tests/bruma_pings.py` para a prova local em rede, com `--engine` se a instalação estiver noutro disco. Para os dez espaços da Doca 07, usar `Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Fps 30 -Width 1600 -Height 900 -CaptureDirectory Bruma/Arsenal`. Cada captura abre no visor através de um endereço próprio.

## Inventário e provador

[Editor de personagem aprovado](Bruma/Personagem/index.html) · [Duarte no Unreal](Bruma/Personagem/Capturas/Bruma-Unreal-Duarte.png) · [Leonor no Unreal](Bruma/Personagem/Capturas/Bruma-Unreal-Leonor.png)

No inventário, **F2** abre o editor de personagem. A composição segue a captura enviada pelo jogador. À esquerda, a barra vertical dá acesso a Rosto, Cabelo, Vestuário, Acessórios e Conjuntos. A grelha mostra oito cabeças em quatro colunas e duas linhas. As opções de pele, olhos e sobrancelhas ficam ao lado da grelha. A personagem ocupa a direita em plano de peito, sobre um fundo de estúdio. Os dois perfis no canto superior direito alternam entre Duarte e Leonor. A miniatura ativa recebe o contorno dourado e uma marca de seleção.

A [base partilhada de Bruma](../../Source/Fuga/UI/FugaBruma.h) reúne a paleta, a tipografia e o desenho dos controlos do inventário e do provador. Os [modelos e controlos](../../Assets/Personagens/Modelos/README.md), as [miniaturas dos rostos](../../Assets/Interface/Bruma/Rostos.png) e os [ícones de vestuário](../../Assets/Interface/Bruma/Estilos.svg) acompanham a implementação nativa.

## Referência guardada

[Captura aprovada](Bruma/Bruma.jpg) · [Arquivo interativo original](Bruma/FUGA-HUD-Serie02.zip)

Extrair o ZIP, abrir `index.html` no Chrome e carregar em **5** ou acrescentar `#bruma` ao endereço. O arquivo preserva a série inteira para reproduzir o estudo original. Só a proposta **05 · Bruma** foi aprovada. A composição está em `cinematic` de `hud.js` e os acabamentos em `.a4` e `.v4` de `hud.css`.

## Histórico · HUD de barro do treino 3×3

Esta versão nativa é anterior à escolha de Bruma. As instruções e os resultados abaixo servem para reproduzir o treino.

A partida usa o HUD nativo do Unreal 5.9. Em desenvolvimento, abre `Tools/Fuga.ps1 Live -Training` na raiz. O perfil do atelier pode mudar o aspeto da Baía. A revisão começa na garagem de Poente com cinco simulados.

### Leitura em jogo

Ao sair da garagem, olha para a mala à esquerda. A seta aponta para o destino em relação à tua orientação e a distância é em linha reta. À direita, o farol identifica a zona. O relógio tem três peças por equipa. As peças acesas representam jogadores ativos. Em baixo, a vida e o carregador usam os valores da partida. O denominador indica a capacidade do carregador. A faixa à direita acompanha a recarga e dá lugar à entrega quando levas a mala ou à velocidade quando viajas no carro.

Mantém **M** para consultar o mapa. O norte corresponde ao eixo +X do jogo, com +Y para a direita. A carta cobre 480 × 368 m e usa a projeção de `Tools/hud_baia.py`. A ponta da linha indica a posição do carro ou da mala quando o ícone está deslocado. Em trânsito, o sinal público da mala usa o último ponto transmitido pela partida. A posição exata dos adversários não aparece no mapa.

Mantém **Tab** para consultar as classificações da ronda por equipa. Os lugares ocupados aparecem por KO decrescente. A vida dos rivais fica oculta. O ping só aparece para pessoas em rede. A vitória continua a depender da entrega no ferry.

**Esc** abre as definições. Usa o rato ou as setas e Enter. A partida continua a decorrer. O menu **Controlos** reúne as teclas da partida.

### Reprodução e verificação

1. Os recursos já importados estão em `Content/Fuga/Art/Barro/HUD`. Para os regenerar usa Python com Pillow, NumPy e SciPy. Executa `python -B Tools/hud_baia.py` e `python -B Tools/hud_barro.py`. No UnrealEditor-Cmd, executa o projeto com `-run=pythonscript -script=<caminho absoluto de Tools/import_hud.py> -NullRHI -NoLiveCoding -unattended`. Os PNG editáveis estão em `Assets/Interface/HUD`. As fontes Bricolage e Archivo Black e as licenças estão em `Content/Slate/Fonts`.
2. Compila FugaEditor Win64 DebugGame e cria uma pasta para capturas. Executa `Tests/HUD.ps1 -DebugGame -CaptureDirectory $pasta`. Repete com `-Width 960 -Height 600` numa segunda pasta. O teste usa teclado, cliques injetados no viewport e um perfil de teste. A mudança para a Varanda usa a posição de teste do cofre. Não simula uma corrida até lá.
3. Executa `Tests/Walkthrough.ps1 -DebugGame -Scenario Settings -Render -CaptureDirectory $pasta` para verificar o bloqueio dos comandos, a persistência e o regresso à partida. Omite `-DebugGame` para o módulo Development.
4. Na revisão humana, tenta chegar à Varanda, recuperar a mala e encontrar o ferry. Verifica se consegues distinguir a direção do objetivo da tua localização sem parar para abrir o mapa. A aprovação visual fica com o jogador.
