# Dano por modelo e zona

Os valores abaixo são decisões de equilíbrio do Shadyport para personagens com 100 pontos de vida. Jogadores e bots usam o mesmo perfil por modelo.

## Modelos em jogo

| Modelo | Perfil | Cabeça | Tronco | Braços | Pernas | Contactos por evento |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Vaga | Rifle convencional | 35 | 30 | 25 | 22 | 1 |
| Brasa | Pistola convencional | 27 | 20 | 17 | 15 | 1 |
| Salina | Shotgun convencional | 13 | 12 | 10 | 8 | até 7 |
| Falésia | Sniper convencional | 150 | 95 | 73 | 62 | 1 |
| Duna | Carabina de rajada | 35 | 28 | 24 | 21 | 1 por evento da série |
| Norte | SMG convencional | 22 | 15 | 13 | 11 | 1 |
| Basalto | Shotgun de tiro único | 10 | 9 | 8 | 7 | até 7 |

Cada trajetória que atinge uma personagem contribui com o valor da sua zona. O servidor soma por personagem e emite uma só confirmação. Sete contactos da Salina no tronco somam 84. Na Basalto, sete contactos somam 63 no tronco e chegam ao teto de 70 na cabeça. Basta um contacto na cabeça para a confirmação indicar cabeça. A perda comunicada nunca excede a vida restante.

O servidor preserva as restrições de equipa, proteção inicial e imunidade dos civis na cidade. Os efeitos de área, veículos e alvos de pontuação seguem regras próprias. Esta tabela exprime dano direto sem modificadores de distância ou equipamento de proteção.

## Equilíbrio por distância · 16 de dezembro de 2026

A Vaga mantém o dano até aos 100 m. A Norte tem vantagem de cadência nos primeiros 10 m. Os intervalos são 146 ms e 70 ms, respetivamente. Com 100 de vida, sem colete e só acertos no tronco, os tempos teóricos desde o primeiro acerto são 438 ms e 420 ms. A quantização por fotograma pode produzir empates.

| Metros | Vaga cabeça | Vaga tronco | Norte cabeça | Norte tronco |
| ---: | ---: | ---: | ---: | ---: |
| 0–10 | 35 | 30 | 22 | 15 |
| 20 | 35 | 30 | 20 | 14 |
| 35 | 35 | 30 | 17 | 12 |
| 50 | 35 | 30 | 14 | 10 |
| 75 | 35 | 30 | 11 | 8 |
| 100 | 35 | 30 | 9 | 6 |
| 150 | 32 | 27 | 8 | 5 |
| 200 | 30 | 25 | 8 | 5 |

### Tempos de referência no tronco

Com 100 de vida, sem colete, sem falhas e com o primeiro acerto no instante zero, o tempo teórico é o intervalo multiplicado pelo número de acertos menos um. A Norte faz cerca de 857 disparos por minuto e a Vaga cerca de 411.

| Distância | Vaga | Norte |
| --- | ---: | ---: |
| 0–10 m | 438 ms | 420 ms |
| 20 m | 438 ms | 490 ms |
| 35 m | 438 ms | 560 ms |
| 50 m | 438 ms | 630 ms |
| 100 m | 438 ms | 1120 ms |

A simulação de [DamageBalance.cpp](../Tests/DamageBalance.cpp) registou empate a 30 e 45 FPS ao perto. A Norte ganhou a 60, 90, 120, 144 e 240 FPS. Aos 20 m, a Vaga ganhou em todos os casos. Estes tempos não incluem latência de rede.

### Curvas e limites

A interpolação é linear entre pontos. Braços e pernas seguem a proporção do tronco. O servidor arredonda uma vez por evento e alvo.

A Duna mantém o dano até 100 m e conserva 83% aos 200 m. A Brasa e a Basalto mantêm o dano até 18 m e descem até 50% aos 45 m e 35% aos 40 m, respetivamente. A Salina desce de 100% aos 6 m para 20% aos 20 m. A Salina conserva o teto de 90 por evento e alvo. A Basalto tem teto de 70. As duas lançam sete bagos em cone, um ao centro e seis num anel de 0,065 rad, e a Basalto dá entre 60 e 70 à queima-roupa (17 de dezembro de 2026). A Falésia mantém o dano a todas as distâncias.

