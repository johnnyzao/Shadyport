# Doca 07 · revisão FPS

> **Arquivo · 18 de dezembro de 2026.** A primeira pessoa foi retirada do jogo. As secções sobre ADS, braços e vista de primeira pessoa ficam como histórico; as decisões estão em [Futuro · Primeira pessoa](Futuro/PrimeiraPessoa/README.md). A precisão e a dispersão das armas continuam a valer na terceira pessoa.

A direção e a integração FPS passam para Fernando Pessoa. Animação e áudio trabalharam em paralelo. A decisão de identidade sonora e de equilíbrio competitivo pertence ao jogador.

## Precisão em primeira pessoa

A trajetória central segue a mira em repouso, agachado, em marcha lenta e em ADS, mesmo durante as séries. A variação da marcha normal aumenta em corrida e no deslize. O leque da Salina e o grupo do Basalto mantêm o centro como referência. O impulso visual em posição estável fica em 8,5% da base antes do ajuste da mira. A câmara deixa de receber o impulso nessa posição.

**Shift** mantém a corrida sem mira. **Alt esquerdo** permite andar devagar sem a mira. O botão direito abranda o movimento e **Shift** com a mira aberta reduz ainda mais a velocidade. A Baía usa os mesmos limites de velocidade no jogador e no servidor. A Doca mede o deslocamento depois de verificar os limites da sala.

## Jogar a comparação

Escolhe **Campo de treino** no menu. Escolhe **2** para a Brasa e carrega em **F7**. O exercício começa com as cargas cheias, no ponto de partida, com as placas fixas. Mostra a entrada do modelo, a mira, a saída da mira, uma pressão de um segundo e a recarga. Também funciona nos outros seis. Esc interrompe o exercício.

Para repetir sem nome e sem som, usa **H** e **B**, depois **1, F7** e **3, F7**. As posições iniciais e o tempo comandado são iguais. Na Vaga a placa central volta a subir enquanto a ação se repete. Na Salina, na posição de partida, três trajetórias encontram placas. Cada uma pode falhar de forma independente. Só conta um acerto por ação, mesmo com três placas. H também esconde o nome no painel da pausa. Uma pessoa pode escolher o modelo para outra o reconhecer.

- **WASD**, **Shift** e rato controlam o movimento, a corrida e a vista. Usa **Ctrl esquerdo** para agachar ou, durante a corrida, deslizar. Mantém Ctrl para acabar agachado. O botão esquerdo ativa o modelo. Mantém o direito para aproximar a vista.
- **R** inicia a recarga. **Esc → Reiniciar série** limpa os resultados e repõe as placas. **M** altera o movimento dos alvos. O campo de visão é fixo em 94° para todos os jogadores.
- **Tab** abre a pausa. **1 a 7** selecionam os sete modelos. A **roda** percorre os modelos. **K** abre os acessórios do modelo ativo. **J** alterna entre nenhum pendente, Farol e Maré.
- **F6** prepara os sete modelos com carga parcial, vazios, sem reserva ou cheios, por esta ordem a partir do arranque. Repõe a posição e a pontuação. É uma preparação explícita de treino.
- **F8** alterna a referência sintetizada e as duas misturas de estudo em Vaga e Salina. **L** reproduz uma ação isolada. **F9** muda o tratamento acústico. **F10** muda a perspetiva de audição local para uma fonte afastada simulada. **F7** repete o exercício com a escolha atual. B volta a ligar o som se estiver desligado.

## Fichas provisórias de jogo

As únicas categorias que a implementação anterior distinguia na partida eram a Brasa compacta e os seis desenhos do espaço principal. A classificação abaixo é uma proposta de jogabilidade para a Doca 07. Os nomes de classe descrevem o ensaio. A fotografia fornecida identifica a Brasa, modelo 02.

