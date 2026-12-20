# Reflex 02 na Breaker

**Arquivado a 20 de dezembro de 2026.** O jogador escolheu a segunda das cinco óticas para experimentar no Unreal e decidiu manter a câmara sobre o ombro. A Reflex fica como referência para um eventual regresso da primeira pessoa. O jogo deixou de ter este modo e o atalho F10 do estudo.

## Comparação no Pátio da Foz

| Câmara habitual | Reflex à direita | Reflex à esquerda |
| --- | --- | --- |
| [![Ombro](Shoulder.png)](Shoulder.png) | [![Direita](ReflexRight.png)](ReflexRight.png) | [![Esquerda](ReflexLeft.png)](ReflexLeft.png) |

O objetivo era experimentar a passagem da terceira pessoa para uma mira aberta 1× sem expor as pegas e as mãos de perto. No protótipo, F10 alternava as vistas. O botão direito mantinha o comportamento de mira do jogador. A entrada durava 280 ms e a saída 210 ms, com inversão a meio do movimento.

A janela transparente e a parte traseira da Breaker formavam uma composição 2D sobre o cenário em tempo real. O corpo local desaparecia aos 48% do percurso e o ponto vermelho surgia depois dos 80%. A câmara mantinha a origem da vista sobre o ombro, o FOV de 94° a 85° e a linha de tiro original. A lente não ampliava o cenário.

O teste em Development verificou a entrada, a saída e a manutenção da mira nos dois ombros. Ficou por resolver a continuidade visual da passagem do corpo para a composição. Uma futura experiência deve verificar o movimento, o recuo, as paredes e as pegas com a arma em 3D.

## Material para retomar

O [arquivo técnico](Prototipo.zip) contém a textura transparente, o módulo experimental e um patch com as alterações de integração e do teste de ombro com a opção `-Reflex02Test`. O patch refere-se à árvore de trabalho da experiência. Revê os pontos de integração antes de o reutilizar. Não há dependências deste arquivo durante a partida.
