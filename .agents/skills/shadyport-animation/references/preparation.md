# Ficha de preparação

Regista só o aplicável. Obtém durações e eventos da lógica da ação. Se faltar uma decisão que altere o resultado, explicita-a antes de a fixar.

- **Ação e conclusão** — o que o jogador faz, o que o observador deve perceber e em que instante o jogo aplica o efeito.
- **Condições** — pose inicial e final, apoios, direção, velocidade, mãos livres ou ocupadas, equipamento visível e estados compatíveis.
- **Geometria** — corpo visível, rig condutor, escala, eixos, pivôs, espessura das superfícies e curso das peças móveis. Confirma que a captura mostra os modelos previstos.
- **Tempo** — fonte do relógio, duração, eventos replicados, janelas de interrupção e retoma. Distingue o momento do efeito da recuperação visual.
- **Invariantes** — que ossos, comportamento físico, estados, sons sincronizados e controlos devem permanecer intactos.

Descreve cada fase com uma linha. Inclui entradas e saídas antecipadas quando existirem.

| Intervalo | Movimento e apoio | Alvo e responsável | Evento ou mudança de posse | Como detetar falha |
|---|---|---|---|---|
| Início e fim no relógio da ação | O que se move e o que fica fixo | Superfície, espaço de coordenadas e membro condutor | Estado antes e depois | Medida ou observação reproduzível |

Para ações cíclicas, verifica também a passagem do último fotograma ao primeiro. Para uma ação inédita sem versão anterior, mede a execução contra os eventos e contactos definidos e testa regressões nos estados adjacentes.
