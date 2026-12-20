# Dano por modelo e zona

Os valores abaixo são decisões de equilíbrio do Shadyport para personagens com 100 pontos de vida. Jogadores e bots usam o mesmo perfil por modelo.

## Modelos em jogo

| Modelo | Perfil | Cabeça | Parte de cima | Pernas | Contactos por evento |
| --- | --- | ---: | ---: | ---: | ---: |
| Vaga | Rifle convencional | 35 | 30 | 22 | 1 |
| Brasa | Pistola de apoio | 16 | 12 | 9 | 1 |
| Salina | Shotgun convencional | 17 | 16 | 11 | até 7 |
| Falésia | Sniper convencional | 150 | 95 | 62 | 1 |
| Duna | Espingarda automática, 400 tiros/min | 35 | 28 | 21 | 1 |
| Norte | SMG convencional | 24 | 17 | 13 | 1 |
| Basalto | Shotgun de tiro único | 16 | 15 | 8 | até 7 |
| Corrente (Riptide) | SMG silenciada, 1000 tiros/min | 21 | 15 | 11 | 1 |
| Âncora (Anchor) | Pistola pesada | 55 | 36 | 26 | 1 |

Cada trajetória que atinge uma personagem contribui com o valor da sua zona. O servidor soma por personagem e emite uma só confirmação. Com sete contactos no tronco à queima-roupa, a Salina atinge o teto de 110 e a Basalto o de 105. Basta um contacto na cabeça para a confirmação indicar cabeça. A confirmação usa a perda efetiva de colete e vida. O X da mira mantém sempre o tamanho e a espessura da cruz branca. Fica laranja nos tiros na cabeça e vermelho no tiro que elimina o adversário, mesmo que acerte na cabeça. O dano absorvido pelo colete aparece a azul e o dano na vida a branco. Quando o mesmo tiro esgota o colete e tira vida, os dois valores aparecem separados por um sinal de soma, primeiro o colete e depois a vida. A quebra exata mostra só o número azul. A prioridade dos sons mantém-se.

O servidor preserva as restrições de equipa, proteção inicial e imunidade dos civis na cidade. Os efeitos de área, veículos e alvos de pontuação seguem regras próprias. Esta tabela exprime dano direto sem modificadores de distância ou equipamento de proteção.

## Equilíbrio por distância · 19 de dezembro de 2026

A [identidade de dano por distância](Identidade/Dano-Distancia.md) fixa as curvas, a dispersão das caçadeiras e os tempos de abate com e sem colete.

A Âncora (aprovada a 20 de dezembro de 2026) dispara no máximo a cada 450 ms, com 7 tiros no carregador. Mantém o dano até aos 25 m e desce até 50% aos 60 m. Dois tiros na cabeça ou três no tronco eliminam um adversário sem colete. No tronco leva 900 ms, contra 400 ms da Brasa a curta distância, à cadência máxima.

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

O servidor verifica a cabeça com um volume próprio que acompanha a pose. O corpo usa um volume simplificado. Abaixo de −0,15 do eixo longitudinal contam as pernas. Daí até à cabeça conta a parte de cima, que junta tronco e braços com o mesmo dano. O jogador aprovou estas três zonas a 20 de dezembro de 2026.

Em terceira pessoa, o servidor reconstrói a vista com a orientação enviada no disparo. A primeira superfície sob o retículo determina o ponto visado. Um obstáculo entre a personagem e esse ponto pode bloquear o contacto. O alcance de teste dos jogadores é de 200 m. Os bots conservam 45 m. A resolução usa a pose atual do servidor, sem recuar no tempo para compensar a latência.

O ensaio `Tests/DamageNet.ps1` compara a vida no servidor, a confirmação no HUD e a vida replicada em dois clientes. Inclui alvos parados a 5, 44, 46, 80 e 120 m, desníveis e falhas laterais. O parâmetro `-LagMs` pede latência simulada ao Unreal.

Ao acrescentar um modelo, registar o perfil em [ShadyportRules.h](../Source/Shadyport/Gameplay/ShadyportRules.h) pela ordem do Estaleiro e atualizar o [teste no motor](../Source/Shadyport/Tests/ShadyportDamageZonesTest.cpp). Abrir o Pátio em desenvolvimento numa sessão local isolada com `/Game/Shadyport/Maps/Patio?Admin?Parque?Profile=1 -game` e executar `Shadyport.TestDamageZones`. O resultado esperado é `SHADYPORT_DAMAGE PASS checks=174/174`. O teste usa 200 pontos temporários para medir o dano bruto de 150 e testa a limitação pela vida restante separadamente.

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

Quem é atropelado fica espalmado no chão no mesmo instante, no sítio onde estava, e o carro passa por cima. Levanta-se logo a seguir. Não perde vida nem colete e nunca é empurrado, a nenhuma velocidade.

Qualquer carro que avance contra alguém a mais de 5 km/h espalma-o, de frente, de lado ou em marcha-atrás. Também conta a velocidade emprestada por um empurrão de outro carro, porque já não há dano. Abaixo dos 5 km/h a pessoa segura o carro como uma parede, sem ser empurrada.

A pessoa fica espalmada em 0,1 s, passa 0,3 s no chão e levanta-se em 1,6 s com o «Levantar sozinho» do estudo Caído (Cotovelos): empurra o peito, fica de gatas, senta-se nos calcanhares, planta o pé, apoia a mão na coxa e fica de pé. O clipe foi gravado da preview para `Content/Shadyport/Motion/Erguer.bin` com `node Tools/Atelier/BakeErguer.cjs` (o estudo dura 3,5 s e é gravado a 1,6 s), que guarda também a altura das mãos, dos joelhos e dos pés no estudo. Como o corpo da rua tem outras proporções, o jogo assenta esses apoios no chão em cada fotograma: baixa o corpo até aos joelhos e aos pés, inclina o tronco pela cintura até 30° e estica os braços até as mãos tocarem no chão. Durante esses 2 s está fora de ação. Fica intacta onde caiu até estar de pé: o carro que a atropelou passa-lhe por cima sem a mexer e, se parar em cima dela, ela levanta-se ao lado dele, pelo lado mais próximo, que pode ser a frente ou a traseira. Uma nova passagem enquanto está fora de ação, do mesmo carro que volta ou de outro, conta como abuso: um carro a andar afasta-a para o lado mais próximo, sem a arrastar pela estrada, e um carro parado (abaixo de 0,5 m/s) põe-na logo fora dele. Assim ninguém a consegue manter no chão passando-lhe por cima vezes seguidas. Salta as saídas tapadas por uma parede ou por outra pessoa. Não se mexe, não salta, não dispara, não aponta e não interage. A queda cancela a recarga, o uso de um objeto e uma reanimação. Quem está espalmado e os ocupantes não travam o carro. O mesmo carro só volta a tocar a mesma pessoa 0,6 s depois.

Regras em `ShadyportImpact::RunOver` ([ShadyportImpactRules.h](../Source/Shadyport/Gameplay/ShadyportImpactRules.h)), aplicação em `AShadyportCar::RunOver` e `AShadyportCharacter::KnockOver`, pose em `UShadyportBodyMesh`. Testes no Pátio: `Shadyport.TestRunOver` e `Shadyport.TestRunOverDrive`, este com o jogo a correr. Cenário fixo na Zona de Testes, à direita da entrada: um carro teu, um carro parado com um alvo à frente, e um alvo isolado na faixa ao lado.
