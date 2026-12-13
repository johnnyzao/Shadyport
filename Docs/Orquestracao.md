# FUGA · Orquestração

Conversa principal · Líder no BitBuddies · 12 de dezembro de 2026

O projeto principal é a pasta que contém [Fuga.uproject](../Fuga.uproject). A coordenação passou para a conversa do líder na pasta FUGA. O orquestrador original mantém o histórico na pasta superior, Projects. As ligações abaixo são relativas a este documento.

## Organização aplicada · 12 de dezembro de 2026

**Arranque.** [Jogar FUGA](Organizacao-FUGA.md) abre o menu de desenvolvimento. O instalador `Tools/Atalhos.ps1` cria uma única entrada na raiz. A opção `-Tecnicos` cria os 12 acessos especializados em `Tools/Atalhos`. Os atalhos são locais. A versão Windows 0.4.0 otimizada ficou intacta.

**Migração.** Os 2175 ficheiros de origem e apoio estão em [Assets](../Assets/). O módulo manteve o nome Fuga e 115 ficheiros de código passaram para pastas por responsabilidade. Os mapas e os endereços internos do Unreal ficaram iguais. O Unreal 5.9 guardou e voltou a abrir 175 recursos do jogo e 16 do estudo da Caldeira com os novos caminhos de reimportação. As assinaturas e datas de importação ficaram inalteradas.

**Validação.** DebugGame 5688, SHA-256 `cc374d75c8a08cb7b0533496e3b98f28f4596d2b143b0186b8f44e9ccba67d60`. O atalho abriu Mostruario no menu, com 27 modelos e 714 recursos técnicos. O teste inclui o visitante adicional e passou os 86 passos. Passaram o campo (109 passos), a pista (9), a Caldeira na Doca 09, as regras e os testes de áudio. O servidor da Baía foi reiniciado sem jogadores. Um cliente de teste entrou como civil e saiu em `127.0.0.1:7777`.

## Limpeza das builds locais · 12 de dezembro de 2026

**Windows 0.4.0 otimizado.** Neste PC, `Builds/FUGA/Windows/Fuga.exe` abre o menu da única versão instalada em `Builds/`. O lançador e o executável interno pertencem à mesma instalação. Mantiveram-se o ZIP otimizado, a soma SHA-256 e as preferências. Saíram oito pastas de versões antigas, o ZIP anterior e a respetiva soma. As capturas de [Impacto](Identidade/Ensaio/GT-Impacto.png) e da [Garagem](Identidade/Ensaio/Garagem-original.png) ficam na documentação.

**Verificação.** Os 52 ficheiros do ZIP otimizado coincidiram com os instalados. O UnrealPak confirmou Baia, Mostruario, Treino, os sete modelos do Estaleiro e os sete utilitários da Caldeira. Passaram no pacote o Mostruário, o campo, a pista, a Baía com três perfis e a simulação. A Caldeira passou na Doca 09 em desenvolvimento. A comparação SHA-256 antes e depois confirmou 3060 ficheiros inalterados, incluindo fontes, recursos, módulo DebugGame 5686, pacote instalado e preferências.

**Desenvolvimento.** A Foz jogável está em `Baia.umap`. A vista de inspeção `Foz.umap`, os sons recentes de Lambda e Ecos e as novas peças de recarga continuam no projeto local. A limpeza não gerou uma nova versão Windows.

A [organização do projeto](Organizacao-FUGA.md) foi aplicada depois desta limpeza.

## Polpa em partida · 13 de dezembro de 2026

O jogador aprovou a Polpa para cabeça e corpo. A partida e a opção predefinida da Doca 07 usam as duas tomadas de cada zona de Impactos 02. Os disparos e os contactos com parede, metal, vidro e madeira usam as tomadas Estalo da galeria. A recarga usa sete sons próprios e duas entradas a vazio para Salina e Basalto, a partir de gravações mecânicas e da textura da Polpa. [Fontes e reprodução](../Assets/Armas/Estaleiro/Audio/Lambda/README.md)

No treino, os contactos usam as duas zonas do manequim. Na partida, a zona sonora é determinada pela altura do contacto na cápsula do jogador. As regras de dano por arma mantêm-se.

**Validação.** A compilação Development passou no Unreal 5.9. A Doca 07 passou 109 etapas com áudio e os 56 ensaios de contactos e recargas. O registo do motor confirmou os nove sons de recarga, a Polpa nas duas zonas e o Estalo nas quatro superfícies. Na Baía, o HandlingTest passou com áudio nos sete modelos e o duelo passou nas duas janelas.

## Impactos 02 · Rutura · 12 de dezembro de 2026

