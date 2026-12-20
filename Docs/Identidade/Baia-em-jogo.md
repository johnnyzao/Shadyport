# A Baía em jogo · estudo 02

Registo histórico. O mapa Baia, o gerador e o ensaio Art foram retirados a 20 de dezembro de 2026. As cidades atuais estão em [Dois mapas de cidade](../BaiaAberta.md#dois-mapas-de-cidade). A direção visual continua a servir de referência.

> **Retirado a 17 de dezembro de 2026.** O jogador abandonou o C2 · Barro mate como direção do jogo. Este guia fica só como registo histórico. Não o uses como referência em trabalho novo. A nova direção ainda está por aprovar e começa pelos ícones de inventário ([Ícones](Icones.md)).

O mundo, as personagens e os veículos seguem **C2 · Barro mate**. Para o HUD, a referência aprovada é [**05 · Bruma**](HUD.md). A interface deixa a cena em primeiro plano, com tipografia discreta e sinais ligados ao que acontece no ecrã.

[Comparação interativa](../../../.runtime/previews/fuga-identidade-02/index.html) · [Estudo de origem](Estudos.md)

**Aprovado em 12 de dezembro de 2026 — C2 · Barro mate.** A referência é a aparência do jogo em movimento. Estas ilustrações são conceitos. O desempenho e a legibilidade no Unreal ainda têm de ser medidos.

O [guia de câmara](Camera.md) define as duas perspetivas a pé, a transição ao apontar ou disparar e a vista exclusivamente exterior nos veículos. A troca de perspetiva ainda está por implementar.

## Três acabamentos para a mesma rua

| Estudo | O que muda à distância de jogo | O que observar |
| --- | --- | --- |
| [C1 · Facetado](../../../.runtime/previews/fuga-identidade-02/1.png) | Planos largos em cabelo, telhados e carroçaria. As casas distantes resumem-se a dois ou três volumes. | A personagem pode parecer rígida ao correr. Verificar as mãos perto da câmara. |
| [C2 · Barro mate](../../../.runtime/previews/fuga-identidade-02/2.png) | Arestas redondas na mala, nas mãos e no automóvel. Motivos de azulejo pontuais, paredes claras e sombras suaves. | A bagageira escura tem de se distinguir do tejadilho e da rua. |
| [C3 · Tinta e sombra](../../../.runtime/previews/fuga-identidade-02/3.png) | Dois tons de luz, linhas escuras nas silhuetas próximas e mais contraste no chão. | Observar o ruído das linhas finas em movimento e o custo de produzir os contornos. |

## Barro mate

Experimentar as curvas suaves da C2 nas peças próximas e simplificar o fundo. A mão, a mala e a abertura da bagageira justificam mais detalhe do que uma varanda no outro lado da baía. Manter a escala das colisões e as proporções da rua. Usar azul e branco nas fachadas, menta e coral nas personagens e reservar o amarelo vivo para a mala.

O [passe](../../../.runtime/previews/fuga-identidade-02/4.png) e a [condução](../../../.runtime/previews/fuga-identidade-02/5.png) exploram C2. Os enquadramentos mostram o lançamento e a curva do cais. No jogo, a receção depende da trajetória real, a entrega continua a ser a pé e a rampa tem a largura definida pelo mapa. As imagens não prescrevem novas regras.

## Aplicação no Unreal

Vê as [capturas em jogo](../../../.runtime/previews/fuga-barro-mate/index.html). As personagens usam os esqueletos e as animações existentes. As roupas e as caras assentam sobre os ossos. O Maré GT conserva as posições das rodas e da tampa. O mapa mantém 279 volumes sólidos e agrupa o cenário decorativo em componentes de instâncias hierárquicas, com limites de visibilidade por distância.

Para editar a geometria, usa Blender em segundo plano com `Tools/barro_meshes.py` e `Tools/mare.py`. Os FBX estão em `Assets/Ambientes/Foz/Modelos/Barro` e `Assets/Veiculos/Modelos/Mare`. Executa `Tools/import_barro.py` e depois `Tools/import_mare.py` pelo Python do Unreal. O primeiro fornece o material M_Clay. Altera os módulos da rua em [barro.py](../../Tools/barro.py) e a geometria de colisão em [baia.py](../../Tools/baia.py). Compila o editor e regenera o mapa por `Tools/Shadyport.ps1 Map`. O argumento `-SceneryOnly` de build_baia.py permite omitir as importações de áudio durante iterações visuais.

Para validar, executa `Tests/Walkthrough.ps1 -Scenario Art -Render -CaptureDirectory $pasta` com uma pasta temporária existente. A câmara de teste segue um corredor de cada equipa e visita seis locais. A opção `-Executable` seleciona o executável interno do pacote. A opção Varanda usa a câmara normal do jogador.

## Como verificar o peso no motor

1. Repetir o trajeto Câmbio → Varanda → Mercado → cais na mesma máquina e resolução. Usar a câmara atual, com campo de visão inicial de 94° a pé e a câmara de seguimento de [ShadyportCar.cpp](../../Source/Shadyport/Gameplay/Veiculos/ShadyportCar.cpp) no carro. Comparar imagens com o mesmo enquadramento.
2. No [gerador da Baía](../../Tools/baia.py), 1 538 dos 1 817 volumes são decorativos e sem colisão. Confirmar a preservação das etiquetas de superfície, dos volumes sólidos e dos pontos de jogo. Verificar os limites de visibilidade das instâncias e a leitura das linhas claras da avenida.
3. Medir tempo de CPU e GPU, p95 e p99 dos fotogramas e chamadas de desenho em percursos alternados a 1080p. Evitar recolher tempos com outras instâncias a usar a gráfica. A medição atual da garagem não representa o trajeto exterior.
4. Confirmar se uma pessoa consegue distinguir as equipas, localizar a mala e prever a receção durante a corrida. Repetir em escala de cinzentos e com som desligado. Comparar o percurso com os testes de posse e de rede do mesmo projeto.