| Modelo | Classe fictícia | Clique e pressão | Ritmo na Doca | Recuperação visual | Carga + reserva | Recarga parcial e em vazio | ADS sobre 84° | Assinatura sonora em revisão |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 01 Vaga | Rifle contínua | Um evento, mantém para repetir | 146 ms, placa volta em 420 ms | 170 ms | 12 + 36 | 1,15 s ou 1,43 s | 62°, anel aberto | Ataque definido e corpo médio, A/B |
| 02 Brasa | Compacta semiautomática | Um evento, requer largar | 50 ms, placa volta em 720 ms | 150 ms | 8 + 24 | 0,92 s ou 1,15 s | 67°, anel aberto | Estalido seco, síntese |
| 03 Salina | Shotgun de leque | Uma ação imediata com sete trajetórias em cone, uma ao centro e seis num anel de 0,065 rad | 720 ms, placas voltam em 1,25 s | 190 ms, arco mais largo | 4 + 12 | 0,55 s por unidade, mais 0,15 s na primeira em vazio | 60°, anel aberto | Corpo oco na referência, A/B |
| 04 Falésia | Rifle de precisão | Uma ação por pressão | 820 ms, placa volta em 1,55 s | 270 ms | 5 + 15 | 1,49 s ou 1,80 s | 45°, círculo largo | Ataque grave com ressalto, síntese |
| 05 Duna | Carabina de rajada | Série de até três eventos por pressão, mesmo ao largar | 103 ms entre eventos, recuperação de 580 ms após o último | 210 ms por impulso | 9 + 27 | 1,33 s ou 1,56 s | 63°, anel aberto | Corpo denso e cauda texturada, síntese |
| 06 Norte | Automática ligeira | Um evento, mantém para repetir | 88 ms, placa volta em 320 ms | 130 ms | 16 + 48 | 0,81 s ou 1,00 s | 65°, anel aberto | Vibração curta, síntese |
| 07 Basalto | Pulso triplo | Clique imediato com três trajetórias próximas, requer largar | 930 ms, placa volta em 1,83 s | 250 ms | 3 + 9 | 0,73 s por unidade, mais 0,21 s na primeira em vazio | 66°, anel aberto | Pancada grave e cauda quente, síntese |

### Cargas e interrupções

Cada modelo guarda a sua carga, reserva e tempo de espera na sessão local. A recarga transfere apenas o que falta e o que a reserva permite. A animação e a barra começam em R, a pista de manuseamento entra aos 24% de cada ciclo e a carga muda no fim. Repetir R durante o ciclo é ignorado. A carga cheia e a reserva vazia impedem o arranque. Ao trocar de modelo, abrir a pausa ou entrar em mira, a parte inacabada é cancelada. As unidades já transferidas ficam no modelo. Na Salina e no Basalto o clique também interrompe o ciclo se já houver uma unidade disponível e a recuperação tiver terminado. Em vazio, usa R. A pausa trava o tempo do treino.

Cada arma tem o seu carregador e gasta balas da mochila (19/12/2026). O servidor retira-as no fim da recarga, começando pela pilha mais pequena.

| Tipo | Armas | Carregador | Pilha na mochila |
| --- | --- | --- | --- |
| Rifle | Dune, Breaker | 30 | 120 |
| SMG | Northwind, Riptide | 24 | 144 |
| Pistola | Ember (semiautomática, 50 ms) | 12 | 60 |
| Pistola | Anchor (tiro a tiro, 450 ms) | 7 | 60 |
| Shotgun | Basalt (tiro único, 930 ms) | 12 | 24 |
| Shotgun | Brine (bomba) | 6 | 24 |
| Sniper | Crag | 1 | 15 |

As balas de cada arma ficam nela quando a guardas, trocas ou largas. Uma troca a meio cancela a recarga sem gastar nada. Cada vida começa com a Dune e a Ember lendárias, carregadas, e pelo menos uma pilha para cada arma equipada. Na Zona de Testes, o balcão de equipamento (**F3**) tem a secção **Balas**. Na Baía ainda não há balas no saque nem na loja. Ao cair, o jogador larga as que tem. Ao vender no cais, fica com elas. Os bots e os modos sem mochila não gastam reserva. As tabelas estão em `ShadyportFps::Magazines` e em `ShadyportFieldGrid.cpp`. O teste é `Tests/field_inventory.py --reload` e `--shop`.

Cada tiro larga a cápsula vazia do calibre da arma, com as cores dos ícones de munição. São cilindros simples, desenhados em cada ecrã a partir de `RemotePulse`, sem dados novos na rede. Há no máximo 48 ao mesmo tempo, a menos de 30 m da câmara, e desaparecem ao fim de 3,5 segundos. O aspeto está em `ShadyportCasings.cpp` e o ponto de saída em `ShadyportAccessories::Port`, que usa o `Layout` de cada modelo. O teste é `Tests/field_inventory.py --casings`.

