# Dano por modelo e zona

Os valores abaixo são decisões de equilíbrio do FUGA para personagens com 100 pontos de vida. Jogadores e bots usam o mesmo perfil por modelo.

## Modelos em jogo

| Modelo | Perfil | Cabeça | Tronco | Braços | Pernas | Contactos por evento |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Vaga | Rifle convencional | 23 | 15 | 13 | 11 | 1 |
| Brasa | Pistola convencional | 22 | 15 | 13 | 11 | 1 |
| Salina | Shotgun convencional | 11 | 9 | 7 | 6 | até 7 |
| Falésia | Sniper convencional | 150 | 86 | 66 | 56 | 1 |
| Duna | Carabina de rajada | 25 | 16 | 14 | 12 | 1 por evento da série |
| Norte | SMG convencional | 18 | 12 | 10 | 9 | 1 |
| Basalto | Pulso triplo | 18 | 13 | 11 | 9 | até 3 |

Cada trajetória que atinge uma personagem contribui com o valor da sua zona. O servidor soma por personagem e emite uma só confirmação. Sete contactos da Salina no tronco somam 63. Na Basalto, cabeça, tronco e pernas somam 40. Basta um contacto na cabeça para a confirmação indicar cabeça. A perda comunicada nunca excede a vida restante.

O servidor preserva as restrições de equipa, proteção inicial e imunidade dos civis na cidade. Os efeitos de área, veículos e alvos de pontuação seguem regras próprias. Esta tabela exprime dano direto sem modificadores de distância ou equipamento de proteção.

## Equilíbrio V2.1 (+1 no tronco, braços e pernas)

A Falésia mantém o dano em todas as distâncias. Com 100 de vida e 100 de colete, um impacto na cabeça deixa 50 de vida. As restantes armas mantêm as curvas de redução anteriores. A definição dos limites de alcance fica para mais tarde.

A Salina e a Basalto têm um teto de 90 por disparo e por alvo, aplicado à soma dos contactos. Os máximos atuais são 77 e 54. Novas shotguns devem usar o mesmo teto. As rifles convencionais ficam limitadas a 30 na cabeça, incluindo futuras melhorias de 1 a 2 pontos.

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

Ao acrescentar um modelo, registar o perfil em [FugaRules.h](../Source/Fuga/Gameplay/FugaRules.h) pela ordem do Estaleiro e atualizar o [teste no motor](../Source/Fuga/Tests/FugaDamageZonesTest.cpp). Abrir o Pátio em desenvolvimento numa sessão local isolada com `/Game/Fuga/Maps/Patio?Admin?Parque?Profile=1 -game` e executar `Fuga.TestDamageZones`. O resultado esperado é `FUGA_DAMAGE PASS checks=155/155`. O teste usa 200 pontos temporários para medir o dano bruto de 150 e testa a limitação pela vida restante separadamente.

## Vidros dos veículos

Cada vidro do habitáculo parte ao primeiro impacto. A simulação repete a consulta após a quebra e preserva os obstáculos entre a câmara, a personagem e o alvo. Os ocupantes têm volumes de cabeça e tronco ligados ao lugar. A reparação e a reposição restauram os vidros. A máscara replicada pertence ao carro e é independente do histórico das marcas.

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
