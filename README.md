# Shadyport · Foz

**Play Shadyport** abre o menu de desenvolvimento com Live Coding. Também podes usar `.\Tools\Shadyport.ps1 Live -Menu`. Escolhe **A minha base** para entrar na Baía ou usa os outros destinos do menu para testar.

[Guia do projeto](Docs/Organizacao-FUGA.md) · [Originais](Assets/) · [Código](Source/Shadyport/) · [Recursos no Unreal](Content/Shadyport/)

O mapa oficial da Baía é a **Foz**. O circuito liga Porto, Gaia, Marina e Ilha do Meio. Abre o jogo pela base com `Tools/Shadyport.ps1 Live -Base`.

A tua base fica fora dos servidores. Entra na Baía como **ladrão, polícia ou civil**. Explora as caixas e vende o saque no cais de carga, investiga denúncias ou trabalha nas entregas. Cada jogador entra e sai ao seu ritmo.

Consulta a [economia da Baía](Docs/Economia.md) para os assaltos, a venda no cais, os preços da Casa da Maré e o equipamento aprovado.

## Primeira instalação no Windows

Instala o Git com Git LFS, o Unreal Engine 5.9 com os templates e o Visual Studio com as ferramentas C++ para jogos e o Windows SDK. No PowerShell, na pasta onde queres guardar o projeto, executa estes comandos.

~~~powershell
git lfs install
git clone https://github.com/johnnyzao/Shadyport.git
cd Shadyport
git lfs pull
.\Tools\Shadyport.ps1 Build
.\Tools\Atalhos.ps1
.\Tools\Shadyport.ps1 Live -Menu
~~~

O instalador cria o atalho **Play Shadyport**. Para teres também os acessos técnicos em `Tools/Atalhos/`, executa `.\Tools\Atalhos.ps1 -Tecnicos`.

Se o motor estiver fora da localização habitual, define a variável de ambiente UE_ROOT com o caminho da instalação. Na primeira compilação, o projeto recria o efeito NS_Ricochet a partir do Niagara instalado no teu PC. Os executáveis, os perfis e a cache ficam fora do Git.

## Trabalhar em equipa

Começa cada tarefa com a branch main atualizada. Cria uma branch por alteração e abre um pull request para revisão. Antes de editares um mapa ou outro recurso binário do Unreal, combina com a equipa quem fica responsável pelo ficheiro. Para validar as regras antes de publicar, executa `.\Tools\Shadyport.ps1 Test -Suite Rules`.

## Jogar a versão de desenvolvimento · Unreal Engine 5.9

Abre a base com `Tools/Shadyport.ps1 Live -Base`. Para criar um servidor independente neste PC, usa primeiro `Tools/Shadyport.ps1 Live -CityServer`. Consulta [A base e a Baía](Docs/BaiaAberta.md) para os comandos, a persistência e os limites desta versão.

## Zona de Testes

Escolhe **Zona de Testes** no menu ou usa `Tools/Shadyport.ps1 Live -Patio` para entrar no Pátio da Foz. O mapa dá acesso à base privada e à cidade da Bahia, com Porto, Cais de Gaia e Marina. O Vestuário continua no menu.

Na cidade, vende o saque a pé na faixa marcada do cais de carga. As mercadorias também podem ser vendidas no balcão ao lado.

## Pacote Windows · Win64 Development 0.4.0

[**Abrir Shadyport para Windows**](Builds/Shadyport/Windows/Shadyport.exe) · [Jogar com amigos](Docs/Equipa.md) · [Roadmap](ROADMAP.md)

Mantém as pastas Engine e Shadyport junto ao Shadyport.exe. No menu, escolhe **Jogar** para abrir a base e entrar na Baía ou **Vestuário** para mudar a personagem. Escolhe **Zona de Testes** para entrar no Pátio.

Na raiz do projeto, abre o PowerShell. Cada linha inicia um modo independente.

```powershell
.\Tools\Shadyport.ps1 Play
.\Tools\Shadyport.ps1 Solo
.\Tools\Shadyport.ps1 Pair -Port 17931
```

