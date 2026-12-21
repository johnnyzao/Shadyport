# Identidade dos veículos

## Aterragem da WindShape RS e da Faísca 600 · 21 de dezembro de 2026

A suspensão reage ao contacto de cada roda. O condutor acompanha a compressão da forquilha e do amortecedor traseiro. Durante o cavalinho, a roda traseira mantém a direção limitada. Em voo, nenhum veículo pode mudar de direção com A/D.

Em Development 5858, os 36 ensaios BIKEAIR a 30, 60 e 120 Hz confirmaram um único regresso ao solo e compressão nos dois eixos. O teste local com servidor e cliente verificou 266 fotogramas do condutor. Para testar em conjunto, o servidor e todos os clientes precisam da mesma versão de ServerDrive.

## Laterais das rampas e queda após recuperação · 21 de dezembro de 2026

Na TestZone, a carroçaria encontra uma parede ao entrar de fora pela lateral das rampas. O tampo continua a ser resolvido pelos apoios das rodas e da carroçaria. A recuperação deixa de travar a rotação quando a queda já é mais rápida do que a assistência e larga o chassis aos cerca de 35° em piso plano.

Development 2465, `output/rampSolid5/patio.log`, 547 ensaios a solo sem renderização. SIDEWALL mede a folga das caixas de colisão do Lambo e a saída em sentido contrário nas duas rampas. SCRAPE inclui 30 entradas diagonais a 75 km/h sem assistência, de 10° a 18°. A velocidade inicial é definida antes da subida. Estes percursos não reproduzem os comandos exatos do vídeo.

## Arrasto após capotamento · 21 de dezembro de 2026

A carroçaria em contacto com o chão dissipa velocidade horizontal em função da carga e da velocidade de deslizamento. A resistência adicional diminui perto da paragem e termina sem apoio. O impulso localizado continua a determinar a rotação.

Na TestZone, Development 3570, passaram 433 ensaios em `output/scrapeRamp4/patio.log`. Os 42 casos SCRAPE de Shadyport.TestRollRecovery largam o Lambo a 60, 80, 100, 110, 120, 130 e 140 km/h nas duas margens, a 30, 60 e 120 Hz, sem pedais. A distância começa no primeiro impacto registado em porta ou tejadilho e termina na imobilização ou na devolução do controlo às rodas. Seis passagens não registaram esse impacto. Na margem direita a 60 Hz, a entrada a 100 km/h deu 33,52 m até parar, contra 47,22 m em `output/scrapeRamp2/patio.log`.

## Controlo em voo e recuperação em andamento · 21 de dezembro de 2026

Nas duas motas, Shift levanta a frente e Ctrl baixa a frente em voo. Shift mantém a mesma força com ou sem W. As duas teclas de inclinação juntas anulam-se. W e S atuam nos pedais e A/D só permite virar com apoio no chão. Em andamento no chão, Shift pede o cavalinho quando a velocidade permite. Os comandos usam as ações reatribuíveis da condução. A velocidade angular responde progressivamente de acordo com a massa e a distância entre eixos. A inclinação está limitada a 34° no sentido longitudinal e 30° para cada lado. A trajetória do centro segue o salto. No contacto com o solo contam os pneus e os extremos da carenagem.

Nos carros, a direção atua nas rodas da frente e o acelerador move as rodas motrizes mesmo de lado ou invertido. A rotação livre é visual e não dá tração ao tejadilho. A recuperação pode ser pedida enquanto o carro já está de lado ou invertido, mesmo em movimento. A assistência precisa de contacto com o chão. Quando há deslizamento, a orientação do veículo pode mudar e a direção de rotação é relativa ao chassis.

A recuperação com W e A/D aplica rotação mais lenta e reduz progressivamente a velocidade horizontal durante o apoio. Em saltos inclinados, a perda de apoio lateral passa para o cálculo de impactos mesmo que as rodas já tenham deixado a margem. O amortecimento adicional só atua com pneus dos dois lados ao alcance da suspensão.

Na TestZone, Development 6924, passaram 391 ensaios a solo sem renderização em `output/bikeFlight5/patio.log`. Incluem 36 voos das duas motas, 96 recuperações e seis aterragens do Lambo a partir de 104 km/h com 18° de inclinação para cada lado a 30, 60 e 120 Hz. Estes seis casos começam em voo e verificam a retoma da condução ao fim de dois segundos. Os comandos foram simulados diretamente nos veículos.

## Contacto no cume e suspensão por carga · 21 de dezembro de 2026

Em capotamento, o contacto dos cantos é complementado por uma varredura das caixas orientadas da carroçaria. Assim, a união de dois planos pode apoiar a parte central de uma porta ou do tejadilho. Os retrovisores continuam fora das caixas.

As molas e o amortecimento usam a massa da afinação de jogo por apoio e a repartição de carga. O Trovão distribui a carga pelos três eixos. As motas têm 16 cm de extensão e 13 cm de compressão nas rodas e conservam a velocidade vertical na saída da rampa. Para subir um lancil verificam a altura do topo, a folga acima do chassis e a passagem em frente.

Na TestZone, Development 9507 a solo, passaram 301 casos em `output/crestFleet3/patio.log`. Incluem 32 quedas de lado até ao primeiro contacto no cume, 60 passagens frontais dos dez veículos e seis testes de lancil. A Wind RS e a Spark 600 atravessaram 6 e 12 cm e pararam aos 30 cm a cerca de 23 km/h. A captura nativa `output/crestShot2/crest.png` mostra o primeiro contacto do Lambo na rampa alta. Não cobre todos os ângulos, os percursos da cidade ou a replicação.

