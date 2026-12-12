# FUGA · Foz

**Jogar FUGA** abre o menu de desenvolvimento com Live Coding. Também podes usar `.\Tools\Fuga.ps1 Live -Menu`. Escolhe **A minha base** para entrar na Baía ou usa os outros destinos do menu para testar.

[Guia do projeto](Docs/Organizacao-FUGA.md) · [Originais](Assets/) · [Código](Source/Fuga/) · [Recursos no Unreal](Content/Fuga/)

O mapa oficial da Baía é a **Foz**. O circuito liga Porto, Gaia, Marina e Ilha do Meio. Abre o jogo pela base com `Tools/Fuga.ps1 Live -Base` ou usa `Tools/Foz.ps1` para explorar o traçado do alto no nível de inspeção.

A tua base fica fora dos servidores. Entra na Baía como **ladrão, polícia ou civil**. Assalta o banco e foge pelo cais de descarga para dentro do ferry, investiga denúncias ou trabalha nas entregas. Cada jogador entra e sai ao seu ritmo.

Consulta a [economia da Baía](Docs/Economia.md) para os assaltos, a venda no ferry, os preços da Casa da Maré e o equipamento aprovado.

## Primeira instalação no Windows

Instala o Git com Git LFS, o Unreal Engine 5.9 com os templates e o Visual Studio com as ferramentas C++ para jogos e o Windows SDK. No PowerShell, na pasta onde queres guardar o projeto, executa estes comandos.

~~~powershell
git lfs install
git clone https://github.com/johnnyzao/FUGA.git
cd FUGA
git lfs pull
.\Tools\Fuga.ps1 Build
.\Tools\Atalhos.ps1
.\Tools\Fuga.ps1 Live -Menu
~~~

O instalador cria o atalho **Jogar FUGA**. Para teres também os acessos técnicos em `Tools/Atalhos/`, executa `.\Tools\Atalhos.ps1 -Tecnicos`.

Se o motor estiver fora da localização habitual, define a variável de ambiente UE_ROOT com o caminho da instalação. Na primeira compilação, o projeto recria o efeito NS_Ricochet a partir do Niagara instalado no teu PC. Os executáveis, os perfis e a cache ficam fora do Git.

## Trabalhar em equipa

Começa cada tarefa com a branch main atualizada. Cria uma branch por alteração e abre um pull request para revisão. Antes de editares um mapa ou outro recurso binário do Unreal, combina com a equipa quem fica responsável pelo ficheiro. Para validar as regras antes de publicar, executa `.\Tools\Fuga.ps1 Test -Suite Rules`.

## Jogar a versão de desenvolvimento · Unreal Engine 5.9

Abre a base com `Tools/Fuga.ps1 Live -Base`. Para criar um servidor independente neste PC, usa primeiro `Tools/Fuga.ps1 Live -CityServer`. Consulta [A base e a Baía](Docs/BaiaAberta.md) para os comandos, a persistência e os limites desta versão.

## Simulação local · Doca 09

