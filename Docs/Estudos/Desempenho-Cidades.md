# Desempenho das cidades · 20 de dezembro de 2026

Estudo interrompido a pedido do utilizador, para retomar mais tarde. Nenhuma correção foi aplicada.

## Requisito

O jogo tem de ser muito leve, com gráficos simples mesmo com tudo no máximo. Meta proposta e ainda por confirmar: 60 fps a 1080p numa GTX 1050 Ti.

## Medições

Versão Development pelo editor, 1080p, qualidade máxima, sem limite de fps, um jogador, RTX 3060 Ti e Ryzen 7 7800X3D. Passo fixo de 60 Hz, com o custo de cada fotograma em tempo real. Sem tiroteio, polícia ou outros jogadores.

| Percurso de carro | Mediana | p95 | Abaixo de 60 fps |
|---|---|---|---|
| Porto/Gaia, ponte | 9,7 ms | 12,2 ms | 0,3% |
| Porto/Gaia, ilha | 8,0 ms | 10,3 ms | 0,1% |
| Marina, alameda | 12,7 ms | 16,8 ms | 5,6% |
| Marina, volta da ilha | 8,7 ms | 13,2 ms | 1,0% |

O limite é a gráfica. O processador do jogo gasta cerca de 3 ms. A pior vista é a entrada poente da Marina, perto de (-398, 1025).

## Suspeitos, por provar

- TSR: cerca de 3,5 ms. Na qualidade máxima o histórico corre a 200%, ou seja, reconstrói 1080p em 4K.
- Sombras do sol: até 4,5 ms na pior vista. A distância está em 1600 m.
- Árvores do Herbário: 45 684 triângulos cada, 664 no Porto/Gaia e 986 na Marina, mais de 97% dos triângulos dos mapas. `r.ForceLOD` não mudou os tempos, mas o cenário usa HISM, por isso falta repetir com `foliage.ForceLOD` ou escondendo-as.

## Retomar

Comparar num só arranque, parado na pior vista, TAA, FXAA, TSR a 100%, sombras a 800, 400 e 240 m e árvores leves ou escondidas. Medir sem outros Unreal abertos. Aplicar primeiro o que sair igual nas imagens.