## Referências anteriores à V2 para futuros modelos

Os exemplos históricos abaixo precisam de revisão antes de serem usados.

Selecionar o perfil abaixo ou um dos já aplicados. Procurar uma variação de cerca de 10% dentro da subcategoria e registar exceções. As variantes visuais conservam o perfil. Estes exemplos não acrescentam equipamento ao catálogo.

| Família | Perfil adicional | Cabeça | Tronco | Braços | Pernas |
| --- | --- | ---: | ---: | ---: | ---: |
| Rifles | Ligeira | 84 | 28 | 22 | 20 |
| Rifles | Pesada · estilo AK | 100 | 34 | 27 | 24 |
| Pistolas | Compacta | 48 | 20 | 16 | 14 |
| Pistolas | Pesada | 85 | 35 | 28 | 25 |
| Pistolas | Revólver pesado | 100 | 45 | 36 | 32 |
| Pistolas | Especial · estilo Deagle | 100 | 48 | 38 | 34 |
| Precisão | DMR ligeira | 90 | 45 | 36 | 32 |
| Precisão | DMR pesada | 100 | 55 | 44 | 39 |
| Precisão | Sniper ligeira | 120 | 75 | 60 | 53 |
| Precisão | Sniper pesada | 180 | 100 | 80 | 70 |
| SMGs | Ultraligeira | 36 | 16 | 13 | 11 |
| SMGs | Ligeira | 40 | 18 | 14 | 13 |
| SMGs | Pesada | 50 | 23 | 18 | 16 |
| LMGs | Ligeira | 60 | 25 | 20 | 18 |
| LMGs | Convencional | 68 | 28 | 22 | 20 |
| LMGs | Pesada | 78 | 32 | 26 | 22 |
| Shotguns | Automática | 12 | 8 | 6 | 5 |
| Shotguns | Semiautomática | 15 | 10 | 8 | 7 |
| Shotguns | Pesada | 21 | 14 | 11 | 10 |

## Zonas e validação

O servidor verifica a cabeça com um volume próprio que acompanha a pose. O corpo usa um volume simplificado. Abaixo de −0,15 do eixo longitudinal contam as pernas. Na faixa intermédia, a partir de 55% do raio para cada lado contam os braços. O centro conta como tronco.

Em terceira pessoa, o servidor reconstrói a vista com a orientação enviada no disparo. A primeira superfície sob o retículo determina o ponto visado. Um obstáculo entre a personagem e esse ponto pode bloquear o contacto. O alcance de teste dos jogadores é de 200 m. Os bots conservam 45 m. A resolução usa a pose atual do servidor, sem recuar no tempo para compensar a latência.

O ensaio `Tests/DamageNet.ps1` compara a vida no servidor, a confirmação no HUD e a vida replicada em dois clientes. Inclui alvos parados a 5, 44, 46, 80 e 120 m, desníveis e falhas laterais. O parâmetro `-LagMs` pede latência simulada ao Unreal.

Ao acrescentar um modelo, registar o perfil em [ShadyportRules.h](../Source/Shadyport/Gameplay/ShadyportRules.h) pela ordem do Estaleiro e atualizar o [teste no motor](../Source/Shadyport/Tests/ShadyportDamageZonesTest.cpp). Abrir o Pátio em desenvolvimento numa sessão local isolada com `/Game/Shadyport/Maps/Patio?Admin?Parque?Profile=1 -game` e executar `Shadyport.TestDamageZones`. O resultado esperado é `SHADYPORT_DAMAGE PASS checks=154/154`. O teste usa 200 pontos temporários para medir o dano bruto de 150 e testa a limitação pela vida restante separadamente.

## Vidros dos veículos

