# Shadyport · Dano por distância e tempo de abate

Decisão de 19 de dezembro de 2026. Os valores do Shadyport abaixo regem os [perfis por zona](../DanoPorZona.md).

## Como interpretar o equilíbrio

O primeiro impacto ocorre aos 0 ms. Para dano inteiro D, os tiros necessários são o arredondamento por excesso de (100 + colete) / D. O TTK nominal é o número de intervalos entre esses tiros multiplicado pela cadência em ms. Com D igual a zero não há abate. A armadura absorve ponto por ponto. A simulação soma os contactos por alvo, limita o total de cada disparo e arredonda uma única vez. A perda efetiva nunca excede a vida e o colete que restam.

A referência de cerca de 450 ms no tronco corresponde a quatro tiros de rifle. Os limiares importantes para 100 de vida são 25, 20 e 17 de dano para quatro, cinco e seis tiros. A curva é contínua antes do arredondamento. O TTK muda por degraus quando se cruza um limiar. Com colete cheio há mais limiares.

## Curvas aprovadas

Cada par indica cabeça/parte de cima em pontos. A parte de cima junta tronco e braços, e as tabelas abaixo chamam-lhe tronco. Entre colunas interpola-se linearmente a partir do fim do patamar inicial. As pernas seguem a mesma proporção. Depois do último ponto conserva-se o dano final, dentro do alcance do traço.

| Modelo | Patamar inicial | 20 m | 35 m | 50 m | 75 m | 100 m | 150 m |
|---|---|---|---|---|---|---|---|
| Breaker · Vaga | 35/30 até 40 m | 35/30 | 35/30 | 32/26 | 29/23 | 26/21 | 23/18 |
| Dune · Duna | 35/28 até 45 m | 35/28 | 35/28 | 32/26 | 30/24 | 28/22 | 25/19 |
| Northwind · Norte | 24/17 até 15 m | 21/14 | 16/10 | 12/7 | 9/5 | 8/5 | 8/5 |
| Riptide · Corrente | 21/15 até 12 m | 18/12 | 13/8 | 10/6 | 8/4 | 7/4 | 7/4 |

A Breaker favorece o combate próximo. A Dune tem menor dispersão e aos 150 m precisa de quatro acertos na cabeça contra cinco da Breaker. A Northwind poupa munição e tem vantagem no tronco a 35 m. A Riptide recupera mais depressa de um erro e mata com cinco tiros na cabeça em 240 ms de perto. Aos 35 m ambas já perdem no tronco contra as rifles.

## Caçadeiras

Um bago central e seis num anel rotativo. A Brine usa 0,030 rad e a Basalt 0,023 rad. Os raios aproximados aos 10 m são 30 e 23 cm. A abertura menor da Basalt favorece a concentração à distância. O servidor limita o traço das duas a 20 m para jogadores e bots. O dano por bago desce linearmente até zero aos 20 m, incluindo nos membros. O arredondamento pode anular um impacto pouco antes do limite.

| Modelo | Cabeça/tronco por bago | Dano pleno | Teto por alvo | 7 bagos a 5 m | 7 bagos a 12 m |
|---|---|---|---|---|---|
| Brine · Salina | 17/16 | até 8 m | 110 | 110/110 | 79/75 |
| Basalt · Basalto | 16/15 | até 10 m | 105 | 105/105 | 90/84 |

Seis bagos no tronco dão 96 ou 90. Sete podem eliminar sem colete. A distância de dano pleno não garante sete contactos. A pose, o movimento, a posição da mira e a silhueta alteram o resultado. O colete cheio impede a eliminação num só disparo.

## Secundária e precisão

A Ember semiautomática dispara a cada 50 ms. Até aos 18 m causa 16 de dano na cabeça, 12 no tronco e 9 nas pernas. O dano diminui linearmente até aos 45 m, onde se mantém em 13,5/10/7,5 antes do arredondamento (14/10/8 por tiro). A Crag mantém 150/95 em todo o alcance. Uma bala na cabeça elimina sem colete. A recarga obrigatória entre tiros impede usar o intervalo de 820 ms como tempo real de um segundo impacto.

## Verificação

O código reside em ShadyportRules.h, ShadyportFpsRules.h e ResolveAttempt. Tests/DamageBalance.cpp e Shadyport.TestDamageZones no Pátio da Foz partilham a matriz ShadyportFalloffTest.h. Esta verifica cabeça e tronco às oito distâncias, abates com 0 e 100 de colete e monotonia nas três zonas até 200 m. O ensaio no Pátio inclui disparos do servidor. O cálculo ideal exclui falhas, recarga, latência e quantização por fotograma. O alcance normal é 200 m para jogadores e 45 m para bots.