## Arranque ao volante · 20 de dezembro de 2026

O servidor bloqueia a aceleração e a marcha-atrás durante 1,5 segundos sempre que alguém assume o volante de um carro, incluindo ao voltar a entrar ou ao mudar de lugar. A direção e o travão continuam disponíveis. O carro conserva a inércia e, se o jogador mantiver o acelerador premido, arranca sem precisar de voltar a carregar. Na Wind RS e na Spark 600, o bloqueio dura 1,2 segundos (`BikeIgnitionSeconds`) sempre que o jogador assume a condução. As gravações em `Assets/Vehicles/Audio/Motorbikes/*_KeyStart.wav` prolongam a cadência de cada motor de arranque, mantendo o tom, o clique e a combustão originais. Importam-se com `Tools/Audio/import_bike_key_start.py`.

Nos sete carros, o motor pega ao fim de 1,5 segundos, quando o servidor desbloqueia o acelerador (`CarIgnitionSeconds`). As gravações `*_KeyStart.wav` em `Assets/Vehicles/Audio/Engines/` prolongam apenas o motor de arranque. O clique inicial e a passagem para o motor a trabalhar ouvem-se uma vez, à velocidade e no tom originais. Se a espera mudar, ajustar também os WAV e voltar a importá-los com `Tools/Audio/import_key_start.py`.

## Aceleração da garagem · 19 de dezembro de 2026

Em `FleetProfile`, a curva por variante já inclui o efeito pretendido do peso e da tração. O Apex e o Regente pesam ambos 1,40 vezes o GT. O Apex aproveita a tração integral no arranque e perde força mais cedo. O Regente, de tração traseira, recupera melhor dos 50 aos 100. Os três desportivos de massa relativa 1,00 distinguem-se pela força do motor. A travagem mantém a calibração anterior.

| Variante | 0–50 km/h | 0–100 km/h | Máxima |
|---|---:|---:|---:|
| GT original (0) | 1,88 s | 5,05 s | 130 km/h |
| Apex (4) | 2,00 s | 6,06 s | 110 km/h |
| Regente (5) | 2,04 s | 5,59 s | 120 km/h |
| Tidal GT (6) | 1,75 s | 4,67 s | 130 km/h |
| Lambo (7) | 1,40 s | 3,59 s | 150 km/h |

Medições de `Advance` a 120 Hz em linha reta, sem danos, a fundo. Para a garagem, estes valores prevalecem sobre as referências de classe abaixo.

## Recuperação pelo condutor · 20 de dezembro de 2026

Com o carro operacional de lado ou no tejadilho, mantém o acelerador e a direção para o lado pretendido (W + A para a esquerda, W + D para a direita). Se já mantinhas a combinação durante o acidente, solta um dos comandos e volta a premi-lo. A assistência começa após 0,05 s e aplica rotação nos contactos com o solo. Largar um comando ou travar corta a assistência. A inércia e a gravidade continuam a atuar. A rotação abranda perto do chão e a suspensão retoma a condução depois de assentar. Durante o capotamento os pontos de contacto só procuram piso acima até à margem de 18 cm mais o deslocamento estimado no subpasso. A inclinação visual de condução deixa de se somar à rotação do corpo em capotamento.

Em `output/rollKeys3/patio.log`, `Shadyport.TestRollRecovery` passou 48 casos no Pátio a solo sem renderização. O ensaio larga cada carro de tejadilho sobre piso plano, verifica comandos isolados e uma combinação breve, aplica a combinação mantida nos dois sentidos a 30, 60 e 120 Hz e mede deslocação lateral e assentamento. Usa as entradas do veículo diretamente. Falta validar com teclado, em rede e junto a obstáculos.

## Apoio na margem · 20 de dezembro de 2026

Cada roda limita a altura alcançável a partir do contacto anterior. A lateral alta bloqueia a entrada também em marcha-atrás. A baixa velocidade, a partir de 19° de inclinação lateral, os contactos da carroçaria assumem o movimento. O amortecimento diminui quando o veículo deixa de estar apoiado entre dois níveis.

Em `output/ledgeDrive9860/patio.log` passaram 185 casos a solo sem renderização. `Shadyport.TestRampLedge` cobre os oito veículos de ambos os lados com aproximação controlada a 23,4 km/h pela margem e a 39,6 km/h em marcha-atrás perpendicular à face alta. O teste de suspensão mede o curso independente antes da perda de apoio. Falta comparar em condução manual com o vídeo e validar em rede.

## Suspensão por roda · 19 de dezembro de 2026

Ao perder o apoio assimétrico numa saída lateral, o carro transfere a velocidade e a rotação para a simulação de impactos, independentemente do ângulo previsto. Em voo conserva o momento angular. A trajetória pode acabar nas rodas, na lateral ou no tejadilho conforme os impactos. A condução em movimento retoma com ambos os lados apoiados nos pneus e rotação residual baixa.

Em `output/terrainRoll2/patio.log` passaram 251 casos no Pátio a solo sem renderização (Development 8430). `Shadyport.TestRampThrottle` compara 27 percursos do Lambo desde parado com acelerador a 30, 60 e 120 Hz. Ao centro, a 3,5 m de cada lado e nas diagonais de 2° com apoio completo, exige uma aterragem sobre as rodas. Nas margens e diagonais de 12° mede a inclinação e aceita contacto ou inversão. `Shadyport.TestRollover` avalia separadamente a imobilização depois do capotamento rápido. `Shadyport.DriveRamps` parte alinhado com a margem direita.