A Baía conserva os dois espaços replicados, o da arma principal e o da pistola. O servidor valida o ritmo, os contactos e a recarga. As trajetórias de uma mesma ação chegam juntas ao observador, com um evento sonoro. O mesmo ator conta uma vez por ação. A Doca inicia o padrão de dispersão a cada pressão. Na Baía o índice vem da carga usada no espaço partilhado. Os tempos de recarga e as reservas acima são os da Doca.

### Manuseamento e acessórios · revisão B

Os sete modelos usam os perfis de movimento de `ShadyportViewHandling.h`, combinados com as animações do esqueleto existente. A corrida, a passagem para deslize e o regresso à mira usam transições graduais. Não há novos clips de terceira pessoa. A [coleção aprovada](Estaleiro/Acessorios/index.html#bruma-baixa) está integrada na Doca 07, no Mostruário e na Baía.

### Equipar os nove acessórios

Na Doca 07 escolhe um modelo com **1–7**. Usa **K** ou abre **Tab** e clica em **Acessórios**. Seleciona uma peça por linha com o rato ou com setas e **Enter**. Cada escolha fica guardada no perfil local para esse modelo. **Original** limpa uma linha. **Backspace** repõe as três. **Esc** ou **K** regressa ao treino. Os modelos começam com o aspeto aprovado, sem as peças opcionais.

| Família | Comum | Épico | Lendário |
|---|---|---|---|
| Mira | Boia | Vigia do Farol | Astrolábio |
| Carregador | Dobra do Cais | Estiva Dupla | Pôr do Sol |
| Boca | Concha | Rebojo | Bruma Baixa |

A Vigia do Farol e o Astrolábio aproximam mais a vista no jogo. A Bruma Baixa baixa o volume da ação local e remota. Os carregadores épico e lendário mudam só o aspeto. A capacidade de cada arma é o máximo. A troca nunca concede carga gratuita.

A seleção é guardada em GameUserSettings, na secção Shadyport.Estaleiro. A personagem comunica-a ao servidor quando entra em jogo. Cada jogador vê os acessórios do outro. O servidor aplica os limites do catálogo. Os ficheiros aprovados estão em [Models](../Assets/Armas/Estaleiro/Modelos/Acessorios), [Arte](../Assets/Armas/Estaleiro/Arte/Acessorios) e [Content](../Content/Shadyport/Estaleiro/Acessorios). O importador é [import_estaleiro_acessorios.py](../Tools/import_estaleiro_acessorios.py). A galeria documenta o desenho e as decisões locais do estudo, sem escrever no perfil do jogo.

As provas específicas estão em `Tests/Gallery.ps1 -DebugGame -Range -Accessories -FixedStep -Fps 60` e `Tests/Walkthrough.ps1 -DebugGame -Render -Pair -Scenario ViewTest -Accessories -RemoteMotion -CaptureDirectory output/estaleiro-rede`.

Para repetir os testes a partir da raiz com o módulo DebugGame atualizado, usa `Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Fps 30` e `Tests/Walkthrough.ps1 -DebugGame -Scenario HandlingTest -Render -NoCapture`. O primeiro verifica também a Salina com o centro indisponível. O segundo reposiciona o jogador e prepara o estado vazio, enviando os restantes comandos pelas teclas de jogo.

### Áudio

[Proveniência, licenças e geração dos estudos](../Assets/Armas/Estaleiro/Audio/EstudosFPS/README.md). As duas misturas são selecionáveis apenas para os dois modelos do ensaio. As restantes referências são as sete composições sintetizadas já existentes. A perspetiva afastada da Doca é uma simulação local. Na Baía, o jogador local ouve a sua ação e o evento remoto reproduz o som só nos outros clientes.


## Histórico anterior à revisão B · capturas e resultados

### Comparar as capturas nativas

A [Brasa anterior](../.artifacts/fps07-original-1280/model-2.png) e a [Brasa atual](../.artifacts/fps07-60/model-2-rest.png) foram captadas a 1280 × 800 na Doca 07. A versão anterior estava com placas móveis. A nova usa placas fixas. Os ficheiros mostram a diferença de mãos e de enquadramento, sem pretender comparar a pontuação.

Na prova sem som nem nome, compara a [Vaga](../.artifacts/fps07-60/blind-1.png) com a [Salina](../.artifacts/fps07-60/blind-3.png). O botão esquerdo atua durante um segundo comandado a partir da posição inicial. Compara o que acontece às placas 02, 03 e 04. A Vaga emite sete eventos e a Salina um. O resultado de três placas derrubadas pode ser igual nas duas, porque na Vaga a mesma placa volta a subir. Foi por isso que se passou a contar eventos, placas e tempos separadamente.

| Modelo | Vista normal | Mira | Ação | Recarga | Corrida | Outro jogador |
| --- | --- | --- | --- | --- | --- | --- |
| 1 · Vaga | [Repouso](../.artifacts/fps07-60/model-1-rest.png) | [ADS](../.artifacts/fps07-60/model-1-ads.png) | [Impulso](../.artifacts/fps07-60/model-1-action.png) | [Parcial](../.artifacts/fps07-60/model-1-reload.png) | [Passada](../.artifacts/fps07-60/model-1-run.png) | [Baía](../.artifacts/fps07-pair/Remote-1.png) |
| 2 · Brasa | [Repouso](../.artifacts/fps07-60/model-2-rest.png) | [ADS](../.artifacts/fps07-60/model-2-ads.png) | [Impulso](../.artifacts/fps07-60/model-2-action.png) | [Parcial](../.artifacts/fps07-60/model-2-reload.png) | [Passada](../.artifacts/fps07-60/model-2-run.png) | [Baía](../.artifacts/fps07-pair/Remote-2.png) |
| 3 · Salina | [Repouso](../.artifacts/fps07-60/model-3-rest.png) | [ADS](../.artifacts/fps07-60/model-3-ads.png) | [Impulso](../.artifacts/fps07-60/model-3-action.png) | [Parcial](../.artifacts/fps07-60/model-3-reload.png) | [Passada](../.artifacts/fps07-60/model-3-run.png) | [Baía](../.artifacts/fps07-pair/Remote-3.png) |
| 4 · Falésia | [Repouso](../.artifacts/fps07-60/model-4-rest.png) | [ADS](../.artifacts/fps07-60/model-4-ads.png) | [Impulso](../.artifacts/fps07-60/model-4-action.png) | [Parcial](../.artifacts/fps07-60/model-4-reload.png) | [Passada](../.artifacts/fps07-60/model-4-run.png) | [Baía](../.artifacts/fps07-pair/Remote-4.png) |
| 5 · Duna | [Repouso](../.artifacts/fps07-60/model-5-rest.png) | [ADS](../.artifacts/fps07-60/model-5-ads.png) | [Impulso](../.artifacts/fps07-60/model-5-action.png) | [Parcial](../.artifacts/fps07-60/model-5-reload.png) | [Passada](../.artifacts/fps07-60/model-5-run.png) | [Baía](../.artifacts/fps07-pair/Remote-5.png) |
| 6 · Norte | [Repouso](../.artifacts/fps07-60/model-6-rest.png) | [ADS](../.artifacts/fps07-60/model-6-ads.png) | [Impulso](../.artifacts/fps07-60/model-6-action.png) | [Parcial](../.artifacts/fps07-60/model-6-reload.png) | [Passada](../.artifacts/fps07-60/model-6-run.png) | [Baía](../.artifacts/fps07-pair/Remote-6.png) |
| 7 · Basalto | [Repouso](../.artifacts/fps07-60/model-7-rest.png) | [ADS](../.artifacts/fps07-60/model-7-ads.png) | [Impulso](../.artifacts/fps07-60/model-7-action.png) | [Parcial](../.artifacts/fps07-60/model-7-reload.png) | [Passada](../.artifacts/fps07-60/model-7-run.png) | [Baía](../.artifacts/fps07-pair/Remote-7.png) |

### Excertos do misturador do Unreal

Cada excerto começa com a seleção do modelo, seguida de uma ação isolada, pressão contínua, recarga e troca para a Brasa. A referência sintetizada mantém o mesmo tratamento nos dois ambientes. As diferenças de ambiente aplicam-se a A e B. O som completo está em [range.wav](../.artifacts/fps07-live/range.wav) e a primeira parte com os sete modelos em [models.wav](../.artifacts/fps07-live/models.wav).

| Modelo | Ambiente | Referência | Estudo A | Estudo B |
| --- | --- | --- | --- | --- |
| Vaga | Interior | [Síntese](../.artifacts/fps07-live/Vaga-Ref-In.wav) | [A](../.artifacts/fps07-live/Vaga-A-In.wav) | [B](../.artifacts/fps07-live/Vaga-B-In.wav) |
| Vaga | Exterior | [Síntese](../.artifacts/fps07-live/Vaga-Ref-Out.wav) | [A](../.artifacts/fps07-live/Vaga-A-Out.wav) | [B](../.artifacts/fps07-live/Vaga-B-Out.wav) |
| Salina | Interior | [Síntese](../.artifacts/fps07-live/Salina-Ref-In.wav) | [A](../.artifacts/fps07-live/Salina-A-In.wav) | [B](../.artifacts/fps07-live/Salina-B-In.wav) |
| Salina | Exterior | [Síntese](../.artifacts/fps07-live/Salina-Ref-Out.wav) | [A](../.artifacts/fps07-live/Salina-A-Out.wav) | [B](../.artifacts/fps07-live/Salina-B-Out.wav) |

### Âmbito dos testes

Na Doca, o ensaio usa os eventos do controlador, confere a montagem no esqueleto, a identidade da malha, o consumo por ação, o estado a meio e no fim da recarga, a conservação da soma e os cancelamentos. Exercita a carga cheia, a reserva vazia e a repetição de R. Confere o tempo de regresso da mira, a projeção da placa central a um píxel do centro e a folga da caixa do modelo. Verifica ainda o impulso visual, a criação de rastos e a alternância entre Farol, Maré e sem pendente.

O ViewTest em rede verifica seleção replicada, carregadores parciais inalterados e malha remota presa ao encaixe da mão. A carga do outro jogador só é inspecionada no servidor. A opção `-RemoteMotion` acrescenta doze amostras da Brasa em terceira pessoa no cliente. O anfitrião joga sem áudio e o cliente grava a mistura da Baía com `-WithAudio`. A aprovação de contacto, materiais, texturas e som cabe ao jogador.

### Como repetir

A partir da raiz no PowerShell, usa as opções abaixo para o módulo DebugGame. A prova de áudio requer Python com NumPy e pyloudnorm. A comparação remota usa também SciPy. O ensaio com gravação já executa a medição. O comando de Python permite repeti-la depois. Os testes escrevem as imagens e o som da Doca na pasta indicada. Para comparar os limites, repete o comando de treino com pastas distintas e altera `-Fps`, `-Width`, `-Height` e `-RangeFov`.

```powershell
$destino = New-Item -ItemType Directory -Force -Path output/revisao-doca
.\Tests\check.ps1
.\Tests\Gallery.ps1 -DebugGame -Range -WithAudio -CaptureDirectory $destino.FullName -Fps 60 -Width 1280 -Height 800 -RangeFov 84
python -B Tests/measure_range.py $destino.FullName
.\Tests\Gallery.ps1 -DebugGame
.\Tests\Walkthrough.ps1 -DebugGame -Scenario ViewTest -Render -CaptureDirectory $destino.FullName
.\Tests\Walkthrough.ps1 -DebugGame -Scenario ViewTest -Pair -Render -CaptureDirectory $destino.FullName
.\Tests\Walkthrough.ps1 -DebugGame -Scenario ViewTest -Pair -RemoteMotion -Render -WithAudio -LagMs 60 -CaptureDirectory $destino.FullName
.\Tests\Walkthrough.ps1 -DebugGame -Scenario Duel -Pair
.\Tools\Shadyport.ps1 Live -Range -RangeModel 2
```

## Matriz de validação técnica

**P** significa passou, **F** falhou e **T** por testar. A classe é uma hipótese de jogo. Cada resultado vale para o teste descrito acima. A aprovação artística dos sete modelos em movimento e das propostas sonoras está pendente. Os desenhos mantêm a aprovação anterior.

| Modelo | Classe | Clique | Manter | Mãos¹ | Parcial | Vazio | Interrupção | ADS | Recuo | Áudio² | Rastos | Acessórios | Rede³ |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Vaga | Rifle contínua | P · 1 | P · repete | P | P | P | P | P | P | P · A/B | P | P | P |
| Brasa | Compacta | P · 1 | P · 1 | P | P | P | P | P | P | P · ref. | P | P | P |
| Salina | Shotgun de leque | P · 1 | P · 1 | P | P | P | P | P | P | P · A/B | P | P | P |
| Falésia | Precisão | P · 1 | P · 1 | P | P | P | P | P | P | P · ref. | P | P | P |
| Duna | Rajada | P · 3 | P · 3 | P | P | P | P | P | P | P · ref. | P | P | P |
| Norte | Automática ligeira | P · 1 | P · repete | P | P | P | P | P | P | P · ref. | P | P | P |
| Basalto | Carga | P · 0 | P · 1 | P | P | P | P | P | P | P · ref. | P | P | P |

1. Mãos cobre ligação ao esqueleto e poses amostradas. **T** para a continuidade de todos os fotogramas, incluindo eventuais interseções de dedos, e para as transições remotas dos outros seis modelos. Na Brasa foram revistas amostras da ação e de três fases da recarga no cliente. A revisão independente sinalizou a proximidade da mão de apoio da Brasa como ponto de atenção estética. A imagem antiga mostrava o modelo apoiado em blocos. O novo conjunto usa mãos articuladas no mesmo esqueleto da Baía.
2. Áudio cobre carregamento, acionamento e captação no motor. **T** para propostas com gravações nos cinco modelos que conservam a referência sintetizada e para a audição simultânea em dois clientes da Baía. Na Brasa foi ouvida a mistura do cliente que observa o anfitrião. O ensaio A/B usa troca, ação isolada, pressão contínua, recarga e saída. A primeira seleção da Vaga pode começar diretamente na ação isolada porque já estava equipada.
3. Rede cobre seleção, encaixe remoto e conservação da carga em dois processos. Na Brasa inclui também movimento e áudio remoto. **T** para uma sessão completa com latência e perdas, para ensaios com sete reservas na partida e para reconhecimento humano às cegas. As sete reservas só estão implementadas no treino.

## Diagnóstico e decisão

O treino anterior tratava os sete modelos com o mesmo evento por clique, guardava pontuação e não possuía um estado de recarga. As imagens dos modelos mudavam, mas a prova anterior podia passar sem nunca comparar as respostas a uma pressão contínua. R repunha a pontuação. A luva era composta por volumes separados, o botão direito alterava o campo de visão e o desenho no ecrã, e os sete WAV vinham do gerador de síntese.

Na Baía, `bCompact` distingue dois espaços de jogo. `Charge` pertence à arma principal equipada. `SpareCharge` pertence à Brasa. São carregadores replicados ao respetivo dono. `SyncMagazines` guarda as balas no próprio item (`Loaded`) e `TakeFieldAmmo` retira-as da mochila no fim do ciclo. A apresentação usa o mesmo catálogo, encaixe, esqueleto e animações de base.

O centro da câmara permanece estável no treino. O impulso e o retorno são aplicados ao conjunto de mãos e modelo e à abertura do cursor. A mira aproxima e recentra o modelo abaixo da placa, com um marcador digital. A Falésia continua com a lente opaca na malha original. A ampliação não simula uma lente ótica transparente. A Doca reutiliza o trabalho de contacto da equipa de física, incluindo as amostras de quatro materiais fora das pistas. Os acabamentos e as texturas originais foram conservados.

## Resultados de 12 de dezembro

A compilação DebugGame 7707 do ShadyportEditor tem SHA-256 `2A6E3720E2E72A0ED844ED6E1CA5EB17C3C07393A2C47A4BD85002EE32CB260A`. Passaram [check.ps1](../.artifacts/fps07-check.log), o [Mostruário, passo 74](../.artifacts/fps07-gallery2.log), o [ViewTest a solo, passo 12](../.artifacts/fps07-solo.log), o [ViewTest em dois processos, passos 8 e 8](../.artifacts/fps07-testPair.log) e o [Duel, passos 6 e 8](../.artifacts/fps07-duel.log). O Mostruário falhou primeiro no passo 49 porque o modo Multiprocess do Unreal suprime a escrita de configuração. O ensaio passou depois de isolar o perfil temporário e autorizar a sua escrita nesse processo.

### Ritmo de jogo

| Teste | Janela e campo de visão inicial | Fotogramas amostrados | Média no relógio de jogo | Pressão Vaga e Salina | Eventos | Placas baixadas |
| --- | --- | --- | --- | --- | --- | --- |
| [Limite 30](../.artifacts/fps07-30/range-test.log) | 1152 × 720, 94° | 1348 | 23,01 FPS | 1,006 e 1,013 s | 7 e 1 | 2 e 3 |
| [Limite 60 com áudio](../.artifacts/fps07-60/range-test.log) | 1280 × 800, 84° | 6476 | 57,31 FPS | 1,008 e 1,002 s | 7 e 1 | 3 e 3 |
| [Limite 120](../.artifacts/fps07-120/range-test.log) | 960 × 600, 104° | 2020 | 33,93 FPS | 1,293 e 1,022 s | 7 e 1 | 3 e 3 |
| [Simulação 30](../.artifacts/fps07-fixed30/range-test.log) | 960 × 540, 84° | 1742 | 30 Hz | 1,000 e 1,000 s | 7 e 1 | 3 e 3 |
| [Simulação 60](../.artifacts/fps07-fixed60/range-test.log) | 960 × 540, 84° | 3407 | 60 Hz | 1,000 e 1,000 s | 7 e 1 | 3 e 3 |
| [Simulação 120](../.artifacts/fps07-fixed120/range-test.log) | 960 × 540, 84° | 6804 | 120 Hz | 1,000 e 1,000 s | 7 e 1 | 3 e 3 |

Os três limites usam o número de fotogramas dividido pela soma dos intervalos do jogo sem pausa. Houve outras compilações e instâncias em paralelo. A prova de 120 FPS teve uma quebra durante a pressão da Vaga. O comando de um segundo tem um limite interno, mas a leitura da libertação ocorreu 293 ms depois. A 30 FPS a placa central rearmou a tempo de dois acertos. As resoluções, o áudio e a carga da máquina variaram. Estes números não medem a capacidade máxima da placa gráfica.

Para isolar a cadência, a segunda série usa o passo fixo do motor sem áudio, com tudo o resto constante. Os três testes passaram o passo 109. Em todos, no primeiro fotograma a partir dos 70 ms a Vaga baixou apenas a placa central e a Salina baixou também as duas vizinhas. As capturas de [mira, recarga, repouso e corrida em 16:9](../.artifacts/fps07-fixed120/review.jpg) seguem a ordem dos sete modelos.

```powershell
foreach ($hz in 30,60,120) {
    $pasta = New-Item -ItemType Directory -Force -Path "output/doca-fixa-$hz"
    .\Tests\Gallery.ps1 -DebugGame -Range -CaptureDirectory $pasta.FullName -FixedStep -Fps $hz -Width 960 -Height 540 -RangeFov 84
}
```

### Mistura e audição

A [prova final com áudio](../.artifacts/fps07-live/range-test.log) passou o passo 168 com o módulo conjunto 7193, SHA-256 `CFA89C999EDD2525AA7FEAE0A427B080FFFEA34C0E65B57F795363271D1166C3`. O limite era 60 FPS a 1280 × 800 e 84°. Foram medidos 57,22 FPS no relógio de jogo ao longo de 6463 fotogramas. A Vaga emitiu sete eventos em 1,004 s. A Salina emitiu um em 1,000 s. A janela de jogo aberta na Brasa carregou o módulo 7707 e os mesmos recursos de áudio. Ambas as versões correram a prova FPS.

| LUFS da ação isolada | Referência | A | B | Diferença A/B |
| --- | --- | --- | --- | --- |
| Vaga interior | −31,37 | −31,90 | −31,91 | 0,01 LU |
| Vaga exterior | −31,37 | −31,90 | −31,86 | 0,04 LU |
| Salina interior | −31,92 | −31,91 | −31,90 | 0,01 LU |
| Salina exterior | −31,92 | −31,92 | −31,90 | 0,02 LU |

O [CSV do misturador](../.artifacts/fps07-live/mix.csv) regista LUFS em 1,25 s alinhados ao ataque, LUFS da sequência completa e pico de amostra. A maior diferença com a referência na ação isolada foi de 0,54 LU. A diferença entre as sequências completas A e B chega a 1,00 LU. O maior pico dos doze excertos foi −8,93 dBFS. A saída registou dois avisos de falta de dados no misturador, um na primeira parte e outro durante a Salina B de exterior. Os doze excertos têm pelo menos cinco segundos. Uma gravação anterior com cortes foi excluída e motivou o teste de duração.

Ouvi os doze excertos captados pelo motor numa redução para mono a 16 kHz. A referência soa curta e uniforme. Na Vaga, A deixa uma cauda mais presente entre eventos, B separa melhor cada ataque. Na Salina, A tem mais ressonância logo após o ataque, B deixa mais espaço à fivela da recarga. As últimas trocas para a Brasa voltam ao sinal sintetizado. Esta audição não avalia a imagem estéreo, o posicionamento entre jogadores ou a resposta dos teus auscultadores. A escolha de direção continua aberta.

### Atalho e rede

O atalho opcional `Tools/Atalhos/Shadyport Campo de Treino.lnk` executa `Tools/Shadyport.ps1 Live -Range` com UE 5.9. Com a Doca 07 DebugGame em execução, o atalho dá foco à sessão existente e indica o módulo que o processo carregou. Uma sessão nova começa com a Vaga ou com o modelo pedido. O manifesto da raiz pode mudar durante uma compilação de outra frente.

A [repetição em dois processos com atraso configurado de 60 ms](../.artifacts/fps07-lag.log) passou o passo 8 dos dois lados, com 13 e 4 cargas nas sete trocas. O parâmetro PktLag foi confirmado no servidor. Não foi medido o tempo de ida e volta. A [vista remota](../.artifacts/fps07-lag/review.jpg) e o [ensaio de mira a 74°](../.artifacts/fps07-shortcut/review.jpg) usam o módulo 8414, SHA-256 `9961230A81AF75852BB09BDED91C43CBD9012A9A12E58E0523F02BA2DB31A845`. A prova a 74° passou o passo 109. O teste de rede não injeta perda de pacotes.

A repetição final da Doca a 30 Hz e 960 × 540 passou o passo 109. O registo do motor e o hash inicial da prova confirmam o módulo 8417, SHA-256 5E5AD380DF981FC71D08B372054CE0DF85BB0BB0B8DC91FDCE1852DAC984E6E6. O teste só certifica o hash do lançador quando o módulo carregado coincide com o esperado antes do arranque. A janela do jogador manteve-se no módulo 7707.

### Brasa em movimento no cliente · 12 de dezembro

O módulo DebugGame 8854, SHA-256 `7F5F3975117D14B5847ED797026571B8BF378082CE8F569556A0DAECE241E623`, passou os passos 8 no anfitrião e 20 no cliente [sem atraso adicional](../.artifacts/fps07-motion8854-zero/motion.log) e [com PktLag de 60 ms](../.artifacts/fps07-motion8854/motion.log). As sete seleções conservaram 13 e 4 cargas. Só depois começaram as transições da Brasa.

Nas [doze amostras](../.artifacts/fps07-motion8854/review.jpg), a marcha a 560 e a corrida a 860 unidades por segundo usam o mesmo ciclo. O anfitrião entrou e saiu da vista aproximada. O cliente manteve a pose de repouso durante essa transição e a ação. A recarga avançou em três amostras e regressou ao repouso. A mão de apoio parece afastada durante a corrida. A perspetiva lateral e as oclusões não permitem excluir interseções entre amostras.

O cliente recebeu um evento do outro jogador por ensaio. A comparação com a referência da Brasa encontrou uma ocorrência dominante [sem atraso adicional](../.artifacts/fps07-motion8854-zero/RemoteMix.wav) e [com 60 ms configurados](../.artifacts/fps07-motion8854/RemoteMix.wav), com picos de −26,25 e −26,02 dBFS. O teste rejeitou silêncio e uma cópia sobreposta com um segundo de desfasamento. A análise ignora picos a menos de 100 ms do máximo e pode não distinguir duplicações muito próximas.

A posição do som na gravação excedeu em 214 e 247 ms o tempo decorrido até à observação do evento no cliente. Os relógios da gravação e do jogo são distintos. Falta isolar o efeito das filas do motor e medir a sincronização na saída física. Sem perdas induzidas, sem avaliação espacial e sem medição do tempo de ida e volta.
