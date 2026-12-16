# Shadyport Live · Estudo no Unreal

## Ver alterações

- O fluxo habitual usa a janela de jogo do Unreal com Live Coding. [Campo de treino](../Organizacao-FUGA.md#atalhos-técnicos) equivale a `Tools/Shadyport.ps1 Live -Range` e abre o mapa Treino diretamente. A Doca 07 e o Mostruário usam a paleta normal do jogo.

- [Shadyport Mostruário](../Organizacao-FUGA.md#atalhos-técnicos) equivale a `Tools/Shadyport.ps1 Live -Inventory`. Abre o inventário no UnrealEditor em modo de jogo, com Live Coding e o aspeto normal do projeto. Esc leva ao pavilhão. Outro Esc abre o menu, onde podes personalizar a personagem e jogar. Os ajustes experimentais do atelier ficam restritos ao treino e ao editor completo.
- O executável em `Builds/Shadyport/Windows` corresponde à última entrega instalada. A revisão habitual usa as fontes e o conteúdo do projeto, sem novo empacotamento.

**Play Shadyport** abre o menu com `Tools/Shadyport.ps1 Live -Menu`. A entrada técnica **Shadyport Live** abre diretamente a Base. Para criar os atalhos opcionais em `Tools/Atalhos/`, executa `Tools/Atalhos.ps1 -Tecnicos`.

O treino com o perfil do atelier usa `Tools/Shadyport.ps1 Live -Training`. Para abrir a interface completa do editor, usa `Tools/Shadyport.ps1 Live`. A janela de jogo corre a 1280 × 800 com limite de 60 FPS. As alterações estruturais de C++ podem exigir uma nova compilação.

O atelier lê [Assets/Personagens/Atelier.ini](../../Assets/Personagens/Atelier.ini) no editor com `-ShadyportAtelier`. Quando o ficheiro muda, o motor volta a aplicar as peças sobre os esqueletos e os parâmetros da câmara. A verificação ocorre a cada 0,55 s. Para comparar, guarda `Active=False` e depois `Active=True`. Só as alterações ao perfil são automáticas. As alterações a C++ ainda requerem compilação. O [Live Coding](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-live-coding-to-recompile-unreal-engine-applications-at-runtime) permite aplicar muitas delas com Ctrl + Alt + F11. Alterações estruturais podem exigir reiniciar o editor. Fecha as sessões com Live Coding antes de uma compilação externa normal.

| Campo | Função |
| --- | --- |
| HeadScale | Escala visual da cabeça, de 0,77 a 1,08 |
| Poente e Nascente | Cor nas mangas, peito e costas em RGB hexadecimal |
| Jacket e Denim | Cor principal do casaco e das calças em RGB hexadecimal |
| Saturation, Contrast e Gain | Saturação, contraste e ganho global da câmara |

Ajustar a aparência não muda as colisões, a vida nem a simulação de rede. As poses continuam a vir das animações do jogo. As duas silhuetas são estudos de equipa. Ainda falta validar a direção antes de fechar os rostos de Rybo e Maya. O [comparador](../../../.runtime/previews/fuga-unreal/index.html) mostra capturas diretas do motor. A pose de corrida pode variar entre capturas. Não é uma transmissão em direto.

## Reprodução e validação

Com o módulo de editor atualizado, executa `.\Tests\Walkthrough.ps1 -Scenario Art -Render -Atelier -CaptureDirectory $pasta` indicando uma pasta existente e isolada. A visita passou nas oito vistas. Na mesma execução apareceram três revisões no log do Unreal, com HeadScale 0,87 → 0,91 → 0,87. A sessão de treino interativa registou a inicialização do Live Coding, a abertura da Baía e a leitura do perfil.

O [GT confirmado](Ensaio/GT-Impacto.png) e o [GT na garagem](Ensaio/Garagem.png) utilizam a mesma família SportsCar. A iluminação e a posição da câmara são diferentes. As instruções ficam no [menu de definições](Ensaio/Definicoes.png) e na [lista de controlos](Ensaio/Controlos.png). A [derrapagem](Ensaio/Derrapagem.png) é uma captura de jogo.

## Estudos retirados da seleção

Não integrar a proposta do mostruário Three.js nem os sons de `Assets/Partilhados/Audio/Estudos`. A revisão visual passa pelo Unreal. As propostas áudio foram recusadas. As próximas audições deverão ocorrer na mistura da partida. O código de estudo em `Tools/Atelier` e os GLB em `Assets/Armas/Estudos/Modelos` e `Assets/Personagens/Estudos/Barro` permanecem separados do conteúdo do jogo.

Os WAV de estudo foram misturados com amostras CC0 [Impact Sounds](https://kenney.nl/assets/impact-sounds) e [Interface Sounds](https://kenney.nl/assets/interface-sounds) de Kenney. O ficheiro `Tools/Atelier/audio.py` identifica as amostras e o processamento. As referências de pesquisa foram [menus FPS](https://pt.pinterest.com/search/pins/?q=fps%20game%20main%20menu%20design&rs=typed) e [HUD FPS](https://pt.pinterest.com/search/pins/?q=fps%20game%20hud%20design&rs=typed).