O desnível lateral é medido em relação ao plano do piso sob o carro. Uma superfície inclinada contínua pode dar alturas diferentes às rodas sem perder apoio. Com apoio desigual, a rotação de saída depende da diferença de velocidade vertical e da largura entre rodas. O atrito do pneu diminui quando o contacto passa para o flanco. No capotamento, um impacto oblíquo forte contra uma parede reparte o impulso entre translação e rotação pelo braço de alavanca. Falta isolar o ensaio de parede e verificar visualmente a condução e a rede.

Nos oito veículos com rodas de ambos os lados, a diferença de velocidade vertical entre os apoios pode iniciar um capotamento acima de 21° de inclinação lateral. O resultado depende da largura entre rodas e da altura estimada do centro de massa. O veículo pode voltar às rodas ou imobilizar-se no tejadilho. As motas mantêm a física de dois apoios em linha.

Na TestZone a solo, `Shadyport.TestRollover` verifica as duas margens da rampa alta com aproximação controlada a cerca de 130 km/h e passos de 1/30, 1/60 e 1/120 s. Em Development, sem renderização, passaram os 48 casos de capotamento e os 84 de suspensão e salto. Falta a avaliação visual e em rede.

Cada roda tem uma mola e um amortecedor. O curso em relação à carroçaria vai de 12 cm de extensão a 10 cm de compressão. O Trovão usa seis apoios e as motas usam dois em linha. Quando o desnível ultrapassa o curso, a roda baixa pode perder contacto. A afinação continua em avaliação.

Na TestZone a solo, `Shadyport.TestWheelTravel` mede os dois lados de cada rampa nos oito carros a cerca de 23 km/h, mais a passagem em linha nas duas motas. `Shadyport.TestRamps` verifica as passagens centradas dos carros a três velocidades. A execução Development de 19 de dezembro passou 36 e 48 casos, respetivamente, sem renderização. Falta a avaliação visual e em rede. Para conduzir manualmente, `Shadyport.DriveRamps` coloca o jogador no Lambo em frente à rampa mais alta.

**Condução arcade pedida a 16 de dezembro de 2026.** A referência é o GTA V (FiveM). Substitui a tabela realista de 14 de dezembro. Aprovada pelo jogador no mesmo dia.

| Classe | Modelo | Referência GTA V | Massa relativa | 0–100 km/h | Máxima | Marcha-atrás | 60–0 km/h | 100–0 km/h |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Utilitário de entrada | Bica | Brioso | 0,73 | 4,2 s | 165 km/h | 48 km/h | 10,5 m | 28,7 m |
| Supercarro | Maré GT | Comet | 1,00 | 3,1 s | 194 km/h | 55 km/h | 7,9 m | 21,8 m |
| SUV desportivo | Vértice | Toros | 1,40 | 3,3 s | 197 km/h | 56 km/h | 7,9 m | 21,8 m |
| Berlina desportiva | Regente | Schafter V12 | 1,40 | 3,5 s | 196 km/h | 54 km/h | 6,7 m | 18,4 m |
| Carrinha | Cais | Speedo | 1,48 | 6,6 s | 169 km/h | 47 km/h | 10,6 m | 29,2 m |
| Jipe | Trovão | Dubsta 6x6 | 2,95 | 4,7 s | 152 km/h | 49 km/h | 10,5 m | 28,6 m |

Valores calculados com o modelo do jogo em linha reta, com passos de 1/120 s. As travagens usam **S**, sem tempo de reação. A massa só conta nas colisões.

## Comportamento