Os atalhos anteriores `Varanda`, `Solo -Training` e `Live -Training` também abrem o Pátio da Foz. Para novas sessões, usa `Live -Patio`.

## Nome e ícone

O [arquivo de marca de 12 de dezembro de 2026](Docs/Identidade/Marca/2026-12-12/README.md) reúne os nomes propostos, os slogans e a [galeria dos dez ícones](Docs/Identidade/Marca/2026-12-12/Galeria/index.html#collection). O favorito do jogador é o [02 · Lookout](Docs/Identidade/Marca/2026-12-12/Galeria/icons/lookout.png). O nome continua em aberto.

## C2 · Barro mate

O [guia visual da Baía](Docs/Identidade/Baia-em-jogo.md) orienta o jogo. O menu apresenta o Maré GT em movimento de câmara no Unreal. Usa **M** para consultar a carta da Baía. Nas partidas, a Baía usa fachadas, toldos, azulejos, árvores, uma torre do relógio e um cais de carga em barro mate. O Maré GT recupera a carroçaria, os vidros e as jantes da versão Impacto. A mala mantém o acabamento em barro mate.

O menu abre com **Jogar** selecionado. Usa o rato ou as setas e Enter. Os novos sons assinalam navegação, confirmação, lançamento, receção e ressalto da mala. O ambiente do cais acompanha a sessão. **=** alterna as confirmações em jogo.

Para reimportar a ilustração de `Assets/Interface/Menu`, executa `Tools/import_menu.py` no Python do Unreal. `Tools/shadyport_sfx.py` gera os WAV originais em `Assets` e, quando executado no Unreal, também os importa e configura a repetição do ambiente. A fonte do título e a licença estão em `Content/Slate/Fonts`.

## Vestuário

Escolhe **Vestuário** no menu principal ou abre o editor diretamente com `Tools/Shadyport.ps1 Live -Wardrobe`. O Ladrão 1024 é a única personagem. Arrasta para rodar e usa a roda para aproximar.

- **Rosto** oferece oito formatos, incluindo o original, e permite mudar pele, olhos e sobrancelhas. O separador **Cabelo** tem quatro variações de penteado e 30 amostras de cor. Os adereços ficam temporariamente ocultos durante a edição.
- **Vestuário** permite combinar cores do blusão, lenço e calças, luvas e calçado. **Acessórios** inclui peças de cabeça, extras e mochilas. Os óculos originais fazem parte do rosto. Na coleção Cais, a roupa segue o esqueleto e podes retirar todos os extras e mochilas. A Baía usa os mesmos cinco modelos de mochila e mantém a capacidade determinada pelo inventário.
- **Tab** alterna entre roupa e rosto. **C** abre os conjuntos e **Z** desfaz a última alteração.
- **Guardar e usar** ou **Enter** guarda o visual para o modo solo. **Voltar** ou **Esc** descarta as alterações. Ambos regressam diretamente ao menu principal.

Na garagem da base, o Bica é o carro inicial. Também podes escolher a Cais, a Trovão, o Vértice e a Regente para conduzir na Baía.

O mapa de arranque é agora `Menu`. Os perfis continuam em `Saved/Mostruario.ini` para preservar as escolhas anteriores.

Os [modelos editáveis](Assets/README.md) incluem ficheiros GLB e um projeto Blender com três cenas.

## 0.4 · Impacto

Na garagem, cada acerto apaga uma das três luzes da placa. Ao terceiro, o marcador fica dourado e a placa roda sobre a base. O servidor volta a aceitar acertos após 1,6 segundos. Experimenta os painéis laterais para comparar as faíscas do metal, os fragmentos de vidro, as lascas de madeira e os pedaços de betão.

O movimento dos braços acompanha as mudanças de direção, a aterragem, a recarga e a troca entre os modelos do Estaleiro. O eco curto da garagem desvanece-se junto à saída.

![Planta da Baía da Maré](Docs/Baia.svg)

## Desenvolvimento

### Primeira cópia do repositório

Instala Git LFS antes de clonar. O arquivo [FUGA-Personagem-2026-12-12.zip](Docs/Historico/FUGA-Personagem-2026-12-12.zip) usa LFS. Se já tens uma cópia com o ponteiro em vez do ZIP, executa `git lfs install --local` e `git lfs pull` na raiz depois de configurares a origem. Confirma os objetos com `git lfs fsck`.

Os atalhos do Windows, as configurações locais do Codex, as capturas, as caches e os executáveis gerados ficam fora do Git. As ligações a esses recursos nos registos de ensaios remetem para o PC de desenvolvimento. O jogo compila a partir de `Shadyport.uproject`. Para criar e testar o pacote local, usa o PowerShell com o ambiente C++ do Visual Studio.

```powershell
.\Tools\Shadyport.ps1 Check
.\Tools\Shadyport.ps1 Package
.\Tools\Shadyport.ps1 Test -Suite All
```

O projeto Windows desativa o plugin Android File Server, que grava um token local no ficheiro de configuração do motor. Mantém as credenciais de cada instalação fora dos ficheiros versionados.

### Testes adicionais no pacote

Para validar a cidade e o Pátio da Foz, executa estes comandos a partir da raiz com um pacote atualizado. Para usar o módulo do Live, substitui `--executable $jogo` por `--development` nos ensaios da cidade e do Pátio.

```powershell
$jogo = '.\Builds\Shadyport\Windows\Shadyport\Binaries\Win64\Shadyport.exe'
python -B Tests/baia_aberta.py --executable $jogo --port 19948
python -B Tests/economia.py --executable $jogo --port 19951
python -B Tests/patio_foz.py --executable $jogo
python -B Tests/bruma_pings.py --executable $jogo
```

### Ferramentas de desenvolvimento

Usa a raiz de Shadyport para todas as alterações. Para iterar, compila apenas o editor e testa a partir das fontes. Empacota quando as frentes estiverem reunidas ou quando for preciso distribuir uma versão comum. Um teste isolado pode arrancar com parâmetros diferentes sem criar outra pasta de jogo.

Para desenvolver, usa Unreal Engine 5.9.0, Visual Studio Build Tools 2022 com MSVC 14.44 x64, Windows SDK 10.0.26100.0 e .NET Framework SDK 4.8. A instalação desta máquina está em `E:\EpicGames\UE_5.9`. O mapa, os materiais e os sons já estão em Content. O gerador usa o Python do editor. Os testes externos usam Python 3 e um compilador C++.

| Comando de Tools/Shadyport.ps1 | Finalidade |
|---|---|
| Check | Verificar ferramentas, mapa e existência do pacote comum |
| Build | Compilar ShadyportEditor Win64 Development |
| Editor | Abrir o editor |
| Live -Menu | Abrir o menu do jogo em desenvolvimento |
| Live -Base | Abrir a base privada |
| Live | Abrir o menu de desenvolvimento |
| Map | Regenerar a Baía e importar os recursos gerados pelo projeto |
| Play -FromSource | Compilar o editor e abrir a versão das fontes. A mesma opção funciona com Solo, Pair, Host e Join |
| Package | Compilar o jogo e empacotar a Baía, o Menu e o Pátio em Builds/Shadyport/Windows |
| Test -Suite Rules | Testar as regras C++ e os dados sem abrir o Unreal |
| Test -Suite All | Validar a versão comum completa, incluindo as regressões técnicas |

Sem `-FromSource`, os comandos de jogo usam exclusivamente a versão empacotada. O lançador portátil na pasta Windows aceita os mesmos modos de jogo. Se o motor estiver fora do registo da Epic, usa `-EngineRoot 'E:\EpicGames\UE_5.9'`. Fecha a versão comum antes de voltar a empacotar e evita abrir o projeto em simultâneo durante a regeneração do mapa.

Em caso de erro no editor, consulta `Saved/Logs/Shadyport.log`. A fase atual é de treino e validação em rede local. Mantém o servidor numa rede de confiança.

Os provadores web são opcionais. Para repor as dependências do Bruma, executa `npm install --prefix .artifacts/bruma-provador @resvg/resvg-js@2.6.2 esbuild@0.25.12 playwright-core@1.56.1 three@0.180.0`. O gerador histórico do Atelier usa uma pasta npm com Three.js e esbuild e requer os recursos locais de `../.runtime/previews/fuga-identidade-02` e `fuga-barro-mate`.

## Controlos

Cada ação admite dois atalhos independentes. Seleciona **+** para adicionar o segundo e **×** para remover apenas a atribuição escolhida. Se o atalho já estiver em uso, confirma a troca ou transferência com **Enter**, ou cancela com **Esc**.

Todas as teclas da partida estão em **Definições → Teclas** e podem ser trocadas, incluindo os botões laterais e a roda do rato. A tabela mostra as predefinições. Dentro dos menus, as setas, Enter, Esc e o rato servem só para navegar e não impedem nenhuma escolha.

| Comando | Ação neste protótipo |
|---|---|
| WASD, rato | Movimento e vista |
| Shift, Ctrl, Espaço | Correr, agachar e saltar |
| Botões esquerdo e direito | Disparar e aproximar a vista |
| E | Interagir com cofre, mala ou bagageira |
| G, V | Largar ou lançar a mala |
| F, X | Entrar ou sair do carro e alternar a tampa da bagageira |
| W/S, A/D, Espaço no carro | Acelerar ou recuar e virar. Com velocidade, Espaço em curva inicia a derrapagem. Em linha reta trava. |
| Esc na partida | Abrir definições e consultar as Teclas. A partida continua. |
| M | Manter para ver a carta da Baía na versão de desenvolvimento |
| Tab | Consultar o painel do Pátio |
| F2/F3, F4 a pé | Ajustar sensibilidade, alternar campo de visão |
| R, Q | Recarregar e alternar entre o modelo principal e a Brasa |
| Ctrl durante o sprint | Deslizar para a frente ou de lado, conforme a trajetória. **Agachar** e **Deslizar** podem ter teclas diferentes. |
| T | Voltar à garagem e repor as cargas |
| B e H | Alternar som de confirmação e guia no ecrã |

Abre **Definições → Vídeo** no menu ou durante a partida. Clica nos grupos ou usa **PgUp / PgDn**. As alterações ficam guardadas no perfil local.

- **Ecrã** permite escolher a resolução, a janela em ecrã inteiro, a sincronização vertical, o limite de FPS e a escala 3D. Em janela, a resolução define o tamanho da janela. Em ecrã inteiro, o HUD mantém a resolução do monitor. Para a imagem mais nítida, escolhe a resolução nativa e 100% de escala 3D.
- **Qualidade** inclui quatro predefinições e ajustes individuais de texturas, sombras, distância de visão, reflexos, iluminação e materiais, efeitos e vegetação.
- **Imagem** permite escolher entre FXAA, TAA, TSR ou anti-aliasing desligado. Podes ajustar a qualidade do filtro, a filtragem anisotrópica, a nitidez, o pós-processamento, o desfoque de movimento, o brilho difuso e a profundidade de campo.
- **HUD e câmara** permite ajustar o HUD da partida entre 80% e 110%, o campo de visão, a perspetiva e o ombro. A mira tem um separador próprio.

O volume, a sensibilidade do rato e o campo de visão ajustam-se numa barra deslizante. Clica ou arrasta com o rato para um ajuste fino, ou usa as setas ← → para passos maiores. O valor aplica-se durante o arrasto e fica guardado quando largas.

A locomoção baixa é jogável na Baía e pode ser reatribuída em **Definições → Teclas**. [Ficha de seleção e ensaio](Docs/Locomocao.md)

Cada placa cai ao terceiro acerto e regressa após 1,6 s. Derruba a próxima em menos de três segundos para aumentar o multiplicador. O contador é individual e dura até saíres da partida. Na Baía, as teclas 1–7 escolhem o modelo e J muda o pendente. As seis opções principais partilham as 24 cargas. A Brasa mantém a sua reserva de 10. A troca conserva a contagem de cada reserva. A recarga começa automaticamente se mantiveres o botão premido quando esgotas as cargas. Experimenta os painéis laterais para comparar os sons de vidro, madeira, metal e betão.

O servidor valida acertos, danos, trocas, recargas, lugares, posse e entrega. Após quatro segundos sem sofrer dano começas a recuperar vida. Uma eliminação larga a mala e inicia uma espera de oito segundos. Ao regressar tens 2,5 s de proteção ou até voltares a disparar.

Com **F** podes sair mesmo em andamento, desde que haja espaço livre. Se não ficar ninguém ao volante, o carro segue por inércia até abrandar ou colidir. A condução é arcade, com câmara exterior, colisões, três lugares por veículo e animação das rodas. Os ocupantes não disparam e estão protegidos enquanto viajam. A IA joga a pé e usa percursos próprios do mapa. A tampa e as cores dos veículos ainda são provisórias. Esta versão destina-se a testes no PC de desenvolvimento e em rede local. Não inclui matchmaking, migração de anfitrião ou serviço público de partidas.

## Recursos do jogo

O Maré GT usa a carroçaria SportsCar da Epic, com os acabamentos da versão Impacto. O sistema de condução, o passe, a simulação de posse e a IA foram escritos para Shadyport. Tools/drive_audio.py gera o motor, o alarme, a confirmação da bagageira e a buzina.

As malhas, materiais, texturas e animações em Content/Characters vêm dos recursos de desenvolvimento de primeira pessoa incluídos no Unreal Engine 5.9, em Templates/TemplateResources. O efeito de impacto deriva de DirectionalBurst, incluído no Niagara. Estes recursos da Epic destinam-se ao projeto Unreal e devem manter-se sujeitos à licença aplicável. O código de movimento, a garagem, o circuito, os sons de Tools/sounds.py e o grafo de áudio de Tools/effects.py fazem parte do Shadyport.

## Validação

Na raiz, `.\Tools\Shadyport.ps1 Test` executa a verificação curta. Escolhe um conjunto com `-Suite`. As provas no motor usam o executável interno do mesmo pacote Windows e registam o respetivo SHA-256. A validação falha se o binário mudar durante a execução.

| Conjunto | Cobertura |
|---|---|
| Rules | Regras em C++, geometria, trajetos e sons gerados |
| Smoke | Rules, menu e Vestuário, passe e Varanda com dois processos |
| Game | Menu e Vestuário, passe, definições, derrapagem, saída em movimento, vista renderizada, varanda a 30/60/120, alvo e recarga (Range), entrada a solo no Pátio |
| Network | Varanda com e sem atraso, saída em movimento, Duel e sessões do Pátio com vários clientes |
| All | Rules, Game e Network, sem duplicar os testes comuns |

O menu e o Vestuário continuam em Gallery. Todos os cenários jogáveis de All arrancam no Pátio da Foz. Range verifica a pontaria, a reposição do alvo, a recarga, a troca de equipamento e o deslize. Pass e Varanda exercitam a mala, a trajetória, a receção e os carros.

Em `teams.py --solo` verificam-se a entrada e os manequins da Zona de Testes. Em rede, o anfitrião e os clientes comparam identidades, posições, relógios e estado replicado. O ensaio cobre a saída do condutor, a reconexão, a entrada tardia com mala em posse, a queda única da mala, duas tentativas simultâneas pela última vaga, uma recusa adicional, o reaparecimento e o regresso ao menu após perder o anfitrião. O limite de três participantes aplica-se apenas a esse processo anfitrião.

A porta de ensaio predefinida é 17847. Usa `-Port` se estiver ocupada. Os ensaios automáticos correm no mesmo computador, com áudio desligado. As provas de rede usam processos reais, com rotinas de teste para preparar estados específicos. Para investigar um caso, podes selecionar um cenário da mesma versão.

```powershell
$app=(Resolve-Path .\Builds\Shadyport\Windows\Shadyport\Binaries\Win64\Shadyport.exe).Path
.\Tests\Gallery.ps1 -Executable $app
.\Tests\Walkthrough.ps1 -Executable $app -Pair -Scenario Varanda -LagMs 40 -Port 17847
python -B Tests/teams.py --executable $app --port 17931
```

Para validar com som, acrescenta `-WithAudio` a Gallery.ps1 ou Walkthrough.ps1. Para guardar imagens, cria uma subpasta em `output/` na raiz do Shadyport e passa o caminho em `-CaptureDirectory` e, no Walkthrough, ativa também `-Render`. O teste de sessões do Pátio aceita `--pictures` seguido do caminho de uma subpasta em `output/`.

As secções seguintes são registos históricos.

### Expansão · validação de 12 de dezembro de 2026

| Verificação | Esperado | Observado | Estado |
|---|---|---|---|
| Arranque Win64 | Abrir no Mostruário com o catálogo real | ShadyportGalleryMode, 22 modelos e 120 recursos técnicos, incluindo 11 animações | Confirmado |
| Inspeção no editor e no pacote | Navegar pelos sete veículos e pelos cinco adereços sem perder o foco | O teste chegou ao passo 50. A pesquisa encontrou as 144 entradas de ensaio, incluindo as duas da variante temporária | Confirmado |
| Materiais da garagem | Mostrar vidros e jantes com os acabamentos corretos | A revisão visual levou à correção da ordem dos materiais. O primeiro pacote registou dados UV em falta. A nova verificação percorreu todos os materiais dos sete modelos sem erros | Confirmado |
| Guarda-roupa | Conservar as escolhas após guardar e descartar alterações canceladas | Manny manteve Oficina e Quinn guardou Maré Alta em perfis independentes no mesmo ficheiro de ensaio | Confirmado |
| Material do cenário da Baía | Apresentar os elementos repetidos com o material previsto | O Unreal avisou que M_light pode usar o material predefinido por faltar a opção InstancedStaticMeshes. Rever o material partilhado ao integrar a Baía | Pendente |
| Modelos externos | Importar 15 GLB e reabrir o projeto no Blender | As três câmaras enquadraram toda a geometria dos modelos no Blender 4.5.15 | Confirmado |
| Experiência humana | Avaliar a navegação, o áudio e o encaixe em movimento | Testes automáticos sem som e revisão de capturas. Sem sessão humana nem revisão de todas as combinações em todas as poses | Por verificar |

Na próxima sessão de jogo, observar se as pessoas encontram o guarda-roupa e conseguem guardar e recuperar o visual sem ajuda.

### Mostruário original · validação de 12 de dezembro de 2026

| Verificação | Esperado | Observado | Estado |
|---|---|---|---|
| Compilação | Editor e jogo Win64, com os dois mapas | ShadyportEditor e Shadyport compilaram. O empacotamento terminou com sucesso | Confirmado |
| Arranque do pacote sem variante de teste | Modo local e catálogo do projeto | ShadyportGalleryMode, 10 modelos e 115 recursos, incluindo 11 animações | Confirmado |
| Pesquisa no motor e no pacote | Cada nome devolve a respetiva entrada. Uma personagem adicional entra no grupo 3 | As 127 entradas de ensaio foram encontradas. Visitante usa o registo de Manny em memória. A pesquisa por mare gt devolveu os dois carros | Confirmado |
| Inspeção e comparação | Manter a escala e a posição no regresso | Dois Maré GT à escala original, abertura das tampas, zoom e reposição. O regresso preservou a posição e a orientação | Confirmado |
| Movimento e clarões | Reproduzir a pedido | A personagem animou, a placa inclinou e o efeito foi criado. | Confirmado |
| Duas visitas | Voltar ao menu | Os cinco grupos responderam. As duas visitas terminaram no menu sem personagens jogáveis ou bots | Confirmado |
| Audição e experiência humana | Avaliar volume, conforto e navegação sem instruções | Testes automáticos com som desligado e revisão de imagens a 1152 × 720. Sem sessão humana | Não verificado |

A próxima decisão é manter ou ajustar a distância entre expositores. Observar se alguém consegue selecionar e comparar os dois carros a partir da vista geral sem ajuda.

## Origem dos recursos

A geometria da Baía, as cores, a planta e os sons sintetizados foram criados para o projeto. O gerador usa o cubo básico do Unreal e os materiais de Tools/build_baia.py. O Mostruário segue a especificação [Shadyport v5](../.outputs/FUGA-prompt.md).