Cada vidro do habitáculo parte ao primeiro impacto. A simulação repete a consulta após a quebra e preserva os obstáculos entre a câmara, a personagem e o alvo. Os ocupantes têm volumes de cabeça e tronco ligados ao lugar. A reparação e a reposição restauram os vidros. A máscara replicada pertence ao carro e é independente do histórico das marcas.

A bala que entra por um vidro partido atravessa bancos, apoios de cabeça, forros, vedantes e ferragens finas dos bancos. Parte o vidro do lado oposto e segue até ao que estiver atrás do carro. A chapa, os pilares, as peças rígidas do interior e os ocupantes continuam a pará-la. O ensaio `Shadyport.TestDamageZones` regista `SHADYPORT_GLASS_CROSS PASS` para cada um dos seis modelos.

| Modelo | Vidros do habitáculo |
| --- | --- |
| Maré GT | 4 |
| Bica | 6 |
| Cais | 3, sem vidro traseiro |
| Trovão | 6 |
| Vértice | 8, incluindo as duas pequenas janelas laterais traseiras |
| Regente | 6, separados pelo pilar central |

Com a compilação DebugGame, executar em PowerShell a partir da raiz do projeto.

- `./Tests/GlassNet.ps1 -DebugGame -AllPanes` compara 45 estados por cliente, incluindo cada quebra e a reparação dos seis modelos. O servidor usa um segmento curto sobre cada painel para verificar a colisão. Os ficheiros sincronizam as etapas e cada cliente lê o seu próprio carro replicado.
- `./Tests/GlassNet.ps1 -DebugGame` e `./Tests/GlassNet.ps1 -DebugGame -Windshield` exercitam o disparo na janela do condutor e no para-brisas, respetivamente.
- Se o motor estiver fora do registo do Windows, indicar a pasta de instalação com `-EngineRoot`. As capturas e os registos ficam em `output/glass-net-*`.

## Atropelamento · 17 de dezembro de 2026

Um carro nunca mata. O dano máximo é 60, mesmo a 200 km/h, e deixa sempre pelo menos 1 de vida. O colete absorve primeiro e só depois desconta na vida. Uma pessoa a pé nunca trava um carro como se fosse parede. O servidor só conta a velocidade que o próprio carro produziu. A velocidade emprestada por um empurrão de outro carro fica registada à parte e nunca causa dano. Um carro empurrado contra alguém apenas o afasta para o lado livre, com um empurrão rente ao chão. É a regra anti-PIT.

| Velocidade própria | Reação | Dano |
| --- | --- | ---: |
| menos de 15 km/h, ou só emprestada | empurrão para o lado, sem queda | 0 |
| 15 a 40 km/h | projeção curta e queda | 8 a 24 |
| 40 a 72 km/h | projeção alta | 25 a 59 |
| 72 km/h ou mais | projeção alta e longa, sem KO | 60 |

O dano conta para quem conduz ou para o último condutor até 4 s depois de sair. Não há dano entre colegas de equipa, envolvendo civis na cidade, durante a proteção inicial nem ao próprio condutor. Nesses casos a projeção mantém-se. Em cada contacto, o carro afasta a pessoa do volume que vai varrer nesse mesmo passo, para ela nunca ficar dentro da carroçaria. Se estiver encostada a uma parede, segura o carro como um obstáculo. O mesmo carro só volta a magoar a mesma pessoa 0,6 s depois. A projeção vertical fica abaixo do limiar de dano da queda. Corpos caídos e ocupantes não travam o carro.

Regras em `ShadyportImpact::RunOver` ([ShadyportImpactRules.h](../Source/Shadyport/Gameplay/ShadyportImpactRules.h)), aplicação em `AShadyportCar::RunOver` e `AShadyportCar::ClearPath`. Teste no Pátio: `Shadyport.TestRunOver`. Cenário fixo na Zona de Testes, à direita da entrada: um carro teu, um carro parado com um alvo sem colete à frente, e um alvo com colete na faixa ao lado.
