# A Cave

## A primeira volta

Na base vazia, procura o alçapão 3,5 m para o lado do eixo X negativo a partir do centro do terreno. Ao fundo das escadas tens os vasos ao centro, as duas bancadas nos lados opostos e a prateleira e o cacifo na parede do fundo.

Na base privada, usa **Interagir** (por defeito **E**) no alçapão. Começas com quatro vasos e uma única muda de oferta por perfil. Usa a mesma tecla num vaso vazio para plantar. Volta ao fim de uma hora e colhe antes do automatismo para obteres dez folhas. Na bancada, mantém Interagir durante três segundos para terminar o saco em curso. Recolhe-o na prateleira para o guardar no depósito da base.

O tempo continua a contar na Bahia e com o jogo fechado. Ao regressar, consulta o resumo e liberta espaço onde a produção tenha parado. Uma planta pronta espera 15 minutos e depois dá seis folhas automaticamente. Se não couberem todas, fica à espera. Ao fim de 24 colheitas, limpa a planta seca e coloca outra muda. As folhas ficam na Cave. A bancada usa cinco unidades de jogo por saco em cinco minutos. O armazém guarda 120 folhas. A prateleira para a produção aos 40 sacos.

## Equilíbrio

A opção 1 é a disposição predefinida. Esta etapa inclui o interior da Cave. A recolha na Bahia, o transporte para a cidade e a montagem de acessórios em armas ficam para a integração seguinte.

## Quadro elétrico

| Melhoria | Créditos | Efeito |
| --- | ---: | --- |
| Mesa de vasos | 5 000 por nível | Mais quatro por nível, até doze |
| Holofotes fortes | 7 500 | Crescimento em 48 minutos |
| Ventilação | 5 000 | Mais uma folha por colheita automática |
| Rega | 10 000 | Mais duas folhas por colheita automática |
| Segunda bancada | 12 000 | Um saco em 150 segundos |
| Prateleira grande | 8 000 | Capacidade para 80 sacos |

## Manutenção

Ajusta os valores iniciais em [Balance e Rules](../Source/Shadyport/Gameplay/Farm/ShadyportFarmRules.h). Os tempos estão em segundos. Crops contém o tipo de planta e o rendimento. UpgradeCost e UpgradeLevels seguem a ordem da tabela. A função Advance usa acontecimentos e segundos UTC. Recuar o relógio conserva o tempo em falta. Adiantá-lo pode favorecer o jogador enquanto o perfil for local.

A plantação usa Saved/SaveGames/Farm-v1.json e uma cópia anterior. Os créditos ficam no perfil. Perante um aviso de gravação, conserva ambos os ficheiros, fecha a janela concorrente e verifica o saldo antes de repetir uma compra. Um recibo repetido não deve voltar a somar a carga. Os ensaios usam perfis isolados com -ShadyportBayProbe. O avanço de uma ou dez horas pelo menu K é só para desenvolvimento.