Para experimentar os sete utilitários com personagens, abre o atalho local **FUGA - Caldeira na Baia** ou escolhe o perfil de ladrão na simulação da Doca 09. A pé e de mãos livres, carrega em **Z** para abrir o inventário. Consulta os [controlos e efeitos da Caldeira](Docs/BaiaAberta.md#caldeira).

Escolhe **Simulação** no menu ou na base, abre o atalho **FUGA Simulação** ou usa `Tools/Fuga.ps1 Live -Simulation`. Entras como polícia. Há cinco bots, dois carros em rota de colisão e um terceiro estacionado ao teu lado. A atividade começa sozinha. Os resultados só contam até reiniciares o cenário ou saíres.

Logo a seguir ao carro estacionado, à direita, tens a **loja de treino**. Começas de mãos vazias. Aproxima-te a pé como polícia ou ladrão, sem a mala, e carrega em **E**. Compra com o rato ou com as setas e **Enter**. As sete armas e as três facas têm preço e o saldo é ilimitado. As compras ficam só na simulação e desaparecem ao repor o cenário, mudar de perfil ou sair.

Cada compra equipa a peça e ocupa o próximo atalho de **1 a 9** e depois **0**. Para reorganizar, seleciona uma peça comprada na loja e prime outro número ocupado. **Esc** fecha o painel. A roda percorre só as tuas compras e **Q** volta à peça anterior. **K** abre o inventário das compras. **Z** continua a dar acesso aos utilitários.

| Tecla | Ação |
| --- | --- |
| F | Entrar ou sair do carro |
| F5 | Repor carros, bots, banco, contadores e compras da loja |
| F6 | Mudar entre polícia, civil e ladrão e recomeçar |
| F7 | Repetir a colisão com os dois carros livres |
| F8 | Provocar a queda do bot não civil mais próximo |
| P | Suspender ou retomar a atividade automática. Continuas a poder andar e conduzir |
| Tab ou M | Manter premida para ver posições e contadores |
| Home | Voltar ao menu |

Usa **E** junto dos pontos de interação. Como civil podes fazer entregas e denunciar um suspeito visível com **C**. Como polícia podes detê-lo de perto. Como ladrão tens o cofre para ti. Recolhe o cartão, quebra o lacre e liga o descodificador. Lê as setas da direita para a esquerda e leva a mala para a área marcada do ferry.

## Pacote Windows · Win64 Development 0.4.0

[**Abrir FUGA para Windows**](Builds/FUGA/Windows/Fuga.exe) · [Jogar com amigos](Docs/Equipa.md) · [Estado do projeto](Docs/Orquestracao.md)

Mantém as pastas Engine e Fuga junto ao Fuga.exe. No menu, escolhe **Jogar** para abrir a base e entrar na Baía ou **Mostruário** para ver os modelos. O treino de equipas e os ensaios da varanda usam o mesmo executável.

Na raiz do projeto, abre o PowerShell. Cada linha inicia um modo independente.

```powershell
.\Tools\Fuga.ps1 Play
.\Tools\Fuga.ps1 Solo
.\Tools\Fuga.ps1 Solo -Training
.\Tools\Fuga.ps1 Varanda
.\Tools\Fuga.ps1 Pair -Port 17931
```

**Varanda** coloca-te no ponto de lançamento. Espera pela contagem e carrega em V sem mexer na mira. F5 repete a receção pelo colega, F6 ensaia a interceção e F7 o ressalto. F8 antecipa a partida do carro para treinares o momento do passe. H oculta o guia. **Pair** abre duas janelas neste computador. Para ligações entre computadores usa Host e Join com o mesmo pacote.

## Nome e ícone

O [arquivo de marca de 12 de dezembro de 2026](Docs/Identidade/Marca/2026-12-12/README.md) reúne os nomes propostos, os slogans e a [galeria dos dez ícones](Docs/Identidade/Marca/2026-12-12/Galeria/index.html#collection). O favorito do jogador é o [02 · Lookout](Docs/Identidade/Marca/2026-12-12/Galeria/icons/lookout.png). O nome continua em aberto.

## C2 · Barro mate

O [guia visual da Baía](Docs/Identidade/Baia-em-jogo.md) orienta o jogo. O menu apresenta o Maré GT em movimento de câmara no Unreal. O HUD mostra o tempo, a equipa e o estado da mala. Na versão de desenvolvimento, mantém **M** para consultar a carta da Baía ou **Tab** para ver as classificações da ronda. No pacote Windows anterior, o mapa e as equipas ainda partilham a tecla **Tab**. Nas partidas, a Baía usa fachadas, toldos, azulejos, árvores, uma torre do relógio e um ferry em barro mate. Poente veste menta e Nascente veste coral. O Maré GT recupera a carroçaria, os vidros e as jantes da versão Impacto. A mala mantém o acabamento em barro mate. O Mostruário mantém os manequins técnicos e os estudos de veículos.

O menu abre com **Jogar** selecionado. Usa o rato ou as setas e Enter. **F1** reduz o movimento e os clarões. Os novos sons assinalam navegação, confirmação, lançamento, receção e ressalto da mala. O ambiente do cais acompanha a ronda. **B** alterna as confirmações em jogo.

Para reimportar a ilustração de `Assets/Interface/Menu`, executa `Tools/import_menu.py` no Python do Unreal. `Tools/fuga_sfx.py` gera os WAV originais em `Assets` e, quando executado no Unreal, também os importa e configura a repetição do ambiente. A fonte do título e a licença estão em `Content/Slate/Fonts`.

## Campo de treino · Doca 07

Escolhe **Campo de treino** no menu ou executa `Tools/Fuga.ps1 Live -Range`. Começas com a Vaga. As sete armas estão logo disponíveis nas teclas **1 a 7** e as três facas em **8, 9 e 0**. A roda percorre a família atual. Com uma faca equipada, **Q** recupera a arma anterior.

**Tab** ou **Esc** abre a pausa, onde podes mudar os alvos, reiniciar a série e regressar ao menu. Os sete modelos partilham a pontuação das cinco placas. Mantém o botão direito para ver a mira, usa **J** para os pendentes e **F1** para reduzir o movimento e desligar os rastos.

Usa `Tests/Gallery.ps1 -DebugGame -Range` para verificar a seleção direta, a rotação, a mira, os pendentes, a pausa, a pontuação e o modo reduzido. Com `-WithAudio` e `-CaptureDirectory` também grava a mistura.

## Mostruário e inventário

Abre **Inventário** para percorrer todas as entradas do pacote. O atalho opcional `Tools/Atalhos/FUGA Mostruário.lnk` abre esta lista diretamente no Unreal em desenvolvimento. `Tools/Fuga.ps1 Gallery` abre a lista do pacote Windows instalado. Podes pesquisar por nome, categoria ou pasta. O separador **Recursos** inclui as fichas técnicas dos recursos empacotados em `/Game`. Alguns tipos só têm metadados. As variantes marcadas **Estudo** são para inspeção.

Em desenvolvimento, abre o provador com `Tools/Fuga.ps1 Live -Wardrobe` ou escolhe **Personalizar** no menu. Para mudar de personagem, escolhe **Inventário → Personagens**, abre Manny ou Quinn e carrega em **V**. Arrasta para rodar e usa a roda para aproximar.

- **Roupa** permite combinar o conjunto, a peça de cabeça, o acessório, a mochila e a cor das luvas. O Integral da Baía oculta o cabelo, os óculos e os auscultadores. As escolhas regressam quando tiras o capacete. A Cruz do cais fica visível ao peito.
- **Rosto** permite mudar formato, pele, penteado, cor do cabelo, barba e marcas. Durante a edição, os adereços da cabeça ficam ocultos. Usa Tab para alternar entre roupa e rosto.
- **Enter** guarda o perfil da personagem e equipa-o em solo. **Esc** cancela as alterações. A cor das luvas aplica-se também às mãos em primeira pessoa. Em equipa mantêm-se as cores de identificação.

Os perfis anteriores conservam os índices guardados, agora com a nova paleta. Na falta de uma escolha para as luvas, o jogo usa Petróleo. O pacote Windows inclui o provador Bruma, o Duarte e a Leonor.


Escolhe **Mostruário** com o rato ou carrega em ↓ e depois Enter. O mapa local `Mostruario` tem o seu próprio modo de jogo. **A minha base** abre a garagem privada. O servidor, o cliente e o modo Solo entram diretamente na partida.

| No pavilhão | Ação |
|---|---|
| WASD e rato | Circular e olhar. Shift acelera, Espaço sobe e Ctrl desce |
| 0 a 5 | Vista geral, Armas, Carros, Personagens, Objetos e Cenário. Repete o número para avançar no grupo |
| E ou clique | Inspecionar. Rato ou setas para rodar, roda para aproximar e R para repor |
| Page Up, Page Down | Percorrer o grupo durante a inspeção, incluindo a comparação |
| 3, E, V | Escolher uma personagem, inspecionar e abrir o guarda-roupa |
| Setas no guarda-roupa | Cima e baixo mudam a categoria. Esquerda e direita mudam a opção |
| Enter, Esc, Backspace no guarda-roupa | Guardar e usar em solo, cancelar a edição ou repor a secção aberta |
| C | Fixar uma peça e voltar a carregar noutra para comparar à escala original. Backspace limpa a seleção no pavilhão |
| Espaço na inspeção | Alternar a bagageira, mover a placa ou ver a próxima animação |
| S, F, F1 | Reproduzir ou parar o som, mostrar um efeito e reduzir movimento e clarões |
| Tab | Pesquisar pelo nome no catálogo técnico. Usa as setas e Enter ou clica numa linha |
| Esc | Voltar à posição anterior, fechar o catálogo ou sair para o menu |

Para experimentar a comparação, carrega em **2, C, 2, C**. Os dois Maré GT partilham a luz e a escala. Para voltar a começar, sai para o menu com Esc e entra de novo.

### Garagem da Maré

Segue o corredor central ou carrega três vezes em **2** a partir da vista geral. Os dois Maré GT mantêm a abertura da bagageira. A nova ala inclui sete estudos de carroçaria a escala real, disponíveis para inspeção e comparação. As indicações de lugar sugerem cenários para os protótipos. A condução na Baía continua a usar o Maré GT.

| Nome | Carroçaria |
|---|---|
| Faísca e Vértice | Supercarros de estrada e de pista |
| Cabra-Montez | Jipe todo-o-terreno |
| Estiva | Pickup de cabine dupla |
| Linha d’Água | Berlina |
| Alísio | SUV coupé de tejadilho inclinado |
| Quebra-Mar | SUV grande com perfil alto |

### Estaleiro 07 e guarda-roupa

O corredor **1** reúne Vaga, Brasa, Salina, Falésia, Duna, Norte e Basalto. Na inspeção, S reproduz o som do modelo e T abre o campo de treino com esse modelo equipado. A [pasta Estaleiro](Assets/Armas/Estaleiro/Modelos/) contém os GLB aprovados.

Em **3**, repete a tecla para alternar entre Manny e Quinn. Com **E** e **V**, escolhe roupa, adereço de cabeça, acessório e mochila. Há seis opções por categoria, incluindo a original, e três conjuntos prontos. O visual é individual para cada personagem. Enter guarda em `Saved/Mostruario.ini` e seleciona a personagem para a próxima partida a solo. O corpo e os adereços acompanham a animação em terceira pessoa. Na primeira pessoa vês os braços. A escolha é local e não se replica pela rede. As peças rígidas podem cruzar-se em poses extremas.

Os [modelos editáveis](Assets/README.md) incluem ficheiros GLB e um projeto Blender com três cenas.

## 0.4 · Impacto

Na garagem, cada acerto apaga uma das três luzes da placa. Ao terceiro, o marcador fica dourado e a placa roda sobre a base. O servidor volta a aceitar acertos após 1,6 segundos. Experimenta os painéis laterais para comparar as faíscas do metal, os fragmentos de vidro, as lascas de madeira e os pedaços de betão.

O movimento dos braços acompanha as mudanças de direção, a aterragem, a recarga e a troca entre os modelos do Estaleiro. O eco curto da garagem desvanece-se junto à saída. Carrega em F1 para reduzir os movimentos, os clarões e o número de partículas.

![Planta da Baía da Maré](Docs/Baia.svg)

## Desenvolvimento

### Primeira cópia do repositório

Instala Git LFS antes de clonar. O arquivo [FUGA-Personagem-2026-12-12.zip](Docs/Historico/FUGA-Personagem-2026-12-12.zip) usa LFS. Se já tens uma cópia com o ponteiro em vez do ZIP, executa `git lfs install --local` e `git lfs pull` na raiz depois de configurares a origem. Confirma os objetos com `git lfs fsck`.

Os atalhos do Windows, as configurações locais do Codex, as capturas, as caches e os executáveis gerados ficam fora do Git. As ligações a esses recursos nos registos de ensaios remetem para o PC de desenvolvimento. O jogo compila a partir de `Fuga.uproject`. Para criar e testar o pacote local, usa o PowerShell com o ambiente C++ do Visual Studio.

```powershell
.\Tools\Fuga.ps1 Check
.\Tools\Fuga.ps1 Package
.\Tools\Fuga.ps1 Test -Suite All
```

O projeto Windows desativa o plugin Android File Server, que grava um token local no ficheiro de configuração do motor. Mantém as credenciais de cada instalação fora dos ficheiros versionados.

### Testes adicionais no pacote

Para validar a Baía aberta, a economia, a loja de treino, o HUD e a simulação em perfis temporários, executa estes comandos a partir da raiz. A simulação usa renderização fora do ecrã para verificar a geometria do carro. As capturas são opcionais.

```powershell
$jogo = '.\Builds\FUGA\Windows\Fuga\Binaries\Win64\Fuga.exe'
python -B Tests/baia_aberta.py --executable $jogo --port 19948
python -B Tests/economia.py --executable $jogo --port 19951
python -B Tests/loja_doca09.py --executable $jogo
python -B Tests/bruma_pings.py --executable $jogo
python -B Tests/simulacao.py --executable $jogo
```

### Ferramentas de desenvolvimento

Usa a raiz de FUGA para todas as alterações. Para iterar, compila apenas o editor e testa a partir das fontes. Empacota quando as frentes estiverem reunidas ou quando for preciso distribuir uma versão comum. Um teste isolado pode arrancar com parâmetros diferentes sem criar outra pasta de jogo.

Para desenvolver, usa Unreal Engine 5.9.0, Visual Studio Build Tools 2022 com MSVC 14.44 x64, Windows SDK 10.0.26100.0 e .NET Framework SDK 4.8. A instalação desta máquina está em `E:\EpicGames\UE_5.9`. O mapa, os materiais e os sons já estão em Content. O gerador usa o Python do editor. Os testes externos usam Python 3 e um compilador C++.

| Comando de Tools/Fuga.ps1 | Finalidade |
|---|---|
| Check | Verificar ferramentas, mapa e existência do pacote comum |
| Build | Compilar FugaEditor Win64 Development |
| Editor | Abrir o editor |
| Live -Menu | Abrir o menu do jogo em desenvolvimento |
| Live -Base | Abrir a garagem privada |
| Live -Training | Abrir o treino na Baía com o [atelier](Docs/Identidade/Atelier.md) |
| Live | Abrir a interface do editor com o perfil do atelier |
| Map | Regenerar a Baía e importar os recursos gerados pelo projeto |
| Play -FromSource | Compilar o editor e abrir a versão das fontes. A mesma opção funciona com Gallery, Solo, Varanda, Pair, Host e Join |
| Package | Compilar o jogo e empacotar a Baía, o Mostruário e o Treino em Builds/FUGA/Windows |
| Test -Suite Rules | Testar as regras C++ e os dados sem abrir o Unreal |
| Test -Suite All | Validar a versão comum completa, incluindo o 3v3 local |

Sem `-FromSource`, os comandos de jogo usam exclusivamente a versão empacotada. O lançador portátil na pasta Windows aceita os mesmos modos de jogo. Se o motor estiver fora do registo da Epic, usa `-EngineRoot 'E:\EpicGames\UE_5.9'`. Fecha a versão comum antes de voltar a empacotar e evita abrir o projeto em simultâneo durante a regeneração do mapa.

Em caso de erro no editor, consulta `Saved/Logs/Fuga.log`. A fase atual é de treino e validação em rede local. Mantém o servidor numa rede de confiança.

Os provadores web são opcionais. Para repor as dependências do Bruma, executa `npm install --prefix .artifacts/bruma-provador @resvg/resvg-js@2.6.2 esbuild@0.25.12 playwright-core@1.56.1 three@0.180.0`. O gerador histórico do Atelier usa uma pasta npm com Three.js e esbuild e requer os recursos locais de `../.runtime/previews/fuga-identidade-02` e `fuga-barro-mate`. A [referência aprovada de Facetas 03](Docs/Identidade/Facetas03/index.html#dueto) está incluída no repositório.

## Percurso para experimentar

1. Carrega em F para entrar no Maré GT ou segue a pé. Sai em frente e vira para o centro, conforme o letreiro junto à garagem. O câmbio fica no topo da escadaria. O carro pode contornar a praça e parar junto à varanda.
2. Mantém E durante dois segundos ao lado do cofre. Um impacto, a saída da zona ou largar a tecla interrompem a abertura. O primeiro jogador a completar a ação fica com a mala. O alarme avisa os dois lados.
3. Quem leva a mala tem as mãos ocupadas. Podes largá-la, lançá-la ou guardá-la junto à traseira do carro parado. Uma bagageira aberta pode intercetar o passe, mesmo que seja do adversário. Para a retirar, mantém E durante um segundo junto à traseira do carro parado.
4. Contorna o mercado por um dos dois lados, atravessa a passadeira a pé e permanece dois segundos no convés com a mala. Só conta uma entrega iniciada dentro do tempo. Se já estiver em curso quando o relógio chegar a zero, mantém-te no convés até terminar.

No mapa, a última posição conhecida do portador ou do carro com a mala é atualizada a cada cinco segundos. Os carros e os colegas da tua equipa aparecem em tempo real. O mapa não interrompe a partida.

| Comando | Ação neste protótipo |
|---|---|
| WASD, rato | Movimento e vista |
| Shift, Ctrl, Espaço | Correr, agachar e saltar |
| Botões esquerdo e direito | Disparar e aproximar a vista |
| E | Interagir com cofre, mala ou bagageira |
| G, V | Largar ou lançar a mala |
| F, X | Entrar ou sair do carro e alternar a tampa da bagageira |
| W/S, A/D, Espaço no carro | Acelerar ou recuar e virar. Com velocidade, Espaço em curva inicia a derrapagem. Em linha reta trava. |
| Esc na partida | Abrir definições e consultar Controlos. A partida continua. |
| M | Manter para ver a carta da Baía na versão de desenvolvimento |
| Tab | Manter para ver as classificações por equipa e os lugares livres |
| F1, F2/F3, F4 a pé | Reduzir movimento e clarões, ajustar sensibilidade, alternar campo de visão |
| P em Solo -Training | Alternar a simulação de jogadores |
| R, Q | Recarregar e alternar entre o modelo principal e a Brasa |
| Shift + Ctrl em movimento | Deslizar durante a corrida |
| T | Voltar à garagem e repor as cargas |
| B e H | Alternar som de confirmação e guia no ecrã |

Cada placa cai ao terceiro acerto e regressa após 1,6 s. Derruba a próxima em menos de três segundos para aumentar o multiplicador. O contador é individual e dura até saíres da partida. Na Baía, as teclas 1–7 escolhem o modelo e J muda o pendente. As seis opções principais partilham as 24 cargas. A Brasa mantém a sua reserva de 10. A troca conserva a contagem de cada reserva. A recarga começa automaticamente se mantiveres o botão premido quando esgotas as cargas. Experimenta os painéis laterais para comparar os sons de vidro, madeira, metal e betão.

O servidor valida acertos, danos, trocas, recargas, lugares, posse e entrega. O fogo amigo está desligado. Após quatro segundos sem sofrer dano começas a recuperar vida. Uma eliminação larga a mala e inicia uma espera de oito segundos. Ao regressar tens 2,5 s de proteção ou até voltares a disparar. As eliminações não decidem o resultado.

Com **F** podes sair mesmo em andamento, desde que haja espaço livre. Se não ficar ninguém ao volante, o carro segue por inércia até abrandar ou colidir. A condução é arcade, com câmara exterior, colisões, três lugares por equipa e animação das rodas. Os ocupantes não disparam e estão protegidos enquanto viajam. A IA joga a pé e usa percursos próprios do mapa. A tampa e as cores dos veículos ainda são provisórias. Esta versão destina-se a testes no PC de desenvolvimento e em rede local. Não inclui matchmaking, migração de anfitrião ou serviço público de partidas.

## Recursos do jogo

O Maré GT usa a carroçaria SportsCar da Epic, com os acabamentos da versão Impacto. O sistema de condução, o passe, a simulação de posse e a IA foram escritos para FUGA. Tools/drive_audio.py gera o motor, o alarme, a confirmação da bagageira e a buzina.

As malhas, materiais, texturas e animações em Content/Characters vêm dos recursos de desenvolvimento de primeira pessoa incluídos no Unreal Engine 5.9, em Templates/TemplateResources. O efeito de impacto deriva de DirectionalBurst, incluído no Niagara. Estes recursos da Epic destinam-se ao projeto Unreal e devem manter-se sujeitos à licença aplicável. O código de movimento, a garagem, o circuito, os sons de Tools/sounds.py e o grafo de áudio de Tools/effects.py fazem parte do FUGA.

## Validação

Na raiz, `.\Tools\Fuga.ps1 Test` executa a verificação curta. Escolhe um conjunto com `-Suite`. As provas no motor usam o executável interno do mesmo pacote Windows e registam o respetivo SHA-256. A validação falha se o binário mudar durante a execução.

| Conjunto | Cobertura |
|---|---|
| Rules | Regras em C++, geometria, trajetos e sons gerados |
| Smoke | Rules, Mostruário, passe e Varanda com dois processos |
| Game | Mostruário, passe, definições, derrapagem, saída em movimento, vista renderizada, varanda a 30/60/120, ronda solo, City e treino explícito |
| Network | Varanda com e sem atraso, Duel, Round, vagas, entradas, desconexões e três rondas 3v3 locais |
| All | Rules, Game e Network, sem duplicar os testes comuns |

A porta de ensaio predefinida é 17847. Usa `-Port` se estiver ocupada. Os ensaios automáticos correm no mesmo computador, com áudio desligado. As provas de rede usam processos reais, com rotinas de teste para preparar estados específicos. Para investigar um caso, podes selecionar um cenário da mesma versão.

```powershell
$app=(Resolve-Path .\Builds\FUGA\Windows\Fuga\Binaries\Win64\Fuga.exe).Path
.\Tests\Gallery.ps1 -Executable $app
.\Tests\Walkthrough.ps1 -Executable $app -Pair -Scenario Varanda -LagMs 40 -Port 17847
python -B Tests/teams.py --executable $app --port 17931
```

Para validar com som, acrescenta `-WithAudio` a Gallery.ps1 ou Walkthrough.ps1. Para guardar imagens, cria uma subpasta em `output/` na raiz do FUGA e passa o caminho em `-CaptureDirectory` e, no Walkthrough, ativa também `-Render`. O teste de equipas aceita `--pictures` seguido do caminho de uma subpasta em `output/`.

As secções seguintes são registos históricos. A validação da integração está no [registo de trabalho](Docs/Orquestracao.md).

### Expansão · validação de 12 de dezembro de 2026

| Verificação | Esperado | Observado | Estado |
|---|---|---|---|
| Arranque Win64 | Abrir no Mostruário com o catálogo real | FugaGalleryMode, 22 modelos e 120 recursos técnicos, incluindo 11 animações | Confirmado |
| Inspeção no editor e no pacote | Navegar pelos sete veículos e pelos cinco adereços sem perder o foco | O teste chegou ao passo 50. A pesquisa encontrou as 144 entradas de ensaio, incluindo as duas da variante temporária | Confirmado |
| Materiais da garagem | Mostrar vidros e jantes com os acabamentos corretos | A revisão visual levou à correção da ordem dos materiais. O primeiro pacote registou dados UV em falta. A nova verificação percorreu todos os materiais dos sete modelos sem erros | Confirmado |
| Guarda-roupa | Conservar as escolhas após guardar e descartar alterações canceladas | Manny manteve Oficina e Quinn guardou Maré Alta em perfis independentes no mesmo ficheiro de ensaio | Confirmado |
| Ronda solo no pacote | Carregar a escolha local e concluir a ronda | Com um perfil temporário de Quinn em Maré Alta, as capturas mostram os braços com a cor escolhida. O teste terminou no passo 12 com vitória e regresso à garagem | Confirmado |
| Material do cenário da Baía | Apresentar os elementos repetidos com o material previsto | O Unreal avisou que M_light pode usar o material predefinido por faltar a opção InstancedStaticMeshes. Rever o material partilhado ao integrar a Baía | Pendente |
| Modelos externos | Importar 15 GLB e reabrir o projeto no Blender | As três câmaras enquadraram toda a geometria dos modelos no Blender 4.5.15 | Confirmado |
| Experiência humana | Avaliar a navegação, o áudio e o encaixe em movimento | Testes automáticos sem som e revisão de capturas. Sem sessão humana nem revisão de todas as combinações em todas as poses | Por verificar |

Na próxima sessão de jogo, observar se as pessoas encontram o guarda-roupa e conseguem guardar e recuperar o visual sem ajuda.

### Mostruário original · validação de 12 de dezembro de 2026

| Verificação | Esperado | Observado | Estado |
|---|---|---|---|
| Compilação | Editor e jogo Win64, com os dois mapas | FugaEditor e Fuga compilaram. O empacotamento terminou com sucesso | Confirmado |
| Arranque do pacote sem variante de teste | Modo local e catálogo do projeto | FugaGalleryMode, 10 modelos e 115 recursos, incluindo 11 animações | Confirmado |
| Pesquisa no motor e no pacote | Cada nome devolve a respetiva entrada. Uma personagem adicional entra no grupo 3 | As 127 entradas de ensaio foram encontradas. Visitante usa o registo de Manny em memória. A pesquisa por mare gt devolveu os dois carros | Confirmado |
| Inspeção e comparação | Manter a escala e a posição no regresso | Dois Maré GT à escala original, abertura das tampas, zoom e reposição. O regresso preservou a posição e a orientação | Confirmado |
| Movimento e clarões | Reproduzir a pedido. F1 impede animação e efeito na placa | A personagem animou, a placa inclinou e o efeito foi criado. A redução bloqueou o movimento e o efeito da placa sem mudar o modo de renderização | Confirmado |
| Duas visitas | Voltar ao menu sem criar a ronda | Os cinco grupos responderam. As duas visitas terminaram no menu sem estado de ronda, personagens jogáveis ou bots | Confirmado |
| Ronda a solo no pacote | Entrada direta na Baía, entrega e reinício | Walkthrough terminou no passo 12 com vitória e regresso à garagem | Confirmado |
| Audição e experiência humana | Avaliar volume, conforto e navegação sem instruções | Testes automáticos com som desligado e revisão de imagens a 1152 × 720. Sem sessão humana | Não verificado |

A próxima decisão é manter ou ajustar a distância entre expositores. Observar se alguém consegue selecionar e comparar os dois carros a partir da vista geral sem ajuda.

### Resultados da 0.4 em 12 de dezembro de 2026

Passaram os cinco testes de geometria e áudio e as regras em C++. Na versão Windows, Round terminou com entrega e reinício em rede local e a solo. O teste detetou a placa vertical com três segmentos após 1,88 s em rede e 1,87 s a solo, incluindo a animação de subida. O duelo confirmou a condução, a queda com física, a perda e recolha da mala e o reaparecimento. Os testes correram na mesma máquina com o som desligado. Faltam a avaliação auditiva e um ensaio com latência externa.

### Histórico da versão 0.3

A versão 0.3 foi reaberta no editor com 1817 elementos de cenário, seis pontos de partida, seis alvos, 23 materiais e 14 sons.

Na validação local de 12 de dezembro de 2026, Round confirmou a entrega e o reinício nos dois processos. Duel confirmou uma eliminação, a queda na varanda, a recolha da mala pelo rival e o reaparecimento. Pass confirmou uma interceção na bagageira adversária, retirada e largada. City confirmou uma vitória dos bots de Nascente com o jogador parado na garagem. No teste de câmara, a captura de Tab mostrou a redução de movimento ativa, sensibilidade 0,11 e campo de visão de 98 graus.

Na volta a solo com redução de movimento e clarões, Poente completou a entrega e regressou à garagem. Estas verificações não medem a qualidade subjetiva do som, o equilíbrio entre equipas nem o efeito de latência de uma ligação externa. A interceção automática foi testada com o carro parado.

**Testes humanos e ensaios adicionais**

1. Compilar, gerar o mapa e verificar luz, escala, colisões, ações e som em Solo. Confirmar que os três acertos numa placa produzem uma única confirmação final e que ela reaparece.
2. Em Pair, verificar garagens opostas, movimento visível de ambos os lados e regresso à garagem. Disputar a mala no mesmo instante e confirmar um único dono.
3. Sair com o cliente que transporta a mala. Confirmar que a mala fica acessível e que o anfitrião consegue concluir e repetir a ronda. Voltar a ligar.
4. Empacotar e repetir numa build independente. Medir a latência e os tempos de percurso antes de considerar o mapa validado.

## Origem dos recursos

A geometria da Baía, as cores, a planta e os sons sintetizados foram criados para o projeto. O gerador usa o cubo básico do Unreal e os materiais de Tools/build_baia.py. O Mostruário segue a especificação [FUGA v5](../.outputs/FUGA-prompt.md).