**Pendente com Gilo.** A [tarefa no roadmap](../ROADMAP.md#gilo--escolher-os-sons-de-cabeça-e-corpo) remete para a [galeria HTML de Impactos 02](Identidade/Impactos02/index.html#vaga), arquivada no repositório com as gravações, os modelos e as capturas do Unreal. O Gilo vai escolher os acertos de cabeça e de corpo entre Rutura, Pressão, Rasgo, Polpa e Bruto. Os estudos anteriores saíram da seleção. O Estalo continua aprovado para disparos e recargas. Os novos impactos ainda não entraram na partida.

**Verificação.** Os 20 novos impactos diferem das duas séries anteriores. As 140 combinações com disparo mantiveram o pico até 0,807 FS. As três audições foram verificadas amostra a amostra. Os testes no Chrome passaram por ficheiro e HTTP com cinco dimensões de ecrã, sete modelos, oito contactos, misturas de pares e sete downloads. As imagens e as sequências do Unreal são as mesmas da sessão aprovada da Doca 07. Os novos sons aguardam escolha.

## Estalo em partida e estudo de impactos · 12 de dezembro de 2026

**Aprovado e integrado no código.** O Estalo passou da galeria para a partida nos sete modelos. As duas tomadas de cada disparo, recarga e material usam os 36 recursos Lambda0 originais. A recarga local conserva a velocidade do WAV e ajusta o início à animação. Os disparos de outros jogadores continuam espaciais. A Doca 07 mantém as opções da primeira audição. O pacote Windows permanece na entrega anterior.

**Validação.** DebugGame 5686, SHA-256 `defd187d79c43791add2610f58e5a6c4f3f15f58678ca2f872cb24bbf880c800`. HandlingTest com áudio passou nos sete modelos. ViewTest com dois jogadores passou duas vezes. A gravação remota da Brasa teve uma reprodução por ensaio, com correlações de 0,936 e 0,931 nas duas tomadas. O início medido na mistura ficou 183 e 211 ms após o evento registado, com captura de imagens em curso. Numa terceira passagem sem gravar imagens, a diferença foi de 124 ms e a correlação de 0,931. Estes intervalos referem-se à mistura do teste remoto. Não medem o atraso entre um comando local e o som nos auscultadores. A galeria passou no Chrome com cinco tamanhos de ecrã, por ficheiro e HTTP. As 140 combinações atingiram um pico máximo de 0,835 FS. As três audições foram verificadas amostra a amostra.

## Doca 07 · Lambda · 12 de dezembro de 2026

**Histórico do treino.** O [estúdio Lambda](../Assets/Armas/Estaleiro/Audio/Lambda/README.md) guarda as gravações, os créditos e os scripts. Na Doca 07, N mostra o manequim e V muda o som. A escolha para a partida foi o Estalo.

**Integração.** Módulo DebugGame 5685 com SHA-256 `af24e97907ee0494f95e50fab299d567502e2319615faf4245df92829e345185`. O ensaio verificou 200 sons, cinco misturas, 738 fotogramas a 24 FPS e o total do relógio aos 30 s e ao sair. A regressão de treino passou 109 etapas a 30 FPS. Recargas da Vaga, Norte e Falésia revistas. As malhas da recarga são preparadas ao equipar e cada secção volta ao material original pelo nome. A peça móvel da Basalto usa drift e wood nos índices 5 e 6. O pacote Windows continua na entrega anterior.

**Trabalho anterior no código.** A Base mostra o tempo jogado, com gravações locais a cada 30 segundos. A simulação da Doca 09 separa o objetivo dos pings manuais. As provas de ping local e em equipa e os ensaios de Caldeira com dois jogadores e na Doca 09 passaram na revisão anterior. O fumo dura 30 segundos e os restantes efeitos foram revistos.

## Otimização e primeiro arranque · Windows 0.4.0 · 12 de dezembro de 2026

**Versão local atual.** Unreal Engine 5.9, Win64 Development. [Jogar](../Builds/FUGA/Windows/Fuga.exe) · [Guia da Baía](BaiaAberta.md) · [Guia incluído no pacote](Equipa.md). O primeiro commit público inclui a otimização e os testes desta versão. Os hashes abaixo identificam o pacote local testado antes da preparação do repositório.

**Menu e Mostruário.** O pavilhão normal agrupa 336 peças fixas em dez conjuntos por material. A cena de teste acrescenta um visitante e tem 340 peças. As dez superfícies foram preparadas para instâncias. O teste da galeria deteta a substituição pelo material padrão que ocorreu no primeiro ensaio. A comparação no Unreal, a 1280 × 720 e com o mesmo passo de tempo, confirmou a recuperação do aspeto do menu e do pavilhão. A pesquisa cria um índice no primeiro pedido com texto. O painel atualiza a pintura sem recalcular a disposição a cada fotograma. O HUD reutiliza a lista de aliados e os marcadores dentro do mesmo desenho.

**Medições locais.** Três execuções de mil fotogramas por cena e versão, em 1080p, sem som e sem limite de FPS, com renderização fora do ecrã na RTX 3060 Ti. Após os primeiros 120 fotogramas, calcularam-se os valores de cada execução. A tabela mostra a mediana das três execuções. A pequena diferença de tempo por fotograma está dentro da variação observada.

| Cena | Chamadas de desenho por fotograma | Tempo mediano | Percentil 95 |
|---|---:|---:|---:|
| Menu | 508 → 408 | 4,95 → 4,97 ms | 5,69 → 5,69 ms |
| Baía | 647 → 647 | 5,18 → 5,21 ms | 5,93 → 6,03 ms |

**Repouso.** Após 12 segundos sem interação no menu, o tempo mediano por fotograma passou de 4,92 para 16,67 ms, cerca de 203 para 60 FPS. O teste `Tests/frame_times.py <executável interno> --scene MenuIdle` confirma a reposição do limite ao entrar no Mostruário e o respeito por um limite explícito de 30 FPS. Ao combinar `-csvCaptureFrames` e saída temporizada com `-seconds`, o Unreal terminou com o código `777003` após finalizar o CSV e encerrar o motor, tanto na versão anterior como nesta. Nas repetições sem captura CSV, o código de saída foi zero.

**Pacote.** Foram processados 998 pacotes internos sem erros, com o aviso de cache do disco do motor. Os 50 ficheiros do Unreal correspondem à pasta de distribuição. A comparação por SHA-256 confirmou os 52 ficheiros dentro do ZIP, incluindo o guia e o lançador PowerShell. A entrega exclui os dados dos jogadores. Os dois ficheiros de preferências locais foram repostos e verificados separadamente. O servidor da Baía em `127.0.0.1:7777` recebeu um cliente Windows como civil.

| Ficheiro | SHA-256 |
|---|---|
| Servidor · `Binaries/Win64/UnrealEditor-Fuga.dll` | `7f788972fc5b5c76048e41471f083e0a1980e0d9fc229eee0d8a29a71bc98fbe` |
| Jogo · `Windows/Fuga/Binaries/Win64/Fuga.exe` | `0220a566753a7df8e8add6f251a388c4c4ff7176c152985795fc8e17024755e4` |
| Conteúdo · `Windows/Fuga/Content/Paks/Fuga-Windows.ucas` | `82dabb23eea582236b6bb163183a60f5d0e6fb9c58ef925d68561673d9ca3e4b` |
| `Builds/FUGA/FUGA-Windows-0.4.0-20261212-otimizado.zip` | `c00a8d7da265c57b5bae2d9f05effb493aafe5851f31c5236dfc7d469f5a3d41` |

**Validação.** A bateria completa do projeto (`Tools/Fuga.ps1 Test -Suite All`) terminou com `FUGA All PASS`. Passaram os cenários a solo, em pares e as três rondas 3×3, com 1922 amostras no ensaio de rede. O lançador Windows passou os 86 passos do Mostruário e a pista com som. Testes adicionais confirmaram a Base, os marcadores de equipa, os três papéis na Baía, a economia a solo e em rede, a loja da Doca 09 e o regresso da simulação ao menu. Todos correram neste PC com perfis de teste. Ficam por medir o desempenho em máquinas diferentes e a latência externa.

## Entrega conjunta anterior · Windows 0.4.0 · 12 de dezembro de 2026

**Versão anterior à otimização.** Os resultados e as assinaturas seguintes identificam o pacote original deste dia.

O servidor da Baía foi atualizado sem jogadores ligados. Usa `127.0.0.1:7777` e o módulo de desenvolvimento `UnrealEditor-Fuga.dll`. Um cliente de desenvolvimento e outro do pacote Windows entraram como civil e saíram. O mapa oficial Foz está em `Baia.umap`. A versão de inspeção em voo livre continua separada no editor.

O primeiro empacotamento revelou que o catálogo carregava só 26 modelos. O Unreal não incluía os recursos que o provador procurava pelo nome. A configuração final inclui os seis recursos de Bruma e os 32 da pasta de retratos de Duarte e Leonor. O segundo empacotamento concluiu 998 pacotes internos, com zero erros e um aviso sobre a cache do disco do motor. O Mostruário encontrou 28 modelos, 454 recursos técnicos e 11 animações. O lançador e o binário interno passaram os 86 passos do teste, incluindo a leitura do perfil gravado.

**Bateria completa.** `Tools/Fuga.ps1 Test -Suite All` terminou com `FUGA All PASS` no executável identificado abaixo. Passaram as regras, o som, o Mostruário, o campo de treino, os cenários a solo e em pares, os ensaios a 30, 60 e 120 FPS e três rondas de treino 3×3. O teste de rede registou 1 834 amostras. Confirmou a recusa da sétima ligação e o regresso dos cinco clientes ao Mostruário após a saída do anfitrião. A pasta de entrega coincide com os 50 ficheiros gerados pelo Unreal e inclui também o lançador PowerShell e o guia. Os 52 ficheiros do ZIP foram verificados por SHA-256 antes de repor as preferências locais.

| Ficheiro | SHA-256 |
|---|---|
| Servidor · `Binaries/Win64/UnrealEditor-Fuga.dll` | `4774850f5c5b079d9eda22469d9e0dd586753317d22e9401523096634ab3b307` |
| Jogo · `Windows/Fuga/Binaries/Win64/Fuga.exe` | `4ff86ef914dc98cd6a5f0dc98432fee4f56f6e70eb913be3d496aa681a38ee5c` |
| Conteúdo · `Windows/Fuga/Content/Paks/Fuga-Windows.ucas` | `e050a5022b90813b7163ce6d48ea95a598f041b249bfa920a5445baf9c8bc8ad` |
| `Builds/FUGA/FUGA-Windows-0.4.0-20261212.zip` | `f932e843c51acf546c56a3fc7338af8eef95de66a0eafe174e01e540e40ed498` |

**Testes do modo principal.** Na Baía aberta, três processos validaram a denúncia, a detenção, a entrega, a cifra, a entrada no ferry e a continuidade da cidade. O teste de economia confirmou migração do perfil, compras, replicação, reabertura da loja, venda e reconexão. Passaram ainda o teste da loja da Doca 09, os marcadores de equipa do HUD e os ensaios `ViewTest` com acessórios e `Contacts` entre dois processos com renderização. A simulação com capturas confirmou as três marcas nos painéis do carro e o regresso ao menu. O executável Windows precisa da malha de renderização para este ensaio. Em `-nullrhi` não existe uma cópia da malha do editor à qual possa recorrer.

**Âmbito.** Testes automáticos no mesmo PC, com perfis isolados. Ficam por medir a experiência com jogadores em máquinas diferentes, a latência externa, o desempenho sob carga e a volta completa de carro ao anel da Foz. A aprovação artística cabe ao jogador.

**Repositório.** A base local usa `main` e Git LFS para o [arquivo dos personagens](Historico/FUGA-Personagem-2026-12-12.zip). O código-fonte está em [johnnyzao/FUGA](https://github.com/johnnyzao/FUGA). Configurações do PC, atalhos, executáveis, perfis, caches e resultados de testes ficam fora do Git. O ZIP de Core e Equipa mantém as 200 entradas, com o token local retirado de três configurações. A [referência interativa de Facetas 03](Identidade/Facetas03/index.html#dueto) acompanha as fontes.

## Nome e ícone · 12 de dezembro de 2026

**Estudo arquivado. Nome em aberto.** O jogador sinalizou possível utilização prévia de STASHOUT / STASH OUT e adiou a escolha. FUGA mantém-se como nome interno. O [02 · Lookout](Identidade/Marca/2026-12-12/Galeria/index.html#lookout), cara mascarada com um penso amarelo na testa, é a referência preferida para a próxima ronda. [Nomes, slogans, imagens, referências e prompts](Identidade/Marca/2026-12-12/README.md) ficam no projeto com a galeria local. O nome provisório no cabeçalho faz parte do estudo. A integração no jogo e a revisão dos nomes dos recursos ficam por decidir.

## Pasta de testes

Desde 12 de dezembro de 2026, todas as execuções de testes do FUGA guardam os ficheiros gerados em `output/` na raiz do projeto. Segue a [regra da pasta de testes](../AGENTS.md#pasta-de-testes), incluindo ao repetir comandos antigos com outros destinos.

## Blender MCP

Em 12 de dezembro de 2026, o jogador tornou obrigatório o [MCP do Blender Lab](https://www.blender.org/lab/mcp-server/) para os ficheiros `.blend` e `.glb` do FUGA, incluindo estudos, apoio e previews. Ver a [regra do projeto](../AGENTS.md#ficheiros-glb-e-blender).

Na raiz do FUGA, confirma o servidor com `codex mcp get blender`. A configuração local está em `.codex/config.toml`. Se a sessão não apresentar as ferramentas, liga um cliente MCP por `stdio` com o comando e o ambiente dessa configuração. Para trabalhar sem interface, usa `get_blendfile_summary_datablocks_for_cli` e depois `execute_blender_code_for_cli`. Passa em `blend_file` o caminho absoluto do original ou, para um trabalho novo, de `%LOCALAPPDATA%\Programs\FUGA\BlenderMCP\Vazio.blend`. Expande a variável antes da chamada e guarda o resultado noutro ficheiro.

Esta máquina usa o Blender portátil 5.2.5 LTS e o [servidor do Blender Lab](https://projects.blender.org/lab/blender_mcp) na revisão `dbbf836ad4`. No Windows, a cópia local de `blender_cli.py` usa `stdin=subprocess.DEVNULL` ao lançar o Blender para evitar o bloqueio da entrada do MCP. Volta a testar a leitura e a exportação depois de atualizar o servidor.

## Direção atual · A base e a Baía · 12 de dezembro de 2026

**Mapa oficial aprovado pelo jogador · Foz.** A cidade usa o mesmo endereço interno `/Game/Fuga/Maps/Baia` para o servidor, a simulação e as partidas. [Gerar a cidade](../Tools/build_baia.py) volta a montar a Foz, incluindo a saída sul e o anel Porto → Gaia → Marina → Ilha do Meio → Porto. A base privada continua em Mostruario. O [voo de administrador](Organizacao-FUGA.md#atalhos-técnicos) usa o mesmo [cenário](../Tools/foz_mundo.py) num nível separado sem colisões, `/Game/Fuga/Maps/Foz`.

**Integração verificada em 12 de dezembro.** [Baia.umap](../Content/Fuga/Maps/Baia.umap) substituiu o nível anterior. SHA-256 `0CD9AC0F0D9B5709432705BB7DD8A18A1C5A12F9B584579D5D084E03506ECE9C`. O mapa e os 33 recursos próprios em [Art/Foz](../Content/Fuga/Art/Foz) ocupam cerca de 7 MB antes de empacotar, sem contar os recursos partilhados. Para voltar a gerar a cidade com os modelos guardados, fechar as sessões que carregam a cidade e usar `Tools/Fuga.ps1 Map`.

Passaram os seis testes da Baía e os 22 da Foz. O Unreal 5.9 reabriu o nível gravado com [verify_level.py](../Tests/verify_level.py) em `-ExecutePythonScript` e `-NullRHI`. Confirmou o modo de jogo, seis entradas, 115 luzes de rua e 9 153 medições de piso no anel, mais a rampa sul, o tabuleiro alto, a ilha e o acesso ao ferry. O modo `-run=pythonscript` valida os objetos sem executar as medições de física.

O servidor local carregou a cidade em 127.0.0.1:7777 e as simulações abriram nos perfis 0 e 1. Na prova isolada de [três jogadores](../Tests/baia_aberta.py) o primeiro arranque do cliente polícia excedeu o tempo limite. A repetição em DebugGame na porta 18347, com `-multiprocess -NoAssetRegistryCacheWrite -NoSaveConfig -NoShaderWorker` e portas de controlo separadas, passou. Confirmadas denúncia, detenção, entrega, cifra, embarque, pagamento de 1 200 créditos e continuidade dos outros dois jogadores. O ensaio usa posicionamento controlado. O pacote Windows foi validado na entrega conjunta acima. Falta a volta completa de carro.

**Decisão do jogador.** A [Baía aberta](BaiaAberta.md) substitui o 3×3 no jogo principal. Base privada fora do servidor, entrada independente como ladrão, polícia ou civil, assaltos, emprego civil e denúncias à polícia. A extração principal exige entrar no ferry pelo cais de descarga. Nenhuma ponte extrai. Mantém-se o 3×3 exclusivamente para testes e treino. A expansão do mapa deve preservar o percurso entre banco, cais e interior do ferry.

**Integrado em desenvolvimento, em revisão jogável.** O atalho FUGA Live abre a garagem privada de Mostruario com o cofre local e a ligação à cidade. A antiga entrada de treino passou para FUGA Treino de equipas. Consulta o [guia de jogo](BaiaAberta.md) para o âmbito, comandos e limites. A entrega conjunta no início deste documento inclui esta alteração.

Em 12 de dezembro passaram `Tests/check.ps1` e `python -B Tests/baia_aberta.py --capture <pasta temporária>` em Unreal 5.9 DebugGame. Três instâncias locais, sem bots, com colocação controlada nos pontos de interação. O teste acionou o menu da base, rejeitou o acesso sem cartão, enviou uma denúncia, deteve o suspeito, pagou a entrega e a detenção, rejeitou uma cifra errada e abriu o cofre com a sequência correta. O cliente permaneceu três segundos no cais sem pagamento, caminhou com W para dentro do ferry e voltou à base com uma mala e 1 200 créditos. Os outros dois ficaram ligados com o banco fechado. Revistas capturas da cifra, do cais e da base a 1152 × 720. Perfis e capturas de teste removidos. Sem ensaio humano completo, teste de carga ou servidor público.

As compilações paralelas mudaram o manifesto durante as provas. Não se certifica um binário único para o grupo. O módulo 7193 compilou com SHA-256 CFA89C999EDD2525AA7FEAE0A427B080FFFEA34C0E65B57F795363271D1166C3. A prova de rede começou com o manifesto 8741. Testada também a ligação de um cliente civil e a saída com Home no servidor independente em 127.0.0.1:7777. Confirmados nos processos o módulo 8742 no servidor e 8417 na janela Live da base, com Live Coding e o cofre real vazio. Nenhum pacote novo.

### Loja da Simulação · Doca 09 · 12 de dezembro de 2026

**Entregue e aprovado pelo jogador em 12 de dezembro de 2026.** A versão final desta sessão está integrada no projeto principal do FUGA. A aprovação abrange a loja e o inventário da Doca 09 e o acesso direto aos modelos na Doca 07. O código, os testes e a documentação ficam no projeto, sem dependências da pasta diária do Codex.

A [Simulação da Doca 09](../README.md#simulação-local--doca-09) tem um quiosque à direita da entrada, depois do carro estacionado. Polícia e ladrão começam de mãos vazias. **E** junto ao balcão abre a loja a pé e sem mala. Saldo ilimitado só neste cenário. Cada uma das sete armas e três facas ocupa um único atalho de **1 a 9** e depois **0**, pela ordem de compra. Na loja, prime outro número ocupado para trocar a peça destacada com a desse atalho. **K** abre o inventário das compras, **Q** recupera a peça anterior e a roda percorre a lista. **Z** mantém os utilitários. **F5**, **F6** e sair descartam as compras. A carteira da Baía fica intacta.

O [Campo de Treino da Doca 07](../README.md#campo-de-treino--doca-07) voltou ao acesso direto com a Vaga à entrada ou o modelo escolhido na inspeção. **1 a 7** selecionam os modelos e **8, 9 e 0** as facas. O balcão, os preços e o requisito de compra foram retirados deste mapa.

Passaram `Tests/check.ps1`, `Tests/loja_doca09.py`, `Tests/simulacao.py`, `Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Width 960 -Height 600 -Fps 30` e `Tests/Facetas.ps1 -DebugGame -Width 800 -Height 500 -McpPort 19572`. A porta alternativa evita colisões com testes simultâneos. O ensaio da loja andou da entrada até ao balcão e verificou a distância, os atalhos vazios, a Dueto na tecla 1, os utilitários, o rato, o teclado, a roda, as trocas de posições, os duplicados, os dez itens e a reposição dos perfis. Capturas revistas a 1152 × 720. As duas docas correram em Live a 1280 × 800 com o módulo DebugGame 9732, SHA-256 `986C867F9A446AAFD66F0E79649D8A5BFCEAF70D658F9EFA7F10A98E037D2284`. Sem medição de desempenho, ensaio humano formal ou novo pacote Windows.

### Maré GT · física e marcas de impacto · 12 de dezembro de 2026 · entregue

**Aprovado pelo jogador e integrado no projeto oficial.** A condução livre, os embates entre veículos e contra o mapa, a deformação localizada, a resistência e as marcas de impacto estão no código partilhado pelo jogo e pela Simulação. O jogador encerrou esta revisão sem pedir ajustes adicionais. A sessão de teste da Doca 09 foi fechada. As capturas temporárias da pasta do Codex foram retiradas. Os testes de regressão e os registos de validação permanecem no FUGA.

Os contactos pontuais do Maré GT usam o primeiro triângulo visível da chapa, vidros, óticas, rodas ou tampa da mala. Cada um dos últimos 64 contactos guarda a peça e a posição no triângulo. As marcas acompanham curvas, abertura da mala e amolgadelas posteriores. A reposição limpa as marcas. A chapa usa uma pequena cavidade visual em relevo e o vidro uma fissura ramificada. Não se refaz a malha inteira a cada marca.

O servidor separa estes contactos dos embates com carros, das paredes e dos eventos radiais. No equilíbrio atual, os módulos fictícios do GT partilham um contador. Num carro intacto, 40 acertos críticos param a condução e 50 causam a explosão. Um embate pode antecipar a paragem, mas não aumenta esse contador. As restantes marcas não afetam a integridade. Choques contra paredes deixam fumo quando o carro fica inutilizado. As barreiras de vidro sólidas absorvem mais energia e mantêm a colisão. Uma montra aplicada a uma fachada mantém o suporte da parede por trás.

Na Doca 09 o cenário invisível da Foz deixa de intercetar contactos. Na pista de ensaio foram verificados os dois flancos, para-brisas, óculo traseiro, teto, caixilho, frente, traseira, espaço vazio, rotação e uma deformação posterior. O teste em passo fixo de 10 Hz regista 72 acertos laterais com 100% de integridade e zero deformação estrutural, desativação ao 40.º crítico e explosão ao 50.º. O teste da Doca 09 verifica a montra, travessa, oclusão pelo muro e três marcas no terceiro GT, em jogo, além da sequência habitual dos cinco bots. Ambos passaram no módulo 8890, SHA-256 `18745C81142D15A35F4B6982595A282F8D11459134BD9C797E347B7E2A32A028`.

A Foz tem janelas com um material comum. O contacto distingue o pano de vidro, as travessas, as portadas, a porta e a parede pela forma local. A antiga coordenada de ensaio ficou numa parede e mantém-se como controlo. No módulo 8892, SHA-256 `82A330E31F1913E19834722F9FFDCC1E2CD9D06AB2ABA7AAB8D718A66FBE4635`, passaram a Doca 09 com captura a partir do menu e o cenário Contacts a solo. O teste mantém a amolgadela de um embate real, prepara 46 acertos críticos e entrega os quatro finais pelo comando do jogador.

Em rede, `Tests/Walkthrough.ps1 -DebugGame -Scenario Contacts -Pair -Port 18132 -Render -NoCapture -LagMs 40 -Fps 30` passou no módulo 9373, SHA-256 `994B0C2616535DC481853ADC4DB60FE771D5640B13E9426E398135D28E6A6DDD`. O anfitrião e o cliente registaram quatro marcas no mapa nas mesmas coordenadas, 50 no veículo e o mesmo triângulo e posição da última. Os dois viram os danos dos dois carros e a reposição em cerca de 20 segundos. Sob carga de várias sessões concorrentes, uma reconstrução de chapa demorou 102 ms no anfitrião. A prova de 10 Hz valida o passo de simulação, sem garantir o tempo de desenho de cada fotograma. O pacote Windows não foi gerado. A conservação dos dados de malha no cook fica por confirmar na próxima entrega conjunta.

A Doca 08 a 10 Hz e a Simulação também passaram no 9373. A Doca 09 voltou a passar no 9374, SHA-256 `1E1DD86A8CF21D1E41801F7CAD4E02B9430042CD6A22B1C85B178B81EA395623`, após alterações paralelas ao campo de treino. Foi este o módulo aberto em `Tools/Fuga.ps1 Live -Simulation`. Confirmados cinco bots, três carros, duas colisões e o ciclo da patrulha. [Registos dos ensaios](../output/contact-81b430-pits05/resultados.txt), [frente do GT](../output/contact-81b430-pits05/nose.png) e [vidro e chapa](../output/contact-81b430-pits05/glass-door.png).

### Simulação local · Doca 09 · 12 de dezembro de 2026

Integrada na raiz, no menu e no cartão da base. Acesso direto pelo atalho FUGA Simulação ou por `Tools/Fuga.ps1 Live -Simulation`. O [guia de comandos](../README.md#simulação-local--doca-09) cobre a reposição rápida, a mudança de perfil, a colisão e a queda manual. O campo de treino e a pista continuam separados.

A Doca 09 corre em modo local numa zona isolada do mapa Baía, com uma parede central, dois carros que colidem e outro para conduzir. Cinco bots fazem o assalto, a denúncia, a perseguição, as entregas e um confronto entre dois deles. Os percursos e os tempos de resposta da patrulha estão definidos para permitir observar tanto uma detenção como uma fuga. Usa as regras do banco, a física e os ragdolls do jogo. O ferry é uma zona de embarque compacta. O treino não grava prémios nem exige servidor.

Passaram `Tests/check.ps1` e `python -B Tests/simulacao.py --capture <pasta temporária>` em Unreal 5.9 DebugGame. A primeira revisão visual detetou a paisagem distante da Baía a tapar o quarteirão. Corrigido apenas no mundo local da simulação. Na repetição com o módulo 7296, o painel registou duas colisões, três quedas, duas denúncias, uma detenção, uma entrega e uma extração antes da reposição. Confirmados a entrada pelo menu, a pausa, o ragdoll físico, a entrada e saída do carro, a colisão manual, a troca pelos três perfis, o regresso ao menu e a ausência de depósitos. Revistas capturas a 1152 × 720 a pé e no carro.

O teste usou 7296 com SHA-256 `7EF35F795FCC6A0CEBFF4E18907E5E55C6EC7F20E54E79F0BF4F359B52F869F9`. Após compilações paralelas, o atalho Live abriu o módulo 8884 com SHA-256 `4324A9FBEFBF2360FFB1F0E665C7DE4095555377AB79F53D0B98384AA1D294FB`. Confirmados no processo 20692 o Live Coding, os cinco bots, os três carros, colisões repetidas, denúncia, detenção, entrega e quedas simuladas. A prova de rede da Baía descrita acima é anterior a esta alteração. O pacote Windows mantém-se inalterado.

### Economia e equipamento da Baía · 12 de dezembro

**Arquivo oficial.** Retomar pelo [guia de economia](Economia.md), que reúne as regras atuais, os preços, as capturas e a questão da progressão entre mochilas. As três revisões ficam em `Assets/Equipamento/`. O [importador](../Tools/import_equipamento.py) usa o kit da revisão 03 no próprio FUGA. As galerias publicadas são cópias de consulta.

**Em revisão na raiz.** As cinco mochilas da revisão 03 estão aprovadas. A [economia da Baía](Economia.md) separa equipamento pessoal e mercadoria da visita. O jogador começa com dois bolsos. A Casa da Maré vende os 18 artigos em frente à garagem de Poente. Só o saque pode mudar de mãos. A retrosaria e a ourivesaria dão mercadoria que se vende ao extrair no ferry. Não há recolha livre pelo mapa, crafting ou perda das compras ao morrer. A regra de queda da Vazante do estudo 02 deixa de se aplicar.

**Validação no Unreal 5.9 DebugGame.** Passaram `Tests/check.ps1`, `Tests/economia_solo.py --capture .artifacts/economia/solo`, `Tests/economia.py --port 18842 --capture .artifacts/economia/rede` e `Tests/mochilas.py --port 18843 --capture .artifacts/economia/modelos`. Os ensaios usam comandos reais com posicionamento controlado, perfis descartáveis e uma queda induzida. A solo, venda de 450 e recusa de carga em excesso. Em rede, compra com um cofre antigo, guarda e recuperação sem segundo débito, esgotamento da loja, apreensão na detenção e só uma caixa de mercadoria na queda. Após a venda de 950 e a reconexão, o jogador manteve a Bica. Uma Dobra custou 75 e ficou na carga com a vida cheia. Um observador civil viu as cinco malhas e a Calafate com Lota e Estiva usou um de seis espaços. Revistas as cinco capturas de costas, o mapa, a loja, a carga e o recibo a 1152 × 720.

Compilação própria 9604 com SHA-256 `7F4BEF0160D4B8559DBA66A02A866F39D18E610859FCB8C6182B03505B507F64`. A fila partilhada atualizou o manifesto. A prova a solo e a primeira ligação de compra usaram 8412, SHA-256 `702E8FB646D5F2B67A893AED6B9EF56CFDB0C4E7B5C478DA9AF98960E35A5F58`. A observação das cinco peças e o Live usaram 8413, SHA-256 `3E26A7583548190684AC50AB015C0D0AB71964B7457FC5CE44B1F5886A024CB9`. Confirmado 8413 no processo da base com Live Coding e no servidor local 127.0.0.1:7777. Um cliente isolado ligou-se com Bica e Dobra, abriu e fechou a carga e saiu com Home. A prova sem renderização esperou em vão pela linha da interface da garagem. Confirmados em separado o carregamento de Mostruario, o ficheiro intacto e a ausência de depósito. O teste a solo distingue agora os dois modos de renderização.

As alças acompanham o tronco de forma rígida. Falta a avaliação com pessoas, em movimento e em todos os corpos. Só as cinco mochilas receberam a malha definitiva nesta fase. Os efeitos condicionais e os limites do cofre local estão discriminados no [guia](Economia.md). Não houve novo pacote Windows.

Na regressão partilhada da Baía em 127.0.0.1:18347 foram observados os três perfis ligados, uma cifra rejeitada, a obtenção da mala e os créditos gravados de 450 pela detenção, 300 pela entrega e 1 200 pelo banco. O ensaio duplicado na porta 18844 foi interrompido para libertar memória. A janela Live da base ligou-se à Baía e fechou normalmente depois da verificação. O servidor local ficou ativo.

### Histórico do equipamento · revisão 02 e acabamentos 03 · 12 de dezembro

O jogador aprovou a [revisão 02](Identidade/Equipamento-02.md). A [revisão 03](Identidade/Equipamento-03.md) compara os novos acabamentos nas cinco mochilas com a versão anterior. A [galeria](../Assets/Equipamento/Revisao-03/index.html#mareta) mantém as 20 peças. Facho e Volta ficam em reserva, fora das 18 selecionadas para o jogo.

Na simulação, vestir um colete ou aplicar uma cura exige parar abaixo de épico. Épicos e lendários permitem andar durante a aplicação. A raridade usada é a da própria peça. Sem novas alterações à Dobra. O jogo nativo e o pacote não receberam os novos itens ou regras. Faltam otimização, encaixes e validação no jogo.

## Pacote Windows anterior · 12 de dezembro de 2026

[**Jogar FUGA no Windows**](../Builds/FUGA/Windows/Fuga.exe) · [Mostruário e capturas do Unreal](../../.runtime/previews/fuga-mostruario/index.html) · [Jogar com amigos](Equipa.md)

O projeto reúne o Core, a Equipa, o Mostruário e a expansão. Todos os modos usam o mesmo pacote. Os agentes trabalham na raiz, testam as alterações a partir das fontes e coordenam a entrega pelo [lançador único](../Tools/Fuga.ps1). As pastas isoladas Core e Equipa foram enviadas para a Reciclagem a pedido do utilizador. O [arquivo verificado](Historico/FUGA-Core-Equipa.zip) contém as fontes, os testes, os relatórios, as capturas, as diferenças e o mapa anterior. Os recursos de Content eram idênticos nos três projetos antes desta alteração.

### Foz · mapa oficial e referência de voo · 12 de dezembro

O jogador aprovou a geometria e a vida de rua para a cidade oficial. As medições de desempenho e as observações sobre o voo livre abaixo referem-se ao nível de inspeção.

[Voo de administrador](Organizacao-FUGA.md#atalhos-técnicos) · [Planta e dez panoramas do Unreal](Identidade/Foz/index.html) · [Dez capturas da Foz](Identidade/Foz/Capturas). O nível de desenvolvimento `/Game/Fuga/Maps/Foz` prolonga a Baía para sul. O rio estreita junto à Ponte do Arco, com tabuleiros a 4 e 48 m. O casario sobe em patamares da marginal à muralha. Na outra margem, as caves e o miradouro antecedem a Ponte da Luz. A travessia liga à Marina da Cor, com duas bacias, seis pontões, saída lateral e molhes desencontrados. A [Ilha do Meio](../Tools/foz_anel.py) liga o Porto à Marina sem passar por Gaia. Na ida a partir do Porto, a primeira ponte mede 262 m, a estrada na ilha 172 m e a segunda ponte 213 m. A alameda prolonga o percurso por mais 114 m em terra até ao cruzamento da marina. A Ponte da Luz entre Gaia e a marina passou de cerca de 298 para 194 m. O anel Porto → Gaia → Marina → Ilha → Porto ficou com 2 278 m, cerca de 510 m mais curto. A ponte mais longa do estudo mede 434 m no tabuleiro alto da Ponte do Arco. Na planta, Traçado alterna a linha e o botão com setas inverte o sentido. A escala e as ligações entre as cidades são próprias do jogo.

Na [aldeia](../Tools/foz_aldeia.py), treze casas acompanham a inclinação da encosta. O largo junta uma esplanada, árvores e um cais com dois barcos. Do lado do mar, a água desce em dois patamares até à espuma da rebentação. O [material da cascata](../Tools/foz_agua.py) calcula o movimento em função do tempo e da distância à nascente, sem texturas. A água mexe no jogo e aparece fixa nos panoramas. As [placas](../Tools/foz_placas.py) indicam Porto e Marina nas bermas da estrada.

A geometria parte da observação direta do Google Maps em 3D ao longo do [Douro](https://www.google.com/maps/@41.1374794,-8.6227028,164a,35y,75.77h,79.04t/data=!3m1!1e3), na [Ribeira](https://www.google.com/maps/@41.1368753,-8.6075981,305a,35y,330.86h,50.95t/data=!3m1!1e3), em [Gaia](https://www.google.com/maps/@41.143914,-8.6079868,197a,35y,201.94h,58.1t/data=!3m1!1e3) e na [Marina de Albufeira](https://www.google.com/maps/@37.0837134,-8.2744521,213a,35y,95.66h,66.09t/data=!3m1!1e3). As vistas serviram para interpretar o relevo, a curva das margens e os alinhamentos. Toda a geometria foi gerada no projeto, sem incorporar imagens, malhas ou texturas do Maps.

A geometria base foi aprovada pelo jogador. [Vida de rua](../Tools/foz_vida.py) acrescenta 13 paragens, 29 sinais, 115 candeeiros, fachadas e telhados. As frentes e coberturas subdividem os quarteirões maiores sem alterar os limites da Baía. As 62 casas da encosta da Marina têm sete combinações de dimensões. O [equipamento de cais](../Tools/foz_cais.py) acrescenta cintas de cor, cabinas, toldos, defensas, cunhos, arcas e amarras na Marina, na ilha e nos rabelos. As [peças](../Tools/foz_pecas.py) partilham [dois materiais](../Tools/foz_materiais.py) sem texturas. A emissão varia por janela e o deslocamento dos vértices gera fumo em 55 chaminés. As portadas abertas e fechadas são variantes fixas. Os candeeiros projetam luz sem sombras num raio de 11 m e desligam-se além de 78 m da câmara. Os elementos pequenos deixam de ser desenhados entre 58 e 235 m. As copas pequenas usam a malha leve do Barro já existente no jogo.

Abrir com `Tools/Foz.ps1`. O rato orienta, WASD desloca, E sobe, Q desce, Shift esquerdo acelera e Z abranda. As teclas 1 a 5 visitam Baía, Ribeira, Caves, Ponte da Luz e Marina. 6 mostra o conjunto de cima, 7 coloca a câmara sobre os pontões, 8 mostra a ilha e as duas pontes a partir do mar, 9 aproxima a câmara da cascata, 0 leva à rua da aldeia, C enquadra o cais e R repõe a vista da Ribeira. F visita a marginal do Porto, G a margem de Gaia, M os barcos da Marina e B o largo da ilha. O perfil é exclusivo desta janela. A maquete usa o voo local do Unreal, 7 998 volumes em 53 grupos, 14 033 instâncias de 23 modelos de rua, quatro superfícies de relevo e uma superfície de água animada. Mantém as cores lisas do Barro mate. Só esta janela de inspeção dispensa as colisões e as regras da partida. O voo é local.

Geradores [Foz](../Tools/foz.py), [Douro](../Tools/foz_douro.py), [Marina](../Tools/foz_marina.py) e [Arribas](../Tools/foz_arribas.py). Para regenerar o voo e os modelos partilhados, fechar as sessões da cidade e da Foz e usar `Tools/Foz.ps1 -Build`. O processo grava o nível em `Content/Fuga/Maps` e os recursos de terreno e da cascata em `Content/Fuga/Art/Foz`. A opção técnica `-Review` usa as teclas de [captura](../Tests/FozViews.ini) e projeção quadrada para panoramas. Passaram os 22 testes de `python -B -m unittest discover -s Tests -p "foz_*.py"`. A [prova do circuito](../Tests/foz_circuito.py) verifica a geometria gerada nos dois sentidos em 3 051 secções de cinco pontos, incluindo a rotunda e os acessos nas duas margens. Mede a continuidade do piso e verifica 3,50 m de espaço acima da via numa faixa de 7 m, alargada a 10 m no regresso pela ilha. Confirma o apoio da estrada no terreno da ilha, o fecho do circuito e o limite de 500 m para cada ponte nova. Os [testes da aldeia](../Tests/foz_aldeia_layout.py) verificam a implantação das casas, a orientação das placas e a altura da lâmina de água. Os [testes do equipamento](../Tests/foz_vida_test.py) incluem os limites dos modelos no teste de passagem, a repetibilidade, a variedade e o alcance das peças. A condução com física fica fora deste estudo. No Unreal 5.9 verificaram-se as vistas e o voo local. SHA-256 de Foz.umap `B8D0C297BB88032E23B081278EE6A6FBCE9130E4C6576F98CC76B7A4EF31DDBB`. O jogador aprovou os detalhes da Foz e a passagem a mapa oficial.

**Medição local do estudo 06** · Unreal 5.9 em modo de jogo, D3D12, RTX 3060 Ti, janela de revisão a 1440 × 1440, sem sincronização vertical nem limite de FPS durante o registo. O CSV Profiler registou cada uma das quatro vistas fixas durante cerca de 3,5 s. São medianas, com a compilação e a atividade do restante sistema a variar. Os testes não abrangem hardware de entrada. O nível e os recursos de `Content/Fuga/Art/Foz` passaram de 1 082 938 para 3 924 379 bytes antes de empacotar. O valor não mede o pacote Windows.

| Câmara | Fotograma anterior (ms) | Fotograma atual (ms) | GPU atual (ms) | Chamadas de desenho anteriores → atuais |
| --- | ---: | ---: | ---: | ---: |
| Marginal do Porto | 5,56 | 7,95 | 5,51 | 204 → 289 |
| Rua da ilha | 10,68 | 8,32 | 5,10 | 260 → 359 |
| Marina | 9,43 | 7,78 | 5,66 | 248 → 380 |
| Conjunto do Douro | 8,22 | 7,74 | 6,34 | 241 → 337 |

### Personagem · editor Bruma · 12 de dezembro

**Aprovado pelo jogador e integrado na raiz do FUGA.** A versão final está guardada no projeto, com a [página interativa](Identidade/Bruma/Personagem/index.html), as [capturas do Unreal](Identidade/Bruma/Personagem/Capturas/Bruma-Unreal-Duarte.png) e os [modelos editáveis](../Assets/Personagens/Modelos/README.md). O [arquivo integral da sessão](Historico/FUGA-Personagem-2026-12-12.zip) inclui as iterações anteriores e um manifesto SHA-256. A versão aprovada é a que abre no ecrã Rosto.

A captura fornecida pelo jogador substitui a composição anterior do provador. A nova disposição de [Personagem](Identidade/HUD.md) apresenta cinco categorias verticais, oito rostos em duas filas de quatro, paletas de pele, olhos e sobrancelhas e um plano de peito à direita sobre fundo de estúdio. Mantém a tipografia e o dourado Bruma. O botão de vestuário do inventário e F2 abrem diretamente a página Rosto. O restante catálogo continua acessível.

Os modelos 3D de [Duarte e Leonor](../Assets/Personagens/Modelos/README.md) são adaptações do material visual recebido. A captura contém apenas o homem de frente. O perfil feminino, as vistas laterais e as costas foram interpretados no FUGA. Cada um tem 88 ossos, 8 materiais e 8 formas faciais reais. As versões para jogo usam `/Game/Fuga/Pessoas/Retrato`, preservando a edição anterior que estava em utilização. Os perfis guardados mantêm o calçado no campo original e acrescentam a chave `Rosto`. O editor de cor da roupa tinge a faixa frontal e as mangas. O corte do casaco e o penteado são próprios de cada perfil.

A [pré-visualização local](Identidade/Bruma/Personagem/index.html) usa os mesmos GLB e miniaturas, adereços simplificados e armazenamento local do navegador. A gravação web é independente do perfil solo no Unreal. O navegador Chrome passou troca de modelo, alteração de forma e cor, rotação por arrasto, proteção das mudanças, desfazer, guardar e recarregar, retirar acessórios e escolher conjuntos. A inspeção incluiu 1303 × 685 e 390 × 844. O conteúdo estático ficou abaixo de 16 MiB. O BitBuddies comunicou falta de espaço de publicação, pelo que a entrega foi local.

Validação em desenvolvimento no Unreal 5.9. `Tests/check.ps1` passou. A compilação DebugGame 8413 passou o percurso integral de `-GalleryTest` com `PASS step=86` a 1280 × 720, usando o perfil isolado do teste. As capturas e o registo estão em `.artifacts/human-fuga/retrato5`. O percurso testa as oito formas, as paletas, o restauro, a troca de perfil, as peças, a gravação e o equipamento em solo. O provador conserva o aspeto da mochila e a Baía usa a do inventário. Não foi criado um pacote Windows nem testada a aparência em rede.

### Provador Bruma · C2 em desenvolvimento · 12 de dezembro

A orientação mais recente mantém a anatomia adulta e pede barro mate estilizado, com texturas leves. A referência de interface é [Bruma](Identidade/HUD.md). A [pré-visualização 3D](../../.runtime/previews/fuga-provador-bruma/index.html) usa os mesmos corpos e miniaturas, adereços simplificados e um perfil local do navegador. O acesso nativo está em Personalizar, no atalho do provador e no botão Vestuário do inventário (F2). Os [controlos, fontes e passos de geração](../Assets/Personagens/Modelos/README.md) ficam junto dos modelos.

Os dois perfis usam os mesmos 88 ossos. O cabelo é esculpido e o tecido tem pigmentos simplificados. As 14 texturas Unreal dos dois corpos passaram de 30 193 107 para 3 240 314 bytes em disco, sem contar a folha de ícones da interface. É uma medida de ficheiros, sem inferência sobre o tempo de GPU, memória de vídeo ou CPU do servidor. Os penteados e a geometria do vestuário base são fixos por perfil. Estes testes não substituem a apreciação visual do jogador. As alterações a Bruma nesta frente abrangem o inventário e o provador. A aplicação a outros ecrãs é independente.

Validação do provador em 12 de dezembro, no projeto de desenvolvimento. `Tests/check.ps1` passou. O Unreal em DebugGame 8373 passou o percurso integral de `-GalleryTest` a 1280 × 800, incluindo a abertura do vestuário pelo inventário, a edição e a proteção de alterações por guardar. A sessão de jogo interativa registou `FUGA_WARDROBE ready=1 avatar=Duarte`. O módulo 8884 passou `-GalleryTest -PeopleTest` a 960 × 540. Ambos chegaram a `PASS step=86`. As capturas e os registos estão em `.artifacts/human-fuga/bruma2` e `.artifacts/human-fuga/bruma-960`. O Chrome passou a troca dos dois modelos, desfazer, conjuntos, gravação e recarga, com revisão a 1366 × 810 e 390 × 844. A pré-visualização é local. O espaço para publicação estática no BitBuddies estava cheio. Não foi gerado um pacote Windows nem verificada a aparência em rede.

### Duarte e Leonor · novos modelos em desenvolvimento · 12 de dezembro

O pedido mais recente substitui a direção visual dos bonecos do provador. Foram criados dois perfis adultos com dados anatómicos do MakeHuman, sem reutilizar as imagens do estudo anterior. O esqueleto corporal mantém compatibilidade com as animações do FUGA. [Fontes, licenças de origem e reconstrução](../Assets/Personagens/Modelos/README.md). Os dois GLB e os ficheiros Blender estão em `Assets/Personagens/Modelos`. Os modelos carregados pelo jogo estão em `Content/Fuga/Pessoas`.

O [atalho do provador](Organizacao-FUGA.md#atalhos-técnicos) e Personalizar apresentam Duarte ou Leonor. PgUp e PgDn alternam os modelos, Tab abre o rosto e Espaço reproduz movimento. Enter grava e equipa em solo. O jogador pode recuperar Manny e Quinn no catálogo. A pré-visualização preserva a escolha guardada até à confirmação. As cores da pele, cabelo, sobrancelhas e olhos são editáveis. Cada perfil tem fisionomia e penteado próprios, sem animação facial.

O teste dedicado `-GalleryTest -PeopleTest` passou no módulo DebugGame 8362 até ao passo 86. Depois do ajuste de luz e do acesso pelo menu, passaram `Tests/check.ps1` e o percurso completo `-game -GalleryTest` até ao passo 86 no módulo 8363, SHA-256 `E4A93FC34D55EC1E9B20E904A6C7BFDA5CB23FA684D693E2D5007FC2F632E0F9`. Verificadas a troca de perfil, proteção de alterações, gravação isolada, aplicação ao corpo em solo, preservação da configuração física, corrida e regresso ao menu. Capturas em `.artifacts/human-fuga/test4`.

Outra compilação atualizou o manifesto antes do arranque interativo. O Unreal em modo de jogo com Live Coding, `-FugaWardrobe -Multiprocess -MultiprocessSaveConfig`, confirmou `FUGA_WARDROBE ready=1 avatar=Duarte` no módulo 8744, SHA-256 `A541B2AC008B76A815B8D17418AB30ECE48C19DDAAE76CF3B63D184C7A149789`. O perfil anterior permaneceu intacto. Falta a avaliação visual pelo jogador antes de considerar a substituição do elenco em todos os modos. Sem alteração do pacote Windows nem dos perfis de rede.

### Provador da Baía · integrado em desenvolvimento · 12 de dezembro

Usa [FUGA Provador](Organizacao-FUGA.md#atalhos-técnicos) ou `Tools/Fuga.ps1 Live -Wardrobe`. O menu Personalizar abre o mesmo provador. Manny e Quinn têm breves histórias no inventário. A nova paleta inclui seis tons claros de pele e seis cores de cabelo. A risca ao lado ocupa a posição do ondulado. Os tons das equipas usam a mesma paleta, mantendo a distinção dos uniformes.

As luvas têm seis cores, guardadas no quinto campo da roupa. Perfis antigos usam Petróleo nesse campo. O Integral da Baía cobre o rosto e oculta temporariamente óculos e auscultadores. A Cruz do cais é independente do capacete. As peças são geradas no motor a partir das formas e materiais do projeto. A seleção de roupa aplica-se em solo. O pacote Windows continua na versão anterior.

Passaram `Tests/check.ps1` e `Tests/Gallery.ps1 -DebugGame` até ao passo 74. Verificados os dois perfis, a edição e o cancelamento, a reposição dos óculos e a cor nas duas mãos do corpo e dos braços em primeira pessoa. O teste usa perfis isolados. A compilação partilhada mudou durante o arranque do teste, pelo que o hash à partida não certifica o módulo carregado. Após integrar as alterações paralelas, o arranque interativo com o módulo DebugGame SHA-256 `0AE44F31B4BBAB7B8BDC306E0961B19758FF9B90FA393F1130F62E3B49F31768` confirmou `FUGA_WARDROBE ready=1 avatar=Manny` com o perfil de quatro campos. A apreciação artística fica ao jogador.

### HUD da Baía · Bruma aprovado e fechado · 12 de dezembro de 2026

**Aprovado pelo jogador e integrado na raiz oficial.** O FUGA é um jogo de mundo aberto. A [Baía](BaiaAberta.md) é a referência para a interface, as atividades e a população. O 3×3 só subsiste como cenário de regressão. A [identidade Bruma](Identidade/HUD.md), a [vista da cidade no Unreal](Identidade/Bruma/Unreal.png) e a [galeria aprovada](Identidade/Bruma/EmJogo/index.html#bruma) estão no projeto. O [arquivo histórico](Historico/FUGA-Bruma-2026-12-12.zip) conserva o estudo e as capturas anteriores.

A interface mostra minimapa, objetivo, bússola, zona, vida, aliados presentes, contador junto ao equipamento e seleção no canto inferior direito. **M** alterna a carta, **Tab** apresenta a população por perfil e **Esc** abre as definições. Premir a roda ou **Y** marca o cenário. Na carta também é possível clicar. O botão do rato fica guardado em Controlos. A marca dura 20 segundos ou até o autor repetir no mesmo ponto. A patrulha partilha as marcas. Ladrões e civis têm marcas pessoais até haver grupos privados.

No módulo FugaEditor Win64 DebugGame 9373, SHA-256 `994B0C2616535DC481853ADC4DB60FE771D5640B13E9426E398135D28E6A6DDD`, `Tests/HUD.ps1` passou no treino e na Baía a 1600 × 900. Foram verificados a posição no mapa, a marcação, a remoção, a persistência do botão lateral em perfis isolados, as consultas e a troca de seleção. A captura da Doca 07 usa o mesmo módulo e mostra os dez espaços do catálogo. O teste de HUD a 1280 × 800 passou no 8890. Passaram ainda `Tests/check.ps1`, o percurso Settings e `Tests/bruma_pings.py` com três processos locais, incluindo posição idêntica no aliado, isolamento do rival, remoção e expiração. Sem ensaio em rede externa nem novo pacote Windows.

A sessão interativa de treino carregou a Baía a 1280 × 800 com o módulo 9374, SHA-256 `1E1DD86A8CF21D1E41801F7CAD4E02B9430042CD6A22B1C85B178B81EA395623`. A galeria inclui também os [atalhos escolhidos na simulação](Identidade/Bruma/EmJogo/index.html#atalhos) das capturas da loja da Doca 09 a 1152 × 720. O Chrome passou as duas versões locais da galeria, incluindo a colocação e remoção no mapa, consulta da marca no minimapa, troca de cenário, seleção, consulta do inventário e descarga verificada. O BitBuddies recusou a publicação da versão compacta de 8 017 696 bytes por falta de espaço de armazenamento.

#### Histórico · HUD de barro integrado em desenvolvimento

O [HUD em barro mate](Identidade/HUD.md) apresenta objetivo e distância à esquerda, zona à direita, relógio e jogadores ativos ao centro, vida e carregador em baixo. A carta da Baía usa a geometria de `Tools/baia.py` e abre mantendo **M**. **Tab** apresenta a classificação da ronda por KO dentro de cada equipa. **Esc** abre as definições. O pacote Windows anterior conserva a interface antiga.

No Unreal 5.9, FugaEditor Win64 DebugGame, passaram `Tests/check.ps1`, `Tests/HUD.ps1` a 1280 × 720 e 960 × 600 com cinco simulados, e `Tests/Walkthrough.ps1 -DebugGame -Scenario Settings -Render` até ao passo 6. Foram revistas as capturas e verificados o contraste do relógio, os cliques de volume e navegação, o teclado e a gravação das cinco preferências. SHA-256 do módulo da prova do HUD F37F1471551FD3B0249FF42006947D00100BA9E6CE7E76014D5BE6968EE87234. Sem ensaio do novo quadro com seis pessoas em rede. A sessão `Live -Training` usa o módulo mais recente. A abertura na Baía com Live Coding e as duas fontes carregadas foram confirmadas após a recompilação conjunta (0AE44F31B4BBAB7B8BDC306E0961B19758FF9B90FA393F1130F62E3B49F31768).

### Doca 08 · condução livre e colisões laterais · 12 de dezembro · aprovada

**O pedido mais recente substitui os atalhos descritos nas entradas anteriores.** `Tools/Fuga.ps1 Live -Track` abre o pátio com os dois Maré GT estacionados. O verde aponta à porta do laranja. Os centros distam 19,5 m. O outro carro só se move quando o conduzes ou o empurras. W e S aceleram, travam e recuam, A e D viram e Espaço aciona o travão de mão. Com os dois parados, Q troca de carro sem reparar a chapa. V e o rato permitem examinar a carroçaria. Para repor os dois, carregar em Esc e clicar em **Repor os dois GT**. O menu público não oferece cenários nem teclas de dano. Os ensaios automáticos de resistência, colisão frontal em movimento e dano radial ficam no teste de regressão.

A resolução usa a área de contacto das duas caixas orientadas, velocidade relativa no ponto de contacto, momento de inércia, atrito e rotação. Os dois carros recebem impulsos opostos. Cada carro guarda os últimos 16 contactos com dano, incluindo o ponto e o impulso locais, velocidade de aproximação, rotação, painel e perda de integridade. A partida replica as deformações e o estado de ignição. Há oito regiões visíveis no painel de cada GT, frente, traseira e três por lado. A malha da chapa e dos vidros muda e as rodas acompanham o esmagamento local. As caixas de colisão mantêm as dimensões iniciais.

O dano começa a 170 cm/s de velocidade de aproximação normal. A potência diminui com a integridade e o motor para a 20% ou menos. A parede pode deixar um carro a 0% com fumo, sem explosão. Os acertos pontuais têm um contador próprio e só podem causar ignição ao atingir o limite de 50 acertos críticos. Um evento radial ou um embate entre dois GT com aproximação de pelo menos 4 400 cm/s pode causar ignição quando se esgota a integridade. São regras de equilíbrio do jogo. O inventário ainda não inclui uma granada jogável. Na partida, a avaria larga a carga, retira os ocupantes e inicia a recuperação na garagem quando houver espaço.

**Validação técnica.** Passaram `Tests/check.ps1` com 29 posições de impacto e `Tests/Gallery.ps1 -DebugGame -Track -FixedStep -Fps 10` no Unreal 5.9 a 1280 × 800, módulo 9604, SHA-256 `7F4BEF0160D4B8559DBA66A02A866F39D18E610859FCB8C6182B03505B507F64`. A simulação percorreu 794 fotogramas a 10,00 Hz. Confirmados os dois GT imóveis, a ausência de resposta às teclas de exemplos, a reposição com o rato, a troca de GT, a inspeção e as seis colisões laterais. A 74,6 km/h, na amostra após o contacto junto ao guarda-lamas dianteiro, o nariz avançou 4,59 m no sentido do embate e a traseira 1,55 m. Com o contacto atrás, a ordem inverteu-se. Ao centro, ambas as extremidades avançaram 3,24 m, sem rotação. O lado oposto não recebeu danos. As rotações dos embates descentrados foram simétricas, com módulo de 66,9°. Revistas as capturas das portas, dos guarda-lamas e da guinada.

Na mesma execução, três embates consecutivos na parede levaram a frente por 57%, 71% e 100% de deformação, com paragem, fumo e sem ignição. No raspão, o canto mais avançado ficou a 8 503,3 cm e a face sólida da barreira a 8 507 cm. O encontro frontal curto deixou 79% em ambos. O frontal a 212,4 km/h de aproximação destruiu ambos. A resistência passou aos 16 e aos 20 acertos e o teste de dano radial poupou o outro GT.

**Rede local.** `Tests/Walkthrough.ps1 -DebugGame -Scenario Contacts -Pair -Render -NoCapture -LagMs 40 -Fps 30` passou nos dois processos com o módulo 8412, SHA-256 `702E8FB646D5F2B67A893AED6B9EF56CFDB0C4E7B5C478DA9AF98960E35A5F58`. As coordenadas das marcas em quatro materiais coincidiram dentro de 0,11 cm por eixo. Ambos observaram a avaria, a saída do ocupante e da carga, a destruição, a recuperação e os mesmos 87% de integridade em ambos os carros na prova lateral. Foram replicados os mesmos danos da frente do primeiro GT e da lateral esquerda do segundo. Os deslocamentos amostrados separadamente foram 3,34 m no servidor e 3,45 m no cliente, sem sincronização de fotogramas. Não mede latência da Internet nem desempenho de uma cidade cheia.

**Execução em tempo real e janela de revisão.** A sequência com `-Fps 10 -WithAudio` no módulo 8412 passou a 1280 × 800 com 793 fotogramas em 79,767 s, média real de 9,94 FPS. O pico da mistura foi 0,703. O Unreal registou avisos de falta de dados no misturador durante a execução concorrente e no arranque da sessão. A reprodução sem falhas de áudio fica por confirmar. Repetida a sequência completa de 794 fotogramas em passo fixo a 10 Hz no módulo 8413, SHA-256 `3E26A7583548190684AC50AB015C0D0AB71964B7457FC5CE44B1F5886A024CB9`. A janela nativa de `Live -Track` abriu o mesmo módulo em `Treino?Pista`, com som e limite normal de 60 FPS. As alterações simultâneas posteriores na galeria e no campo de treino não fazem parte deste teste. Sem novo pacote Windows nem validação humana de condução.

### Colisão entre GT, resistência e destruição · 12 de dezembro · histórico dos ensaios

Veículos, Carroçaria e Produção integraram os danos na raiz. O servidor usa a velocidade relativa perpendicular à superfície e transfere impulso entre dois GT de massas iguais. Uma pancada descentrada também roda o carro atingido. O estado replicado guarda a resistência e os danos na frente, traseira e duas laterais. O cliente dobra a chapa por patamares, ajusta os faróis e desalinha as rodas. A colisão continua a usar o chassis rígido, sem capotamento nem deformação contínua. O modo de movimento reduzido mantém a informação de estado e evita o abanão de câmara, o clarão e a projeção da explosão.

**Na Doca 08**, escolhe **6** e acelera com **W** para o choque frontal. **7** monta uma colisão em T. **8** mostra a carroçaria de perto. Usa **Espaço** para aplicar um impacto ou mantém a tecla para os repetir. **I** também funciona nas outras zonas. **C** dá a vista lateral e **R** repõe os veículos. **Esc** abre as oito provas.

Valores iniciais de jogo, sujeitos a afinação. O GT parte de 100 pontos. Perde potência abaixo de 64 e começa a deitar fumo aos 45. Com 20 ou menos fica imobilizado, solta a mala e retira os ocupantes. Aos 0 explode e deixa uma carcaça. Cada acerto confirmado no jogo retira 5 pontos. Num GT intacto, a avaria chega ao 16.º acerto e a destruição ao 20.º. Uma colisão pode esgotar a resistência de uma só vez. A explosão é visual e sonora, sem dano em área. Na partida, o regresso à garagem ocorre 20 segundos após a avaria ou destruição mais recente, adiando enquanto o espaço está ocupado.

**Provas no Unreal 5.9, Win64 DebugGame.** `Tests/check.ps1` passou mapa, sons e regras C++. `Tests/Gallery.ps1 -DebugGame -Track -WithAudio` com pasta de capturas passou as oito provas a 1280 × 800 com limite de 60 FPS e a 960 × 600 com limite de 30 FPS. O choque frontal a 212,4 km/h de aproximação destruiu ambos numa única colisão. O contacto em T a 106,2 km/h deixou os dois com 70%, marcou a frente de um e a lateral do outro e deslocou o segundo 2,90 e 3,19 m na amostra após 0,24 s. O teste confirmou a avaria ao 16.º evento, a pausa, a destruição ao 20.º e a reposição da malha. Capturas revistas, pico de áudio 0,750 nas duas gravações. No ensaio a 60 FPS, a primeira alteração da malha demorou 17,29 ms e reutilizar a mesma deformação no segundo GT demorou 0,02 ms. São medições desta execução, sem garantia de cadência. A janela `Tools/Fuga.ps1 Live -Track` abriu com oito zonas e áudio. Módulo 8417, SHA-256 `5E5AD380DF981FC71D08B372054CE0DF85BB0BB0B8DC91FDCE1852DAC984E6E6`.

**Provas da Baía.** O cenário `Contacts` de `Tests/Walkthrough.ps1 -DebugGame -Render -NoCapture` passou em solo até ao passo 15. A mala ficou a 3,10 m do GT avariado. Após a reposição aos 20,00 s, o choque em T de menor velocidade deixou ambos com 90% e deslocou o segundo 3,22 m. Na regressão `Coast` o carro sem condutor percorreu 12,92 m em 2,13 s. Módulo 8744, SHA-256 `A541B2AC008B76A815B8D17418AB30ECE48C19DDAAE76CF3B63D184C7A149789`.

Em rede local com `-Pair -LagMs 40`, servidor e cliente passaram o passo 15 no módulo 8421, SHA-256 `1FD1411175D32274520011B9B62738FD1B10D2665BA720669581A958508EE222`. Ambos viram o primeiro veículo imobilizado com 18%, a mala livre a cerca de 3,10 m, a carcaça e a reposição com 100%. O servidor mediu 20,01 s e o cliente 20,11 s. Após a colisão entre GT, ambos registaram 90% nos dois carros, com dano na frente e no flanco esquerdo. Nas respetivas amostras, o segundo GT deslocou-se 3,12 m no servidor e 3,18 m no cliente. As revisões posteriores à abertura da pista nesta tarefa alteraram apenas o ensaio da Baía. O servidor mede o tempo oficial da reparação. A prova local espera que o observador confirme cada fase crítica antes de preparar a seguinte, para evitar que o arranque ou uma quebra de cadência façam saltar etapas.

A prova de rede usa dois processos locais, um condutor controlado por entradas de jogo e um observador. O teste prepara a mala a bordo e aplica danos controlados até à avaria após o embate na garagem. Usa depois a entrada de disparo da partida para os quatro acertos finais. A Doca 08 testa os vinte eventos isoladamente. A versão Windows distribuída não foi alterada. Se o modelo distribuído não disponibilizar os dados de vértices em CPU, o jogo recorre a vincos visuais. A deformação do modelo empacotado fica por verificar.

### Contactos do Maré GT e acabamentos C2 · 12 de dezembro · histórico dos ensaios

Veículos e Produção integraram na raiz a mesma varredura do chassis na Baía e na Doca 08. O GT conserva o movimento paralelo à parede, perde a componente perpendicular e recua brevemente. A velocidade perpendicular determina a intensidade do som, da oscilação amortecida e dos fragmentos. O servidor movimenta o carro e envia os eventos cosméticos. A opção de movimento reduzido corta a oscilação de impacto e limita os fragmentos. Mantêm-se o chassis cinemático, a travessia pedonal, a lógica da mala e a sondagem central das rampas da pista. Sem deformação, capotamento ou suspensão por roda.

Na **Doca 08**, escolhe **3** e mantém **W** até à barreira. Experimenta **S** para sair, **R** para repetir ou **4** para raspar num obstáculo. Na **Doca 07**, olha para os painéis laterais entre as pistas e a parede. Da entrada para o fundo há pedra, metal, vidro e madeira. Os quatro acabamentos distinguem-se pela marca, pelos fragmentos de barro mate e pelo som. Um painel do cenário não pontua. As placas móveis e os carros não deixam marcas suspensas. Os efeitos reutilizam 24 marcas com duração de cinco segundos e 64 fragmentos por mundo.

Na Baía, o contacto confirmado pelo servidor pode ser ajustado à face decorativa visível nos últimos 145 cm. A consulta usa as caixas locais dos painéis, molduras e remates da família Barro sem ativar colisão de deslocação na decoração. Não testa texels, superfícies curvas ao pormenor ou ornamentos soltos. Mantém as regras da partida. O efeito de um contacto isolado pode perder-se sob perda de pacotes, pois os eventos visuais são multicast não fiável.

**Validação de desenvolvimento.** Unreal 5.9, FugaEditor Win64 DebugGame, módulo 7707 com SHA-256 `2A6E3720E2E72A0ED844ED6E1CA5EB17C3C07393A2C47A4BD85002EE32CB260A`. Passaram as regras de `Tests/check.ps1` e a prova a solo durante a integração. No módulo 7707, `Tests/Walkthrough.ps1 -DebugGame -Scenario Contacts -Pair -Render -NoCapture -Port 18132 -LagMs 40` passou nos dois processos locais. O servidor detetou a janela 29,2 cm à frente da parede. O cliente recebeu as quatro marcas, observou o impacto do GT e a expiração dos efeitos. O GT parou a X = −14 827,5 cm no servidor e −14 827 cm no cliente. Em tentativas anteriores houve tempos de arranque excedidos e uma leitura tardia de duas marcas no mesmo fotograma sob carga. A prova pressupõe que o cliente observa cada contacto antes do seguinte. Não mede o desempenho nem simula perda de pacotes.

A Doca 07 passou os sete modelos e os painéis com áudio até ao passo 168. `Tests/Gallery.ps1 -DebugGame -Track -Fps 30 -WithAudio -CaptureDirectory $pasta` passou no módulo 7707. Saltos de 61,03 e 32,90 m, impacto de 106,2 km/h, repouso a 0 km/h com W, marcha-atrás de 1,09 m e deslize de 6,80 m a 75° de incidência em relação à normal. Pico de áudio 0,376. A prova com limite de 60 passou antes do último ajuste visual, após corrigir a aceleração residual junto à barreira. Os limites não garantem FPS constantes. Registo de arranque interativo por `Tools/Fuga.ps1 Live -Track` às 17h05 com cinco zonas e áudio. O lançador pode reutilizar o módulo testado da Doca 08 quando a assinatura coincidir e houver sessões abertas. A entrega abrange a Baía e o Treino em desenvolvimento. Sem novo pacote Windows, sem validação de outros mapas em construção ou de edições paralelas posteriores.

### Facetas 03 · Direto aprovado e integrado no Unreal · 12 de dezembro

O jogador escolheu **Direto** na [audição no browser](Identidade/Facetas03/index.html#dueto) e pediu um volume base um pouco mais baixo, próximo do Estaleiro. A redução escolhida foi de **4 dB** no volume dos 20 SoundWave das Facetas. O ajuste é comum às três facas e aos contactos. Mantêm-se o volume geral, as sete armas, os desenhos e as animações. A [galeria original](../../.runtime/previews/fuga-facetas-som-03/index.html#dueto) conserva os níveis usados na comparação entre Direto, Cinema e Anterior.

O [banco de som e as fontes](../Assets/Facas/Facetas/Audio/README.md) permitem repor os 20 WAV mono de 16 bits a 48 kHz, iguais byte a byte aos da proposta aprovada. O importador aceita `-FacetasAudioOnly`. A configuração de distribuição inclui os [créditos](../Content/Credits/Facetas/CREDITOS.txt) de Super Foley Pack de dklon sob CC BY 3.0. O pacote Windows fica para a próxima entrega conjunta.

No Chrome foram verificados 234 casos de mistura, os controlos, a navegação, a vista estreita, a apresentação sem WebGL e os downloads. O formato foi aprovado como [regra para as próximas previews com ações](../AGENTS.md#previews-com-ações). As cinco propostas são novas opções de comparação. A versão anterior fica à parte. Os contactos começam com Ar, Personagem, Parede, Metal, Madeira e Vidro. Atualizar os dois AGENTS.md quando houver novos contactos.

No Unreal 5.9, a importação confirmou 20 volumes de 0,630957. O módulo DebugGame 9732 reproduziu os 21 eventos por ordem no ensaio determinístico e em duas gravações em tempo real. O dispositivo assinalou uma interrupção em cada ensaio em tempo real. A [segunda gravação](../output/facetas-direto-03/FUGA-Direto-no-jogo.wav) tem 21,25 s e conserva todos os eventos. O teste separa os movimentos contidos numa inspeção dos sons reproduzidos em simultâneo e rejeitou duas cópias alteradas, uma com um evento extra e outra com um em falta. Passaram os testes gerais de `Tests/check.ps1`. A Doca 07 abriu com a Dueto, o áudio e o Live Coding ativos no módulo 9732, porta 18675.

### Facetas 02 · desenho aprovado, primeira versão de som recusada · 12 de dezembro

O jogador aprovou os três desenhos, nomes e movimentos da [galeria Facetas 02](../../.runtime/previews/fuga-facetas-02/index.html#vortice). A Vórtice conserva o giro. A Dueto e a Vazante têm movimentos de inspeção próprios. As cinco peças e os 20 WAV originais estão importados no Unreal 5.9 em `/Game/Fuga/Facetas/Approved`. O [guia de Facetas](Identidade/Facetas.md) descreve os controlos, as fontes e os testes. O [mapa de som](../Assets/Facas/Facetas/Audio/README.md) identifica os acentos de cada gesto.

Na Doca 07, **8**, **9** e **0** sacam a Vórtice, a Dueto e a Vazante. Cada uma tem um som próprio ao entrar e outro ao inspecionar com **F**. Na Baía, o **F** junto ao carro mantém a interação e **I** continua a inspecionar. O clique esquerdo e o direito têm movimentos e sons distintos. O ar deixa ouvir só a passagem. Uma personagem, uma parede mineral, metal, vidro ou madeira acrescentam um toque específico. Os quatro painéis repetem-se nas duas barreiras laterais da Doca. A revisão preserva as regras de dano, as munições e os pontos.

Validação em desenvolvimento no Unreal 5.9. Passaram `Tests/check.ps1`, a comparação dos 20 WAV com o gerador e os ensaios de Facetas na Doca 07. Foram revistas as 30 capturas de poses (9140) e a sequência de 450 fotogramas (8903). O vídeo de demonstração junta as capturas e os sons na montagem. As gravações do próprio motor foram validadas em separado. Na Baía, o ensaio a solo completou 13 passos e o par local (8412) confirmou a seleção dos três modelos no anfitrião e no cliente. O ensaio de rede não mediu o som nos auscultadores de outro jogador.

A Doca 07 com a Dueto abriu com Live Coding no módulo 8413, SHA-256 `3E26A7583548190684AC50AB015C0D0AB71964B7457FC5CE44B1F5886A024CB9`, com `range=1 ready=1`. A janela foi fechada normalmente. Para rever, usa [FUGA Facetas](Organizacao-FUGA.md#atalhos-técnicos). A gravação desse módulo identificou os 21 eventos na ordem prevista. Sob carga de várias sessões do Unreal, o dispositivo de áudio registou interrupções. Algumas gravações de ensaio perderam eventos. A inspeção em primeira pessoa e os sons aguardam apreciação artística. O pacote Windows continua na versão anterior.

No módulo 8413, a comparação dos 21 eventos do misturador determinístico com as ondas originais confirmou a ordem sem depender da placa de som. Este modo registou 42,71 segundos para cerca de 21 segundos de jogo, pelo que a medição do ritmo depende da gravação em tempo real. O ensaio com dispositivo deteta também falhas de reprodução sob carga, incluindo uma repetição em que a inspeção da Dueto ficou incompleta.

### Facetas 01 · integrado em desenvolvimento, arte recusada · 12 de dezembro

[Guia e fontes da coleção](Identidade/Facetas.md) · [FUGA Facetas](Organizacao-FUGA.md#atalhos-técnicos). A Doca 07 abre com o Dueto pelo atalho ou por `Tools/Fuga.ps1 Live -Range -RangeModel 9`. O Mostruário tem agora dez entradas em Armas. **8** escolhe o Vórtice, **9** o Dueto e **0** o Vazante. **I** ou botão direito para inspecionar, botão esquerdo para o gesto breve e **Q** para recuperar a escolha anterior. A Baía usa os mesmos gestos a pé, sem mala, fora do perfil civil. A seleção é replicada e a animação de pormenor é local. Mantêm-se as regras de pontuação, dano e munições. O pacote Windows continua na versão anterior.

Passaram `Tests/check.ps1`, a Doca 07 a 84° e 104° (31 passos por execução, incluindo movimento reduzido), o cenário Facets do Walkthrough na Baía de treino a solo (13) e em dois processos locais (4 em cada, com observação em terceira pessoa) e o Mostruário (86). A verificação a 104° usou o módulo DebugGame 8742. Os ensaios da Baía e do Mostruário decorreram com a raiz em edição por várias equipas. A afinação posterior do arco do Vórtice é local. A captura final usa o módulo 8744, SHA-256 `A541B2AC008B76A815B8D17418AB30ECE48C19DDAAE76CF3B63D184C7A149789`. A sequência de 450 imagens foi verificada a 1280 × 800. No arranque interativo seguinte, o módulo partilhado 8420 confirmou Live Coding e o Dueto com `FUGA_FACETAS range=1 ready=1`. Sem validação específica da coleção nos três perfis do servidor da Baía aberta.

### Doca 07 · FPS em revisão jogável · 12 de dezembro

Fernando Pessoa assume a integração FPS na conversa de direção. A equipa de animação estudou o encaixe e a de áudio preparou as gravações. A integração usa diretamente o esqueleto, as mãos C2 e as animações da Baía. QA independente reviu o código e capturas nativas. A [ficha de teste](Estaleiro-FPS.md) reúne os controlos, classes provisórias, matriz, capturas e comparações de som.

Para a Brasa a 1280 × 800 usa `Tools/Fuga.ps1 Live -Range -RangeModel 2` e **F7**. O atalho Campo de Treino volta à janela DebugGame ativa da Doca 07, preservando a sessão. Num arranque novo abre a Vaga. **H** esconde os nomes e **B** desliga o som. A sequência **1, F7** repete sete ações numa janela de um segundo. Com **3, F7** a Salina responde uma vez e baixa as três placas disponíveis. **R** recarrega, o botão direito mantido aproxima a vista e **Esc** permite reiniciar a série. **F6** prepara os estados para repetir recargas e interrupções. **J** alterna entre Farol, Maré e sem pendente.

Os sete perfis de treino, as cargas finitas e a resposta dos alvos são locais à Doca. A Baía mantém a autoridade do servidor e os dois espaços anteriores. O ViewTest de dois processos verificou seleção, montagem remota e conservação de 13 e 4 cargas nas sete trocas. No Duel passaram os passos 6 e 8. O módulo DebugGame 7707 usado nestas provas tem SHA-256 `2A6E3720E2E72A0ED844ED6E1CA5EB17C3C07393A2C47A4BD85002EE32CB260A`. O lançador consulta o manifesto do Unreal e confirma o hash testado da Doca quando há fontes mais recentes e sessões abertas. As outras frentes continuam a alterar a raiz.

Na revisão, o atalho voltou ao processo 7360, com Brasa em 1280 × 800, módulo 7707 e Live Coding inicializado. A sessão de desenvolvimento anterior já tinha saído pelo fecho da janela. Nenhuma sessão do jogador foi fechada por esta frente. A raiz continuou em edição pelas equipas da cidade, Facetas, provador e veículos. A ficha distingue os módulos usados em cada prova.

Passaram check, Mostruário, ViewTest a solo e em par, Duel em par e a Doca a passo fixo de 30, 60 e 120 Hz. A pressão de 1,000 s foi igual nos três ensaios. Com limites reais de 30, 60 e 120 FPS, o módulo 7707 mediu 23,01, 57,31 e 33,93 FPS no relógio de jogo com outras sessões em paralelo. Houve também uma repetição de ViewTest com atraso configurado de 60 ms no módulo 8414.

O [ensaio remoto da Brasa](Estaleiro-FPS.md#brasa-em-movimento-no-cliente--12-de-dezembro) passou em dois processos no módulo 8854 com 0 e 60 ms de atraso configurado. As doze amostras mostram um ciclo comum de marcha e corrida e uma pose remota inalterada na aproximação. Houve uma ocorrência sonora dominante por ensaio. O desfasamento de 214 a 247 ms observado na gravação requer medição independente. A revisão não alterou a partida nem reiniciou as janelas do jogador.

O [estudo de áudio](../Assets/Armas/Estaleiro/Audio/EstudosFPS/README.md) fornece 40 efeitos para Vaga e Salina. A [captura do motor](../.artifacts/fps07-live/mix.csv) no módulo 7193 passou o passo 168. Os doze excertos foram ouvidos em mono. A diferença entre A e B chega a 0,04 LU na ação isolada e 1,00 LU na sequência completa. **F8** alterna referência, A e B. **L** isola uma ação, **F9** muda o tratamento acústico e **F10** simula uma fonte afastada. Permanecem pendentes a aprovação artística, a audição simultânea em dois clientes e a autorização de qualquer alteração ao equilíbrio da partida. Não houve novo pacote Windows.

### Estaleiro 07 · integrado em desenvolvimento · 12 de dezembro

A [galeria aprovada](../../.runtime/previews/fuga-estaleiro/index.html) e o [kit para previews independentes](../.artifacts/Estaleiro07-Previews.zip) conservam os originais. Os sete [GLB](../Assets/Armas/Estaleiro/Modelos/) foram comparados byte a byte com os aprovados. Vaga, Brasa, Salina, Falésia, Duna, Norte e Basalto substituíram os modelos antigos, incluindo Eco e Pulso, no Mostruário, na Doca 07 e na Baía. Foram removidas as antigas malhas e pastas do jogo. O pacote Windows histórico e os estudos de referência anteriores não foram atualizados.

Na Baía, 1–7 escolhe o modelo. Q alterna entre a Brasa e a última escolha principal. As seis opções principais partilham a mesma reserva e regras. O modelo e o pendente são replicados. Na Doca 07, usa a roda ou 1–7 e mantém o botão direito para a vista de mira. J alterna os dois pendentes cosméticos, Farol e Maré, e a opção sem pendente. Os sete [sons sintetizados](../Assets/Armas/Estaleiro/Audio/README.md), as texturas, a animação de recuo, a ampliação, os rastos e os acessórios estão em revisão artística. Os pendentes não modificam as regras nem a pontuação.

O módulo Development final tem SHA-256 68473A9A9DF2DE6AFF1505E672B0AD843C5193F2500349987F92CEDBE8AB8410. Passaram Tests/check.ps1, Mostruário (62), treino com áudio (23, pico 0,264), ViewTest (12) e Duel local com dois processos (6 e 8). O teste visual da Baía foi repetido depois de corrigir a orientação das malhas. A importação FBX avisou sobre tangentes quase nulas em Vaga, Falésia e Salina, sem defeito visível nas capturas revistas. A Doca 07 foi reaberta com Live Coding após reinício autorizado. Catálogo de desenvolvimento com 22 entradas e 190 recursos técnicos. Sem novo pacote Windows.

### Doca 08 · pista de testes em 12 de dezembro

O [atalho da pista](Organizacao-FUGA.md#atalhos-técnicos) arranca com `Tools/Fuga.ps1 Live -Track`. No menu escolhe **Pista de testes**. O nível `Treino?Pista` usa a iluminação do treino e constrói apenas o recinto automóvel. O Maré GT verde começa alinhado com o salto longo. A rampa baixa, a barreira de impacto, o slalom e a reta de travagem têm partidas próprias. Há espaço livre para curvas e derrapagens atrás da partida.

Usa WASD para conduzir, Espaço para o travão de mão e C para observar de lado enquanto manténs a tecla premida. As teclas 1 a 5 mudam de zona e R repete a partida escolhida. Esc abre a pausa com seleção por rato, som, movimento reduzido e regresso ao menu.

A pista usa `AFugaCar`, a direção e a aceleração da partida. O voo com gravidade, a colisão contínua com as barreiras e os três sons originais gerados por `Tools/track_audio.py` são locais à pista. A velocidade de impacto corresponde à velocidade do GT antes de parar. A trajetória é cinemática, com uma sondagem central do piso. Não há suspensão independente, deformação ou capotamento. O 3v3 e o pacote Windows mantêm o comportamento anterior.

**Em revisão no Unreal.** Foi usada a configuração FugaEditor Win64 DebugGame para preservar a janela Development. O atalho usa o módulo DebugGame se for o mais recente. O arranque interativo confirmou cinco zonas, áudio e Live Coding. SHA-256 do módulo testado `6E1612B48ADEF377C0669B861C006FC6081E614A24D6E479B4903C826285190A`.

Passaram `Tests/check.ps1`, `Tests/Gallery.ps1 -DebugGame -Range` e `Tests/Gallery.ps1 -DebugGame -Track -Fps 60`, também com os limites 30 e 120. Os limites não garantem a cadência efetiva. Nos três percursos, o GT atingiu 106,2 km/h, saltou 61,03–61,05 m e 32,91–32,95 m e parou na barreira a 82,85 m da partida. O percurso testa ainda derrapagem, travagem, reposição, pausa, som e regresso ao menu. A face de topo das rampas deixou de contar como piso no lançamento. A captura a 30 com `-WithAudio -CaptureDirectory .artifacts/track08` confirmou a mistura audível depois de corrigir o silêncio da execução sem foco. [Partida](../.artifacts/track08/start.png) · [Salto](../.artifacts/track08/jump.png) · [Impacto](../.artifacts/track08/impact.png) · [Pausa](../.artifacts/track08/pause.png) · [Áudio](../.artifacts/track08/track.wav). A revisão da sensação de condução pelo jogador fica em aberto.

### Histórico da Doca 07 antes do Estaleiro · 12 de dezembro

A revisão habitual usa o Unreal em modo de jogo com Live Coding. O [Campo de treino](Organizacao-FUGA.md#atalhos-técnicos) arranca com `Tools/Fuga.ps1 Live -Range` no mapa isolado `/Game/Fuga/Maps/Treino`. Também está no menu e na inspeção dos modelos. O painel de pausa permite escolher modelos, mudar o movimento das placas, reiniciar a série e regressar ao menu. Os nove modelos partilham a mesma interação de treino. A partida na Baía conserva Eco e Pulso.

A coleção Cais substitui as cinco peças Arcade e os dois acabamentos anteriores. Os sete modelos têm malhas e materiais próprios em `/Game/Fuga/Cais`. Existem 24 entradas de exposição e 184 recursos técnicos no projeto. O ficheiro Blender foi atualizado. A versão Windows instalada e as capturas históricas correspondem à entrega anterior.

O módulo FugaEditor foi recompilado após encerrar a sessão de jogo com autorização. As verificações `Tests/Gallery.ps1` e `Tests/Gallery.ps1 -Range` passaram nos passos 62 e 24. Os testes usam portas distintas para o plugin MCP do editor. A sessão interativa confirmou a abertura de Treino com Vaga, nove opções, cinco placas e inicialização de Live Coding. Não foi criado outro pacote.

### Revisão direta no Unreal · 12 de dezembro

A revisão de alterações decorre no Unreal. O [Mostruário](Organizacao-FUGA.md#atalhos-técnicos) arranca o projeto com `Tools/Fuga.ps1 Live -Inventory`, através de UnrealEditor em modo de jogo e com Live Coding. Usa o visual normal. Esc abre o pavilhão, outro Esc abre o menu. O [treino com o atelier](Organizacao-FUGA.md#atalhos-técnicos) e a [interface do editor](Organizacao-FUGA.md#atalhos-técnicos) incluem o perfil experimental. Usa apenas a janela adequada ao pedido. O pacote Windows continua a ser a última entrega validada.

Verificação local do novo atalho do Mostruário após recompilar FugaEditor Win64 Development. O log confirmou inicialização de Live Coding, FugaGalleryMode, 24 modelos, 167 recursos e 11 animações. O novo arranque não empacotou o jogo. Não foi testado um patch C++ nesta execução. Mais detalhes no [guia do atelier](Identidade/Atelier.md).

### Mostruário e estúdio · 12 de dezembro

[Inventário no Unreal](Organizacao-FUGA.md#atalhos-técnicos) · [19 capturas e índice de recursos](../../.runtime/previews/fuga-mostruario/index.html) · [Departamentos e equipa de produção](../AGENTS.md#estúdio-fuga)

O jogador dirige a visão criativa. A produção reúne os departamentos na mesma conversa, com um responsável por tarefa e até dois especialistas em paralelo. Nesta iteração, Personalização fez o provador, Veículos tratou da saída em andamento e QA preparou o teste de inércia. Produção integrou a interface, as mãos, os movimentos, a validação e a entrega.

| Área | Estado e critério |
| --- | --- |
| Assets | O catálogo do pacote contém 24 modelos e 167 recursos técnicos, incluindo 11 animações. As capturas de QA têm ainda um visitante e a sua ficha, criados apenas pelo teste. O índice da página lista os nomes e pastas do projeto. Os tipos sem visualização própria têm uma ficha no jogo. |
| Inventários | Nove entradas em Carros, com as duas versões do GT e sete estudos. Nove em Armas, com Eco, Pulso, cinco adereços Arcade e dois acabamentos originais de exposição. Marola e Pisco reutilizam malhas. |
| Personagens | Estudo em revisão artística. Manny e Quinn têm seis escolhas em cada uma das quatro categorias de roupa e seis de rosto. Guardar ativa o perfil em solo. O equipamento em rede continua por equipa. A [referência do jogador](https://www.youtube.com/watch?v=BMB_0zXChNI) orientou as categorias e a aproximação da câmara. Não foram validadas todas as combinações. |
| Veículos | Saída voluntária em andamento quando há espaço livre. No ensaio de dois processos, o GT vazio percorreu 12,86 m no anfitrião e 12,65 m no cliente, com paragem após 2,12 s em ambos. O teste começa a observar antes da aceleração. |
| Animação e interface | Menu com câmara no pavilhão, inventário pesquisável, HUD da partida, luvas e transições da primeira pessoa. O ragdoll foi preservado. A apreciação do visual e da sensação de movimento cabe ao jogador. Não foram integrados sons dos estudos recusados. |
| Ferramentas | O atalho Live verifica a data do módulo quando arranca. Com uma janela do projeto aberta, mantém a sessão existente. O arranque a frio com recompilação do editor está por verificar. |

**Entrega Windows verificada.** O executável `D27E8AF47B9AD84F84B781CAFF869530A68C01B113807B682AF851005A0928A9` passou `Tools/Test-Fuga.ps1 -Suite All -Parallel` com o conteúdo `340B23318331D5DA2C35608861521F245187987A32B7C2D2505D0E0235786D6A`. O teste do Mostruário passou até ao passo 60. A suite incluiu solo, Varanda a 30/60/120 FPS, dois processos e três rondas 3v3 locais, com 1882 amostras na prova de equipas. A instalação em `Builds/FUGA/Windows` foi verificada sem diferenças. O arranque pelo atalho do inventário confirmou o modo `FugaGalleryMode` e as contagens do catálogo. O ensaio não mede a qualidade da ligação pela Internet.

### Revisão em 12 de dezembro · Maré GT e definições

A [referência confirmada pelo jogador](Identidade/Ensaio/GT-Impacto.png) é o Maré GT verde de Impacto. A partida recupera a malha SportsCar, vidros, rodas e as duas tintas. Em curva, o travão de mão cria desvio lateral e a câmara segue parcialmente a trajetória. O HUD da partida mostra estados e objetivos. As instruções ficam em **Esc → Controlos**. As cinco definições persistem por perfil. A ronda avança com o menu aberto.

O pacote Win64 de SHA-256 `83D88C110C9F5660D57E0AFFFF09903A456859D3E1DE82D12952F70357A5C912` passou a suite All, incluindo os seis processos locais. O teste de rede agora repete a substituição de um ficheiro se o Windows o estiver a ler. O cenário Settings confirmou gravação no disco em solo, anfitrião e cliente. Drift passou em 30/60/120 FPS. Num ensaio renderizado em simultâneo com outras instâncias, a velocidade após a curva ficou abaixo do esperado dentro da garagem. A repetição renderizada recuperou de 22,2° para 1,2° com velocidade de 19,4 m/s. A estabilidade da manobra sob carga continua por verificar. Instalado em Builds/FUGA/Windows. A verificação posterior confirmou os hashes do binário e do conteúdo, com zero ficheiros por instalar.

**Direção de arte** · O utilizador rejeitou as misturas novas e considera o estilo do protótipo Web demasiado infantil. Os modelos, animações e misturas do estudo Web ficam separados da partida. O critério para novas escolhas visuais passa a ser o próprio Unreal. O [atelier nativo](Identidade/Atelier.md) é um estudo opcional no editor. O executável acima conserva a arte das personagens em produção. A próxima frota deve seguir o GT confirmado, com aprovação no motor antes de a integrar.

## Decisões do jogo

- **[Câmara e perspetivas](Identidade/Camera.md) · Pedido · 12 de dezembro de 2026.** A pé, o jogador alterna entre primeira e terceira pessoa. Por defeito, apontar ou disparar ativa a primeira pessoa, com regresso rápido à vista escolhida ao largar ambos os comandos. A troca automática pode ser desligada. Nos veículos, todos os ocupantes ficam em terceira pessoa. A implementação e os testes no Unreal ficam [pendentes no roadmap](../ROADMAP.md), sem data prevista.
- **Último Ferry** é um FPS original 3v3 em Unreal Engine 5.9, C++ e Windows. Na Baía da Maré, as equipas têm três minutos para abrir o cofre, transportar a mala amarela e entregá-la no ferry. O mapa compacto favorece encontros frequentes.
- **Multiplayer entre pessoas.** Poente e Nascente têm três lugares cada. Os jogadores escolhem como colaborar. As vagas ficam livres. Os bots servem apenas para simular participantes durante o desenvolvimento. Esta decisão substitui o plano inicial de IA.
- **Passe da varanda.** O condutor pode receber a mala na bagageira em movimento. Um adversário pode intercetá-la. Um ressalto pode obrigar a equipa a sair do carro. O servidor decide a posse, incluindo disputas e desconexões.
- **Mostruário.** Exploração livre, comparação à mesma escala e catálogo técnico separado dos modelos completos. A expansão inclui uma frota original, adereços Arcade e personalização independente para Manny e Quinn.
- **Prioridades.** Resposta dos controlos, acordo entre jogadores sobre a posse e o resultado, improvisação em equipa e leitura visual da jogada. Medir a qualidade antes de aumentar o mapa.

Consultar o [plano v5](../../.outputs/FUGA-prompt.md), o [pedido do Core](../../.outputs/FUGA-Core-01.md) e a [revisão de multiplayer](../../.outputs/FUGA-AI-01.md). O último ficheiro manteve o nome antigo. Estes documentos contêm contexto histórico e os pedidos posteriores têm precedência.

## Histórico das entregas separadas

| Frente | Onde está o trabalho | O que ficou demonstrado |
| --- | --- | --- |
| Base e Visual | [Projeto principal](../README.md) e [Arranque atual](Organizacao-FUGA.md) | As versões 0.3 e 0.4 Impacto foram retiradas na limpeza de 12 de dezembro. O primeiro Mostruário foi testado com 10 modelos, 115 recursos técnicos e regresso à partida. Falta avaliação auditiva. |
| Expansão visual | [Blender](../Assets/Partilhados/FUGA.blend), [Garagem](../Assets/Veiculos/Modelos/Garagem), Arcade (histórico) e [Guarda-roupa](../Assets/Vestuario/Modelos) | A sessão reportou 22 modelos no teste do Unreal. Há sete veículos, cinco adereços e três conjuntos exportados em GLB. A personalização prevê quatro opções em cada uma das quatro categorias. Verificar a entrega Windows após a correção dos materiais, a persistência por personagem, o cancelamento e o uso em solo. |
| Core | [Arquivo com o relatório INTEGRACAO.md](Historico/FUGA-Core-Equipa.zip) | A sessão validou o passe, a interceção e o ressalto a 30, 60 e 120 FPS e a posse em dois processos locais. A revisão seguinte tratou quebras, traçantes e mira desalinhada ou a tapar o alvo. A amostra a 1080p teve p95 de 16,24 ms e p99 de 30,29 ms. Outras instâncias usavam a gráfica. Não há ganho percentual demonstrado. |
| Equipa | [Guia atual](Equipa.md) e [arquivo de testes](Historico/FUGA-Core-Equipa.zip) | Seis processos locais, três rondas, vagas, entradas tardias, reconexões e recusa do sétimo jogador. |

Os resultados da tabela são das sessões de origem. Às 09h27, o Core confirmou a conclusão da revisão e a passagem dos testes de mira, traçantes, Varanda, Pass, Duel e Round. A continuação da Equipa partilha histórico com a sessão de desenvolvimento e representa a mesma entrega. Continuam por validar a experiência com pessoas em computadores distintos, a ligação pela Internet e o desempenho sem concorrência na gráfica.

## Identidade e ordem de trabalho

**C2 · Barro mate aprovado em 12 de dezembro de 2026.** Os três especialistas concluíram a primeira aplicação do [guia visual da Baía em jogo](Identidade/Baia-em-jogo.md). A ilustração do menu estabelece a referência. A primeira aplicação de C2 abrangia os 18 quarteirões, as equipas em partida, o Maré GT, a mala, o mercado, as garagens, o câmbio, o ferry e a margem oposta.

| Agente | Responsabilidade no projeto | Estado |
| --- | --- | --- |
| Menu inicial | Ilustração da Baía, Jogar Último Ferry, Mostruário, Sair e redução do movimento | Integrado. Navegação por rato e teclado testada |
| HUD | [05 · Bruma](Identidade/HUD.md) para o HUD, mapa, classificações e definições | Aprovado e fechado na raiz oficial. A Baía aberta é a referência para o minimapa, os aliados, o equipamento e os pings. |
| Efeitos sonoros | Navegação, confirmação, lançamento, receção, ressalto e ambiente do cais | Integrados. Seis WAV verificados e incluídos no pacote |

## Integração no projeto principal

Mantém [Builds/FUGA/Windows](../Builds/FUGA/Windows) como destino único. Consulta o [README](../README.md) para os comandos. Atribui a compilação e o empacotamento a um responsável de cada vez. Os patches das cópias históricas já foram integrados.

### Barro mate em partida · 12 de dezembro de 2026

A alteração visual mantém as 279 caixas de colisão do cenário. As 56 512 peças decorativas são instâncias distribuídas por 115 grupos. A pasta [Assets](../Assets) contém as formas arredondadas, a carroçaria, as rodas, a tampa e a mala. Consulta o [guia de reprodução](Identidade/Baia-em-jogo.md) e a [comparação visual](../../.runtime/previews/fuga-barro-mate/index.html).

No teste com seis processos, a câmara de um jogador mostrou o corpo de um colega no mesmo ponto de partida. A escolha de pista agora tem em conta o lugar de equipa e a posição dos outros jogadores. O ensaio de rede verificou seis posições distintas à entrada, após o reaparecimento e após cada uma das três rondas. Os cinco clientes regressaram ao menu quando o anfitrião saiu.

A validação completa passou antes da correção das pistas. Depois da correção, Rules, Game e Network passaram com o binário Windows de SHA-256 `1FC3A60033936758EB8D46056126056CDA3CE8A9071028B35B70392C48F4A7C1`. Na primeira tentativa em paralelo, a tarefa de Game perdeu o caminho do script no PowerShell. A execução com caminho explícito passou. A visita visual registou oito vistas. Numa captura inicial sob carga faltou parte da geometria enquanto o motor carregava. A repetição mostrou a rua e a personagem completas. Falta medir a fluidez numa máquina sem outras instâncias gráficas.

Enquanto o jogo estiver aberto, a substituição direta fica bloqueada. O publicador de utilização única em [Tools/Publish-Fuga.ps1](../Tools/Publish-Fuga.ps1) espera que o jogo feche, verifica a identidade dos ficheiros e instala o pacote validado sem tocar em Saved. Antes de empacotar novamente, confirma o hash de `Builds/FUGA/Windows/Fuga/Binaries/Win64/Fuga.exe` e se existe um publicador a aguardar. A pasta Saved/StagedBuilds é a preparação interna do Unreal.

### Histórico de validação antes da atualização 3D

O orquestrador original terminou a integração e a validação. Os testes Game e Network registaram o mesmo SHA-256 do executável de jogo em `Fuga/Binaries/Win64` antes e depois dos ensaios, `50B506E2AAC01EE4731DCE2F451F7ADC0DE6323CDAAA1776081C2533DA5AA87F`.

| Conjunto | Resultado |
| --- | --- |
| Rules | Passaram as regras C++, os cinco testes da Baía e a verificação dos seis ficheiros de som. |
| Game | Passaram o Mostruário até ao passo 50, o passe, a vista renderizada, a Varanda a 30, 60 e 120 FPS, a ronda a solo, a cidade e os três modos de arranque do treino. Sem bots por omissão. |
| Network | Passaram a Varanda com e sem 40 ms de atraso simulado, Duel, Round, a entrada tardia, a saída do condutor e do portador, a disputa do sexto lugar, a recusa do sétimo, o reaparecimento, três rondas 3v3 e o regresso dos cinco clientes ao Mostruário após a saída do anfitrião. |
| Imagem e som | Uma segunda execução do teste 3v3 com imagem em clientes selecionados passou as três rondas. O Mostruário e uma ronda a solo passaram também com áudio ativo. A página de revisão inclui capturas do Unreal e os WAV de origem. Testadas a ampliação e a reprodução das seis amostras no Chrome. |

Os ensaios de rede usaram processos automatizados no mesmo computador. Falta jogar com pessoas em máquinas diferentes, avaliar a mistura sonora durante uma partida e medir o desempenho da rua em 3D sem concorrência na gráfica.

## Estudos e integrações

### Caldeira · estudo aprovado · 12 de dezembro de 2026

[Galeria completa](../../.runtime/previews/fuga-caldeira/index.html#nevoa) · [Painel compacto](../../.runtime/previews/fuga-caldeira-painel/index.html#nevoa) · [Sala local](Organizacao-FUGA.md#atalhos-técnicos) · [Reprodução e limites](../Tools/Caldeira/README.md)

Estudo independente em Unreal 5.9, dentro de Tools/Caldeira. Assets/Granadas/Caldeira/Modelos contém os sete GLB e FBX. Assets/Granadas/Caldeira/Audio tem os nove WAV originais. A galeria usa capturas do Unreal. O painel tem 24 ângulos por peça e o kit de importação. A versão completa oferece 48 ângulos e o projeto com os recursos UE. Ambos incluem perfil, topo e nove ensaios de 6 s com som.

Na sala, 1–7 escolhem Névoa, Sismo, Lume, Breu, Farol, Alga e Eco. T e H na Névoa permitem comparar um corte e uma abertura ampla no volume. O fumo volta a cobrir o marcador em ambos os casos. Passaram os 14 passos de input no Unreal, a reimportação dos 14 modelos no Blender, a validação de 350 vistas, a leitura dos nove vídeos e das pistas de áudio e os testes de interação e downloads no Chrome. O clarão da HE deixou de tingir o fumo antes do evento. Comparação dos fotogramas 35, 46, 54 e 93 com o ensaio de referência confirmada após a correção. SHA-256 do módulo Development Caldeira F094C902B8979EFF284B30E6581BC13FC08C663DB96B2BCA455D903FF4B4DD85.

O jogador aprovou a galeria e pediu a integração na partida com o tratamento visual do Estaleiro. A sala original mantém a câmara fixa, o cais de estudo e a trajetória animada para comparação.

### Caldeira · Baía e Doca 09 · 12 de dezembro de 2026

**Validado para testes locais.** A última verificação conjunta da Caldeira usou o Unreal 5.9 DebugGame 9732, SHA-256 `986C867F9A446AAFD66F0E79649D8A5BFCEAF70D658F9EFA7F10A98E037D2284`. Com a pasta temporária do Codex vazia, passaram a Baía com dois jogadores locais, a Doca 09 com personagens e a regressão da Doca 07. Os registos de carregamento e o resultado de `Tests/Gallery.ps1` confirmam o mesmo módulo nos três cenários. A Baía e a Doca 09 correram sem renderização e sem som nesta ronda. As capturas visuais abaixo identificam a versão em que foram obtidas.

**Integração no projeto principal.** O atalho [FUGA - Caldeira na Baia](Organizacao-FUGA.md#atalhos-técnicos) arranca o Fuga.uproject na Doca 09 no perfil de ladrão. A Doca 07 continua a ser o Campo de Treino do Arsenal. O [arquivo do estudo aprovado](Historico/FUGA-Caldeira-2026-12-12.zip) inclui a galeria, os sons, os modelos e o kit da sala original. Extrai-o antes de abrir o `index.html`. As [15 capturas da Baía e da Doca 09](../output/Caldeira-2026-12-12/Baia/) documentam a integração no jogo. O inventário original de 403 ficheiros foi conferido por SHA-256 antes da remoção das cópias temporárias. O SHA-256 do arquivo é `33570AB1352A4FE093E462DE2A80B084FE97426DA83F9BFF89312399B2CA43AD`.

**Validação local.** No módulo DebugGame 8890 do Unreal 5.9, SHA-256 `18745C81142D15A35F4B6982595A282F8D11459134BD9C797E347B7E2A32A028`, passaram a Doca 09 e a Baía com dois jogadores locais sem renderização. Passaram também os testes de mapa, sons de referência, regras C++ e os 14 passos de teclado da sala de estudo. O teste de rede da Caldeira passou a confirmar o módulo carregado em cada processo pelo registo do Unreal e a comparar o SHA-256 com o ficheiro identificado no início do ensaio.

**Após a limpeza.** Os dois jogadores locais passaram o teste da Baía no módulo 9373, SHA-256 `994B0C2616535DC481853ADC4DB60FE771D5640B13E9426E398135D28E6A6DDD`. A Doca 09 passou o ensaio da Caldeira no módulo 9374, SHA-256 `1E1DD86A8CF21D1E41801F7CAD4E02B9430042CD6A22B1C85B178B81EA395623`. O mesmo módulo estava carregado na janela de simulação e passou os testes do Estaleiro na Doca 07, com 42 passos no ensaio dos acessórios e 109 na regressão do campo. O pacote Windows continua a cargo da entrega conjunta.

O módulo principal passa a usar os modelos e o áudio em `Content/Fuga/Caldeira`. O servidor gere o equipamento, o voo no mapa e a interação com personagens. As regras e comandos estão na [Baía aberta](BaiaAberta.md#caldeira). O ensaio de aceitação em Unreal é [Tests/caldeira.py](../Tests/caldeira.py).

O ensaio com duas instâncias locais e o da Doca 09 passaram em Unreal 5.9 DebugGame 9276, SHA-256 `A7295588AEC8174EE589BF510C27131ED3749DBF287EEED474E8126DCF6F3023`. O primeiro usou um servidor com jogador e um cliente sem renderização. O segundo incluiu capturas do treino e cinco personagens autónomas. A Sismo provocou queda física do polícia e deixou o aliado e o civil com 100 de vida. No cais, o segundo jogador perdeu e recuperou a visão, teve dano continuado com o fogo e o gás e lançou o Eco. Ambos observaram os eventos de corte e dispersão. O isco foi verificado no estado da IA com as deslocações em pausa. Os testes de mapa, sons de referência e regras C++ também passaram.

Durante uma execução com falta de memória, a nuvem foi replicada mas o cliente não registou a oclusão interior. O módulo 9140 limita a diferença entre o relógio de rede e a transição observada localmente por quem viu o voo. A replicação mantém a idade enviada pelo servidor para entradas a meio da nuvem. O material desta versão chama-se `M_MareDensa`. A sala original mantém os seus recursos separados.

A repetição com imagem passou nas duas instâncias do módulo 9140, SHA-256 `D24765ED432C442200690AD36CB192CF8292D21CDF3E1DF393E66C750FB73CB3`. O anfitrião renderizou a Baía a 1152 × 720, o cliente correu sem renderização e ambos registaram a abertura na Névoa. As capturas mostram a abertura pelo tiro e o fecho, a dispersão pela Sismo e o regresso do fumo. Na câmara do anfitrião, os 829 440 píxeis da flash tinham RGB 255, 255, 255 e os do centro do fumo tinham RGB 169, 180, 187. No cliente, a Sismo reduziu a vida a zero com física do corpo ativa. Em ensaios separados a vida passou de 100 a 91 e depois 64 no fogo e de 100 a 96 e depois 88 no gás.

A janela de revisão abriu a Doca 09 no perfil de ladrão, com cinco personagens e três carros. Uma compilação partilhada atualizou o manifesto antes do arranque. A janela carregou o módulo 8903, SHA-256 `71E07A4CA9BD46018B1F84A7C241148EBCC1C5E021EF8199CA2F6C583DDDEDAE`. O ensaio `--dock` repetido nesse mesmo módulo passou, incluindo oclusão, flash, isco, queda, proteção do aliado e do civil, F5 e troca de perfil.

As medições são locais. Não abrangem latência pela Internet, o custo com várias nuvens sobrepostas, a mistura sonora ou uma versão empacotada. O teste automático usa `-NoSound`. A janela interativa iniciou áudio estéreo a 48 kHz. O Unreal registou falhas de alimentação do áudio sob carga com outras sessões abertas. Fica por medir a mistura em condições normais. O servidor anterior na porta 7777 ficou intacto.

### Precisão do Estaleiro e estudo de acessórios · 12 de dezembro de 2026

Na raiz, a [Doca 07 e a Baía](Estaleiro-FPS.md) usam os mesmos sete perfis de ação e pose. Parado, agachado, com a mira aberta ou a andar devagar, a trajetória central segue a vista. O impulso visual fica em 8,5% da base antes do ajuste do zoom. O desvio cresce em marcha normal, corrida e deslize. Shift corre, Shift com a mira abranda e Alt esquerdo dá marcha lenta. A Salina tem resposta imediata com leque e o Basalto conserva um grupo mais estreito. Na Baía continuam a existir dois saldos partilhados. Os originais e os materiais mantêm-se. Foram corrigidas duas incompatibilidades de tipos em FugaDamage.cpp e FugaFacetas.cpp para permitir a compilação partilhada.

Provas da Doca a 960 × 600, passo fixo de 30 e 60 FPS. Nas duas execuções passaram o passo 109, as 21 medições sem desvio central, os sete desvios de marcha e as duas placas laterais com o centro livre na Salina. A Baía passou HandlingTest no passo 19 com 42 capturas e os sete modelos. Tests/check.ps1 e a matriz isolada de 1176 combinações também passaram. DebugGame 9140 para Baía e Doca a 30 FPS, SHA-256 D24765ED432C442200690AD36CB192CF8292D21CDF3E1DF393E66C750FB73CB3. Doca a 60 FPS em 9277, SHA-256 BC363293C98405BBADAADA38BF2B862BA5DABF616EADDF5B90B92835D84B23B2. No arranque da revisão Live, PID 40224 carregou o módulo 8413, SHA-256 3E26A7583548190684AC50AB015C0D0AB71964B7457FC5CE44B1F5886A024CB9, na Doca 07 com Salina e sete modelos disponíveis. O manifesto varia com as outras compilações. Sem novo pacote Windows.

A [galeria dos nove estudos](Estaleiro/Acessorios/index.html#bruma-baixa) foi aprovada pelo jogador e promovida à raiz. Três miras, três carregadores e três peças de boca. Bruma Baixa e Pôr do Sol são lendários. A integração final está descrita no [guia do Estaleiro](Estaleiro-FPS.md#equipar-os-nove-acessórios). A primeira pessoa reutiliza a animação do projeto com poses específicas. A terceira pessoa conserva os clips do corpo.


#### Verificação em rede do Estaleiro · 12 de dezembro

O [guia por modelo](Estaleiro-FPS.md) reúne os comandos e as provas reutilizáveis. Os outputs de teste desta revisão foram dispensados pelo jogador. Após separar o início da marcha da observação de repouso e aguardar a estabilização do cliente, ViewTest com RemoteMotion passou no anfitrião (8) e cliente (20). As sete trocas conservaram 13 e 4. A Brasa teve um evento e três amostras de recarga a 19%, 51,4% e 81,1%. O ciclo de corpo em terceira pessoa é partilhado na marcha e corrida. A mão de apoio parece baixa na corrida. Não se ensaiou a sequência remota completa nos outros seis modelos. Sem perda ou latência induzida.

O arranque do servidor usou o 8966, SHA-256 83E19F7A36AC53CAF31D410AD52E4D468DBEBF61FA5D0D1BAC7C94CAA368E0E4, e o cliente carregou o 8887, SHA-256 2D855A2F1FB920730370E7840BE9F27CE03EE50573B4D3B31EB33EFCF79CAB2F. A janela inicial 40224 encerrou normalmente. A sessão de treino 32208 voltou a usar o 8413.

### Estaleiro 07 aprovado e integrado · 12 de dezembro de 2026

O jogador aprovou o trabalho da sessão, incluindo os nove acessórios. A [coleção original](Estaleiro/Acessorios/index.html#bruma-baixa), os [comandos e testes](Estaleiro-FPS.md#equipar-os-nove-acessórios), os modelos, as fontes, os materiais e o importador ficam na raiz do FUGA. A Doca 07 usa K ou Tab e Acessórios. A configuração inicial mantém a arte original e o perfil guarda três escolhas por modelo. A Baía recebe a seleção quando a personagem entra e mostra as peças do outro jogador. Alterar a seleção não acrescenta carga. Os parâmetros de capacidade, som e zoom são escolhas de equilíbrio para a primeira integração, sujeitas ao refinamento posterior pedido.

Nove GLB conferidos por hash, nove malhas e 13 instâncias de materiais verificadas no disco. O teste de rede em dois processos passou nos passos 8 e 20 do módulo 9373 com escolhas distintas nos sete modelos, troca de saldo e animações da Brasa. SHA-256 994B0C2616535DC481853ADC4DB60FE771D5640B13E9426E398135D28E6A6DDD. Depois da correção visual das miras, o módulo 9374 passou a prova de acessórios a 60 FPS com 42 passos, 63 combinações individuais, reposição e conservação de carga. A prova geral da Doca a 30 FPS passou o passo 109 com os sete modelos. SHA-256 1E1DD86A8CF21D1E41801F7CAD4E02B9430042CD6A22B1C85B178B81EA395623. Passaram também os testes de mapa, som e regras C++. Não houve nova prova de rede após a correção visual nem teste em servidor público.

Na janela Live do Campo de Treino o arranque confirmou Salina e sete modelos disponíveis. O manifesto partilhado carregou 9732, SHA-256 986C867F9A446AAFD66F0E79649D8A5BFCEAF70D658F9EFA7F10A98E037D2284. Não houve novo pacote de distribuição. A pasta temporária do Codex e os outputs da sessão foram enviados para a Reciclagem. Mantiveram-se as provas reutilizáveis e os ficheiros das outras frentes.