- **Pneus.** A força motriz, o arrasto, a aderência, o ângulo de pico, o bloqueio da direção e a inércia partem do `handling.meta` de cada referência, publicado em [gta-v-data-dumps](https://github.com/DurtyFree/gta-v-data-dumps). A forma das curvas, a travagem e as ajudas à direção são nossas, porque o código do GTA V não é público.
- **Curvas sem travão de mão (em avaliação).** Nos carros da garagem com pneus intactos, a direção entra mais devagar a alta velocidade. Se a traseira fugir, manter o acelerador e largar a direção pode deixar o carro a rodar. Uma correção breve deve estabilizar por si. Depois de uma curva exigente a alta velocidade, a assistência regressa progressivamente ao reduzir de 76% para 62% da máxima. Faz contravolante e desfaz a correção à medida que o carro alinha. Aliviar o acelerador também ajuda, à custa de velocidade. As motas, os furos e o drift com Espaço mantêm as regras próprias.
  - **Perda de aderência sob aceleração (20 de dezembro, em avaliação).** No perfil normal, a traseira perde mais aderência ao insistir no acelerador numa curva rápida. A perda adicional depende do modelo, da carga lateral e do ângulo de derrapagem. Só cresce acima de 40% de direção e quando o carro já roda no sentido pedido. Soltar o acelerador ou fazer contravolante retira essa perda adicional. O perfil experimental de comparação mantém a sua afinação.
  - **Entrada em curva.** Trava em linha reta antes de uma curva apertada. A alta velocidade, o limite lateral em g é de 1,35 no Bica, 1,45 no Cais, 1,40 na Trovão, 1,28 no Vértice, 1,55 no Regente, 1,75 no Tidal GT e 2,10 no Lambo. A perda adicional começa aos 57% da máxima, ou 68% no Regente e no Tidal, e cresce ao longo de 28 pontos percentuais. Mesmo que a carroçaria rode, a trajetória abre. Travar já com a direção virada também limita a rotação. A ajuda nas manobras regressa progressivamente ao reduzir a velocidade.
  - Em Development solo, usar `Shadyport.FleetHandling 2` para a integração por defeito, `1` para a experiência anterior e `0` para a direção anterior. Com `0`, usar `Shadyport.BicaDrift 1` para comparar com o drift aprovado do Bica. O teste `Tests/FleetCornering.cpp` mede a trajetória pela soma da orientação com o deslize nos IDs 1 a 7.
  - **Saída de curva rápida.** A carga adicional começa a acumular acima de 82% da máxima com mais de 65% de direção e acelerador. Para afetar a recuperação é preciso ultrapassar cerca de 85% da máxima e sustentar a curva. Ao soltar a direção, o carro conserva parte da rotação mesmo quando o deslize inicial é pequeno. Contravolante descarrega a traseira. Para repetir o caso do Regente a 100 km/h na TestZone, usar `-Extra '-CornerSlip -BendExit'` no teste seguinte. Larga A após 1,5 s de curva e confirma que o Regente alinha sem contravolante.
  - Para repetir na TestZone, usar `python Tools/RunTest.py -n 1 -- Tests/Walkthrough.ps1 -Scenario Drift -Extra '-CornerSlip' -NoCapture`. O teste coloca o carro a 125 km/h, vira com W+A até ultrapassar 21° de derrapagem, larga A durante 0,65 s e carrega em D até descer dos 6°. Verifica a recuperação após 1,2 s. O teste em `Tests/rules.cpp` compara manter o acelerador, corrigir e desacelerar nos dois sentidos a 30, 60, 120 e 240 Hz.
  - Em `Tests/rules.cpp`, os oito carros fazem um segundo de curva a fundo, à velocidade máxima e após travar até 55 km/h. Mede-se o raio médio pela distância percorrida e pela mudança de direção da velocidade.
- **Drift normal (W + Espaço + A ou D).** O acelerador mantém a derrapagem. No Tidal GT da garagem (ID 6) e no Apex, a traseira responde mais cedo e abre mais. A tecla contrária passa o carro para o outro lado.
- **Drift and drop (sem W, Espaço + A ou D).** O condutor larga o acelerador, trava as rodas traseiras e vira. No Tidal GT a traseira volta a ter apoio à medida que o ângulo aumenta. No Apex mantém-se a resposta anterior.
- **Afinação em avaliação, 20 de dezembro.** Em curva normal, o Regente solta a traseira mais tarde nas mudanças de direção, o Tidal GT conserva mais velocidade sob aceleração e o Lambo muda de trajetória mais depressa. O teste em `Tests/rules.cpp` separa as três manobras a 95 km/h e compara a alta velocidade à máxima de cada modelo.
  - No Pátio, usar `python Tools/RunTest.py -n 1 -- Tests/Walkthrough.ps1 -Scenario Drift -Extra "-CurveModel=6 -CurveDrop" -NoCapture`. Usar `-CurveDrift` para acelerar com o travão de mão ou apenas `-CurveModel=6` para virar. Os IDs 4, 5, 6 e 7 correspondem a Apex, Regente, Tidal GT e Lambo. O Regente inverte a direção ao fim de um terço de segundo na curva normal.
- **Espaço sem W.** Prende as rodas de trás. Com direção, o carro roda e para. A direito, trava menos do que **S**.
- **S.** Trava até parar e continua em marcha-atrás.
- **Carroçaria.** Levanta a frente ao acelerar, mergulha ao travar e inclina para fora nas curvas. O efeito é visual.

## Pneus furados

Cada roda conta os seus tiros no servidor. O pneu aguenta inteiro até ao último tiro e então estoura em tiras de borracha e pó. Sobra logo a jante, que raspa e faz faíscas. Não há pneu murcho nem desgaste a rolar. Cada disparo gasta no máximo um tiro por pneu, seja qual for a arma ou o número de bagos, e a chapa não perde vida.

| Pneu | Estoura ao |
| --- | ---: |
| Normal | 4.º tiro |
| Blindado | 12.º tiro |

A blindagem só aumenta o número de tiros. O cubo desce até o aro tocar no chão e a carroçaria inclina para esse lado. As marcas e os tiros ignoram o pneu que já saiu.

O carro anda sempre, mesmo com as rodas todas em jante. Valores do Maré GT, com o acelerador a fundo.

| Rodas em jante | Desvio num segundo, sem mãos, a 60 km/h | Viragem num segundo | Derrapagem sozinho | Máxima |
| --- | ---: | ---: | ---: | ---: |
| Nenhuma | 0° | 80° | — | 194 km/h |
| Uma da frente | 7,1° | 65° para o lado furado, 68° para o outro | — | 174 km/h |
| Uma de trás | 4,7° | 83° | — | 174 km/h |
| Duas de trás | 4,3° | 68° a 88° | Até 6° | 154 km/h |
| Quatro | Varia | 44° a 71° | Até 21° | 112 km/h |

- **Condução.** A roda furada arrasta, puxa a direção para o seu lado e perde aderência. Com um só pneu furado o carro foge, mas não derrapa sozinho.
- **Quatro furos.** A traseira solta-se sozinha, ora para um lado ora para o outro. A derrapagem máxima vai de 11° no Trovão a 29° no Bica. Quem corrigir a direção mantém o rumo a menos de 5°.
- **Derrapagem com Espaço.** Mantém-se entre 42° e 44°. O andamento baixa de 53 para 39 km/h com as quatro em jante.
- **Trovão.** As duas rodas de trás de cada lado dividem o efeito.
- **Som.** O tiro num pneu inteiro dá só a pancada na borracha. O ar sai apenas no estouro. Depois disso, os tiros na jante soam a chapa. A jante nua ouve-se do lado que furou. Na gravação da saída do jogo, esse lado ficou 5 a 6,5 dB acima do outro entre 1 e 9 kHz. Com as quatro em jante, os lados diferem 0,1 dB. A [origem do som](../../Assets/Vehicles/Audio/Rim/README.md) está junto do ficheiro. O chiar dos pneus baixa com cada roda perdida. O estouro sai da posição da roda e alterna entre quatro variantes.
- **Blindagem.** Pertence ao carro. Monta-se e retira-se em **K → Veículos → Pneus blindados**, no carro mais próximo. Mudar de jogo de pneus repõe os quatro. Nenhum carro vem blindado de origem.
- **Reparação.** Atribui o kit Estiva (Dockhand) ao slot 3 ou 4 da barra rápida. Com o inventário fechado, prime a tecla do slot enquanto estás parado e com os pés no chão. Se te moveres, a reparação é cancelada e conservas o kit. A reparação demora 6 segundos e pode ser iniciada de qualquer lado do carro parado, até 1,8 m dos limites da carroçaria. O capô abre automaticamente durante a reparação e regressa à posição anterior quando esta termina ou é interrompida. O kit repõe a integridade a 100% e repara vidros, pneus, carroçaria, motor e depósito, mantendo a blindagem. Funciona mesmo com integridade a zero, desde que o carro não tenha explodido. O regresso à garagem e a troca de modelo também repõem os pneus. O regresso à garagem conserva a blindagem.
- **Reparação em rede.** Os outros jogadores veem o capô abrir, a ferramenta na mão e o gesto de reparação. Em 17/12/2026, `Tests/DamageNet.ps1 -Repair` passou na TestZone com um Bica, servidor dedicado local e dois clientes, também com `-LagMs 80`. O observador confirmou o fecho do capô e o fim do gesto tanto ao cancelar por movimento como ao concluir. O servidor só consumiu o kit na conclusão.

**O que vem do GTA V.** Cada pneu tem a sua vida. Conta como furado abaixo de 1000 e como rebentado a 0 ([ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Entities/Vehicles/VehicleWheel.cs)). O jogo distingue o pneu furado da roda em jante ([SET_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyreBurst.md), [IS_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/IsVehicleTyreBurst.md)). Os pneus à prova de bala são uma opção do veículo ([SET_VEHICLE_TYRES_CAN_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyresCanBurst.md)). Há servidores de FiveM que usam [um script à parte](https://forum.cfx.re/t/free-release-tyre-damage-force-vehicle-to-stop-when-tyres-have-popped/4818319) para parar os carros furados. Daí concluímos que, por defeito, continuam a andar. No Shadyport não existe o estado intermédio, por decisão do jogador.

**O que é estimativa nossa.** Não encontrámos documentação sobre o número de tiros nem sobre as forças que o GTA V aplica à roda furada. Os 4 e 12 tiros, as percentagens e o desvio foram afinados no nosso modelo. A derrapagem com quatro furos segue a descrição do jogador. Os nossos pneus blindados acabam por ceder, porque o pedido era que durassem mais.

As regras estão em [ShadyportTyres.h](../../Source/Shadyport/Gameplay/Vehicles/ShadyportTyres.h). O ensaio de rede corre com `Tests/TyresNetwork.ps1` e a gravação do som com `-ShadyportRimProbe -ShadyportAudioProbe=<pasta>`.

## Alturas por categoria

Altura total acima do chão, em centímetros, com antenas e asas incluídas. As carroçarias do jogo são mais largas do que as reais, por isso cada alvo parte da proporção da referência e fica ajustado ao tamanho do modelo.

| Classe | Modelo | Antes | Agora | Referência real | GTA V / FiveM |
| --- | --- | ---: | ---: | --- | --- |
| Supercarro | Maré GT | 135 | 145 | Porsche 911 Turbo S, 131 | Comet 134, Zentorno 124 |
| Utilitário de entrada | Bica | 142 | 156 | Volkswagen up!, 150, e Fiat 500, 153 | Brioso 155, Blista 147 |
| Carrinha | Cais | 205 | 228 | Ford Transit Custom, 200 a 237 | Speedo 218, Burrito 213 |
| Jipe 6x6 | Trovão | 271 | 300 | Mercedes G 63 AMG 6x6, 221 | Dubsta 6x6 231 |
| SUV desportivo | Vértice | 175 | 198 | Lamborghini Urus, 164 | Toros 185, Baller 187 |
| Berlina desportiva | Regente | 165 | 188 | Mercedes-AMG S 63, 152 | Schafter 154 |

A Regente e o Vértice ultrapassam as referências de propósito. O jogador mede 182 cm e, em terceira pessoa, vê de 181 a 194 cm acima do chão conforme a inclinação da vista. Abaixo disso os carros parecem baixos. Por volta dos 204 cm abrem-se folgas visíveis sobre as rodas do Vértice. As medidas do GTA V vêm das caixas dos modelos em [gta-v-data-dumps](https://github.com/DurtyFree/gta-v-data-dumps).

Os valores estão em [ShadyportFleetHeight.h](../../Source/Shadyport/Gameplay/Vehicles/ShadyportFleetHeight.h). A mesma função sobe a chapa, os vidros, as colisões, as amolgadelas e a cabeça dos ocupantes. As rodas, as embaladeiras e os para-choques baixos mantêm a posição. Os ficheiros `.fvc` conservam as medidas originais.

## Tidal GT · Maré GT

A garagem da base e a Baía usam o identificador 6 para o Tidal GT aprovado. O Bica mantém o identificador 1 e continua a ser o carro inicial. O modelo original do estúdio conserva o índice 0. No menu de administrador, escolhe a entrada da garagem para usar a versão nova.

O Tidal usa a classe de condução `Supercar`, com 2,92 m entre eixos. As vias dianteira e traseira medem 1,74 m e 1,86 m. O perfil de altura mantém a escala original. Os vidros do habitáculo dividem-se em quatro painéis independentes.

Para gerar `mare.fvc` e `mareBay.fvc`, executa `node Tools/export_tidal.mjs` na raiz. O exportador lê `mare.glb` e `motor.json` de `Assets/Vehicles/Models/Tide/`. Um argumento opcional indica uma pasta de destino para comparar os ficheiros sem substituir os da frota.

Com `UE_ROOT` definido e o editor Development compilado, `python Tests/fleet_network.py --development --tidal` testa a entrada do Tidal e do Bica no mesmo servidor local.

## Regente

A Regente mede 3,164 m entre eixos. A garagem e a Baía usam o identificador 5. O Bica continua a ser o carro inicial.

Consulta a [garagem e os controlos](../OpenBay.md#garagem-da-base), os [perfis de condução](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h) e o [catálogo da frota](../../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp).

## Lugares e troca de lugar

Quando o condutor sai, o volante fica vazio e os passageiros mantêm o lugar. Dentro do carro, **Q** (a ação de alternar a arma, reatribuível em **Teclas**) abre um mini HUD com os lugares do carro. Os lugares livres escolhem-se com **1**, **2** e **3** ou com o rato e um clique. Q ou Esc fecham sem mudar. O servidor recusa os lugares ocupados. Se o condutor mudar de lugar em andamento, o carro segue a rolar sem condutor.

O mini HUD segue o inventário: o mesmo véu, os cartões com a cor a subir da base e as teclas no rodapé. Verde é livre, dourado é o teu lugar e os ocupados ficam apagados com o nome de quem lá vai. As imagens saem de [model_seats.py](../../Assets/Interface/HUD/Seats/model_seats.py) e importam-se com `Tools/import_seat_pictures.py`.

De fora, F ocupa o primeiro lugar livre, a começar pelo volante. O código está em [ShadyportSeats.cpp](../../Source/Shadyport/Gameplay/Vehicles/ShadyportSeats.cpp) e o teste de rede corre com `python Tests/seats_network.py`.

## Bagageiras no jogo

No lugar do condutor, a tecla E abre e fecha a mala. O Bica, o Vértice e o Regente abrem a 40° e o Tidal GT a 35°. O Cais abre as duas portas laterais da traseira e o Trovão baixa a portinhola da caixa.

Para regenerar os painéis dos cinco modelos além do Tidal, corre `node Tools/export_fleet_panels.mjs`. O Tidal mantém o exportador próprio. Para testar os seis modelos na Baía, cria `output/fleet-boots` e arranca o jogo com `-ShadyportWalkthrough -ShadyportShoulderTest -FleetBootCheck`. Verifica as seis linhas `FLEET_BOOT PASS` e as capturas fechada, a meio e aberta.

## Postura de condução · 18 de dezembro de 2026

A proposta aprovada é a **04 Desportiva**. No GT da garagem, a proposta original recuava o banco 7 cm, baixava-o 4 cm e subia a coluna de direção 7,9 cm. O ajuste no Unreal alinha agora a almofada com a bacia e afasta o encosto do tronco. A coluna do condutor inclina-se mais 12° com compensação no pescoço. O [perfil de cada carro](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDrivingPose.h) posiciona a cabeça e o aro em relação ao chassis e os pés em relação à bacia. Os passageiros conservam os seus lugares. A mochila modular fica oculta enquanto se conduz.

O Lambo usa o volante de base plana do próprio habitáculo. O aro, a marca vermelha, os raios e os comandos rodam em conjunto. O banco do condutor acompanha o novo alinhamento da coluna. A atualização dos ossos do condutor continua ativa quando a carroçaria tapa a personagem, incluindo no cliente do Cais.

Ao reexportar os interiores, verificar os intervalos das peças em ShadyportFleetMeshes.cpp, a orientação lateral do volante, as mãos no aro e a altura dos olhos através da janela. Testar separadamente o GT de estúdio e o da garagem.

Com o volante centrado, as mãos ficam 16° acima das posições das 9 e das 3 horas. Os braços, as palmas e os dedos acompanham a rotação do aro em torno do eixo da coluna. A amplitude visual é de 42° para cada lado. Em movimento segue a direção simulada e, parado, segue o comando do condutor. A inclinação e as dimensões do aro variam com o modelo. O volante e o condutor acompanham a mesma suspensão. O carro conserva o ângulo apresentado até ao fim do fotograma para as mãos usarem o mesmo valor, mesmo quando o cálculo dos ossos termina depois da física.

Para verificar no Unreal em modo de jogo, entra como condutor na TestZone e imobiliza o carro. Executa separadamente `Shadyport.TestSteering -1`, `Shadyport.TestSteering 0` e `Shadyport.TestSteering 1`. O teste solta automaticamente a tecla de direção. As linhas `STEERING` medem o ângulo, as distâncias dos dedos à pega e a proximidade da malha visível ao aro. Confirma também o contacto com o banco de perfil. No ensaio em rede, repõe o Lambo durante uma curva com a medição ativa. O teste compara a rotação do componente com o ângulo guardado para o fotograma atual. Depois da reposição, o valor da curva anterior já não serve de referência.

### Passageiros · Desportiva 04

Os oito carros têm lugar dianteiro direito. O terceiro ocupante viaja atrás do passageiro da frente, no lugar lateral direito, nos dois GT, no Bica, no Cais, no Trovão, no Vértice e no Regente. O Lambo tem dois lugares. Os passageiros seguem a suspensão do habitáculo, recolhem a mochila e apoiam as mãos junto às coxas. O ângulo das pernas depende do espaço para os pés. Só o condutor acompanha o volante.

Na TestZone, o ensaio em rede usa duas instâncias Unreal em modo de jogo com `-RenderOffscreen`. Depois de `Shadyport.TestSteering road N` no anfitrião, usa `Shadyport.TestPassenger 1` ou `Shadyport.TestPassenger 2` no anfitrião, espera pela replicação e inicia `Shadyport.TestPassenger sample` nos dois jogadores. O cliente conduz com `Shadyport.TestSteering road sample`. Verifica as duas curvas, a fixação à carroçaria, a posição da anca, a altura da roupa em relação à almofada prevista e os ângulos dos joelhos e cotovelos. O ensaio atribui o lugar diretamente e não avalia a entrada pela porta.

### Descida de bordos · 19 dezembro 2026

Na TestZone a solo, `Shadyport.TestLedge` verifica a queda, a aterragem, a continuação na estrada e a paragem contra uma parede. Passaram os oito modelos de carro, incluindo o Trovão, a 600 cm/s em degraus de 35 e 120 cm (16/16, simulação a 60 Hz), e os 48 casos de `Shadyport.TestRamps` em Development sem renderização. Falta validar a replicação. As motas ficam fora deste ensaio.

Na Bahia a solo, em Development, Shadyport.TestNorthWall ensaia o Trovão na borda de 1 m junto ao objetivo North Wall. A 19 de dezembro passaram 27 descidas (9 trajetos a 14,4, 43,2 e 86,4 km/h) e 4 passagens de 40 m pela estrada nos dois sentidos. O ensaio repõe a velocidade em cada fotograma no solo e mede o resultado de cada passo. A captura do percurso prolongado em X=5085 cm confirmou o contacto com a fachada em Y=-19600 cm. A posição exata da imagem original é aproximada.

### Capotamento em voo livre · 19 de dezembro de 2026

Durante o capotamento, a gravidade atua no centro de massa estimado a partir da altura de cada modelo. A origem do ator fica a 73 cm do piso. A orientação é integrada com quaterniões nos três eixos. Em voo livre conserva-se o momento angular em coordenadas do mundo. A velocidade angular pode variar porque a inércia é diferente em cada eixo.

Os contactos com o piso usam o piso dos pneus e os cantos das caixas de colisão de cada modelo. A posição e a velocidade do ponto de contacto determinam o impulso e a mudança de rotação. O tejadilho, as zonas das portas e os pneus têm atrito e ressalto próprios. As portas são aproximadas pelas faces laterais do habitáculo. A inércia, o impulso de saída e os coeficientes de contacto são estimativas. Os obstáculos laterais continuam a usar a colisão de condução.

Na TestZone, `Shadyport.TestRollover` ensaia 30, 60 e 120 Hz nos oito carros, para os dois lados. A 120 Hz exige amostras consecutivas de voo livre, rotação simultânea nos três eixos e contacto. Compara o deslocamento do centro com a gravidade e verifica a conservação do momento angular. No registo `ROLL_FREE`, a máscara de contactos soma roda (1), porta (2), tejadilho (4), restante carroçaria (8) e bloqueio lateral (16). Falta a avaliação visual e em rede.

No ensaio de 19 de dezembro às 17h13 em Development a solo sem renderização, passaram 138 casos, incluindo os 48 capotamentos. Dos 16 percursos a 120 Hz, todos registaram rotação nos três eixos e impactos na zona das portas, 14 no tejadilho e 4 nos pneus. Cada percurso pode incluir várias zonas.

### Saída diagonal da rampa · 19 de dezembro de 2026

Nos carros, a subida média sob as rodas e a velocidade de inclinação lateral passam para o voo quando se perde o apoio na margem. A rotação abranda no ar. As motas mantêm o comportamento próprio.

Em `output/rollKeys5/patio.log` (Development 8613, Pátio a solo sem renderização) passaram 217 casos. `Shadyport.TestEdgeFlight` lança o Lambo a 97 e 110 km/h iniciais e 18° para cada margem. Nos 12 casos a 30, 60 e 120 Hz conservou o momento angular em voo livre e registou contacto na zona da porta. A 110 km/h a inclinação máxima amostrada no ar foi de 62,6° a 65,5°. Os 42 ensaios de recuperação dos modelos 1 a 7 verificaram também o bloqueio da combinação mantida desde a queda e o início da rotação até 100 ms após novo comando. O Urus não entrou nestes 42 ensaios. Falta confirmar a apresentação visual, o teclado e a rede.

### North Wall com a frota completa · 19 dezembro 2026

Na Bahia, `Shadyport.TestNorthWall` percorre agora os dez modelos, incluindo as duas motas. O Tidal GT da garagem prendia na borda oblíqua a 14,4 km/h. A descida verifica o avanço e a queda por separado quando o chassis toca no topo. Se o contacto persistir ao afastar-se, testa até 1 cm de folga acima e à frente. As motas usam a queda nos degraus e conservam a leitura dos dois eixos em rampas contínuas.

Development a solo, sem renderização, a 60 Hz. Passaram 270 descidas e 40 passagens na estrada. A velocidade é reposta no solo a cada fotograma e o ensaio exige que cada passo conserve mais de 80%, sem danos, com a aterragem concluída. Na TestZone passaram 20 descidas com paragem contra parede (dez modelos) e 48 percursos de rampa (oito carros). Ficam por verificar o multijogador e as restantes estradas da Bahia.
## Estradas da Bahia e rede local · 19 de dezembro de 2026

O chassis testa a folga nas juntas de asfalto antes de aplicar dano. A subida só avança com espaço para o veículo. Na Bahia, `ShadyportRoads::JoinRoads` ajusta as peças da Marina e os acessos ao Cais e ao Morro durante a montagem do mundo. Não altera o mapa gravado. Falta rever visualmente os apoios e as ligações ao terreno.

Em Development sem renderização, `Tests/bay_roads.py` percorreu 437 troços em ambos os sentidos com dez modelos. Cada troço começa parado na posição inicial e recebe 54 km/h em cada passo no solo a 60 Hz. Passaram 8 556 de 8 740 tentativas, contra 5 794 antes dos ajustes. Restam 174 falhas em movimento ou na chegada e dez arranques sem piso na Ribeira. Há sobreposições com escarpas, socalcos e edifícios em Porto Este, Gaia Este, Transversal de Gaia, Ribeira e Morro. O teste mantém estes casos em falha.

Com `--network`, um cliente conduziu ligado a um anfitrião local. Passaram os dez modelos em North Wall, Ferro, Marina, Colina, Cais e Gaia. A validação compara o movimento recebido pelo cliente com a chegada no anfitrião. Estes 60 casos não cobrem todo o percurso a solo nem latência de Internet.

Na Transversal de Gaia, 40 passagens adicionais completaram os 415 m em ambos os sentidos a Y=759,55 m e Y=761,50 m. A segunda linha fica já fora do asfalto. O eixo a Y=754 m continua bloqueado. Em Porto Este, os desvios a Y+3 m e Y+6 m mantiveram as colisões. Começar um metro mais perto em cada eixo na Ribeira recuperou o piso inicial, mas manteve a colisão. Estes ensaios não substituem o percurso original.

## Cinco zonas da Bahia · 20 de dezembro de 2026

Resolvidas as pendências de 19 de dezembro nos percursos ensaiados. Na montagem do mundo, ShadyportRoads ajusta o relevo de Porto Este e Gaia Este, reduz os socalcos da Transversal, retira as construções sobre o traçado da Ribeira e do Morro e suaviza as rampas. A leitura inicial das rodas reconhece a inclinação do asfalto sob o centro do veículo. O mapa gravado permanece intacto. A revisão visual dos recortes e apoios fica pendente.

Development sem renderização, módulo 8536, dez veículos. Passaram os 437 troços a solo nos dois sentidos (8 740 tentativas). Em rede local, com um anfitrião e um cliente a acelerar, passaram 320 tentativas nas cinco zonas e 20 na ligação à subida de Gaia. A amostra do cliente mais próxima da chegada do servidor ficou a menos de 81 cm em cada caso. Esta medida não descreve a divergência durante o percurso.

### PortoGaia · 21 de dezembro de 2026

A planta de PortoGaia substituiu a Baía. Os 17 troços anteriores já não servem para testar este mapa. O gerador lê `Assets/Mapas/PortoGaia/planta.json`. A opção `--five` seleciona as marginais do Porto e de Gaia, a Rua dos Tanoeiros, a Subida da Ponte e a Rua das Caves. São 30 troços, percorridos separadamente nos dois sentidos por cada um dos dez veículos. Sem `--five`, o teste usa todas as ruas da planta.

Usar `python Tools/RunTest.py -n 1 -- Tests/bay_roads.py --five` a solo e `python Tools/RunTest.py -n 2 -- Tests/bay_roads.py --five --network` em rede local. O teste lê os modelos da garagem e verifica contactos com a estrada antes da chegada em rede, mesmo quando não há danos.

Com `--kerb` em vez de `--five`, o teste prolonga o último troço das duas marginais até ao passeio. O lancil de 12 cm atingia a parte inferior das motas. O jogo verifica a folga por cima e à frente antes de permitir a passagem. A descida admite o apoio da traseira no topo do mesmo passeio.

A Spark 600 e a Wind RS perderam apoio em juntas inclinadas na antiga Baía. Quando falta uma leitura das rodas sobre um tabuleiro inclinado, a mota usa a inclinação do piso sob o centro. O teste nas ruas planas de PortoGaia não reproduz aquela inclinação. A extensão da curva de GaiaSubida_005 ficou de fora porque a rampa já não existe.