## Tiros e TTK de referência no tronco

Brine e Basalt exigem uma nova pressão por disparo, tal como Ember e Crag. A Basalt fica a 930 ms e a Ember a 50 ms. Os quatro modelos automáticos repetem enquanto se mantém o botão premido. Cada célula indica tiros / ms. O asterisco assinala que o carregador inicial não chega e o tempo nominal subestima o tempo real. Um travessão significa que o disparo já não causa dano.

### 100 de vida

| Arma | Intervalo | 5 m | 12 m | 20 m | 35 m | 50 m | 75 m | 100 m | 150 m |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Breaker | 146 ms | 4 / 438 | 4 / 438 | 4 / 438 | 4 / 438 | 4 / 438 | 5 / 584 | 5 / 584 | 6 / 730 |
| Ember | 50 ms | 9 / 400 | 9 / 400 | 9 / 400 | 10 / 450 | 10 / 450 | 10 / 450 | 10 / 450 | 10 / 450 |
| Brine | 720 ms | 1 / 0 | 2 / 720 | — | — | — | — | — | — |
| Crag | 820 ms | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ | 2 / 820∗ |
| Dune | 150 ms | 4 / 450 | 4 / 450 | 4 / 450 | 4 / 450 | 4 / 450 | 5 / 600 | 5 / 600 | 6 / 750 |
| Northwind | 70 ms | 6 / 350 | 6 / 350 | 8 / 490 | 10 / 630 | 15 / 980 | 20 / 1330 | 20 / 1330 | 20 / 1330 |
| Basalt | 930 ms | 1 / 0 | 2 / 930 | — | — | — | — | — | — |
| Riptide | 60 ms | 7 / 360 | 7 / 360 | 9 / 480 | 13 / 720 | 17 / 960 | 25 / 1440∗ | 25 / 1440∗ | 25 / 1440∗ |

### 100 de vida e 100 de colete

| Arma | Intervalo | 5 m | 12 m | 20 m | 35 m | 50 m | 75 m | 100 m | 150 m |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Breaker | 146 ms | 7 / 876 | 7 / 876 | 7 / 876 | 7 / 876 | 8 / 1022 | 9 / 1168 | 10 / 1314 | 12 / 1606 |
| Ember | 50 ms | 17 / 800∗ | 17 / 800∗ | 17 / 800∗ | 19 / 900∗ | 20 / 950∗ | 20 / 950∗ | 20 / 950∗ | 20 / 950∗ |
| Brine | 720 ms | 2 / 720 | 3 / 1440 | — | — | — | — | — | — |
| Crag | 820 ms | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ | 3 / 1640∗ |
| Dune | 150 ms | 8 / 1050 | 8 / 1050 | 8 / 1050 | 8 / 1050 | 8 / 1050 | 9 / 1200 | 10 / 1350 | 11 / 1500 |
| Northwind | 70 ms | 12 / 770 | 12 / 770 | 15 / 980 | 20 / 1330 | 29 / 1960∗ | 40 / 2730∗ | 40 / 2730∗ | 40 / 2730∗ |
| Basalt | 930 ms | 2 / 930 | 3 / 1860 | — | — | — | — | — | — |
| Riptide | 60 ms | 14 / 780 | 14 / 780 | 17 / 960 | 25 / 1440∗ | 34 / 1980∗ | 50 / 2940∗ | 50 / 2940∗ | 50 / 2940∗ |

## Validação de 20 de dezembro de 2026

- Development, Unreal 5.9, Pátio da Foz em modo autónomo com NullRHI. A matriz de queda de dano passou e os 184 controlos de dano acertaram nos resultados esperados. Incluem seis disparos de servidor a 5, 12 e 21 m, com confirmação de consumo de munição. Os raios dos sete bagos foram verificados nas 16 rotações de cada arma.
- O ensaio global de zonas falhou na verificação de ombro. A mira via a cabeça do alvo distante, a linha a partir dos olhos cruzava outra personagem e o alvo distante ficou com 100 de vida em vez de 73. A verificação de vidros registou falhas de travessia nos modelos 6 (12/13), 7 (7/11) e 8 (13/14). Os critérios foram mantidos.
- O teste C++ independente passou 224 combinações de zona e proteção, os contactos agrupados e as curvas. Os tempos das tabelas são nominais. O ensaio não mede o tempo real de recarga, a latência de uma partida nem a taxa de acerto contra uma personagem em movimento.
