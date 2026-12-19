# Identidade dos veículos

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
- **Curvas.** A fundo a 60 km/h, o carro vira entre 61° e 94° no primeiro segundo, com resposta quase imediata, e mantém o andamento. Ao largares a tecla, a direção endireita-o.
- **W + Espaço + A ou D.** Derrapagem larga, estável nos 42°. Derrapar não é travar. O andamento tende para 50 km/h e o drift dura enquanto tiveres o acelerador. A tecla contrária passa o carro para o outro lado.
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
- **Som.** O tiro num pneu inteiro dá só a pancada na borracha. O ar sai apenas no estouro. Depois disso, os tiros na jante soam a chapa. A jante nua ouve-se do lado que furou. Na gravação da saída do jogo, esse lado ficou 5 a 6,5 dB acima do outro entre 1 e 9 kHz. Com as quatro em jante, os lados diferem 0,1 dB. A [origem do som](../../Assets/Veiculos/Audio/Rim/README.md) está junto do ficheiro. O chiar dos pneus baixa com cada roda perdida. O estouro sai da posição da roda e alterna entre quatro variantes.
- **Blindagem.** Pertence ao carro. Monta-se e retira-se em **K → Veículos → Pneus blindados**, no carro mais próximo. Mudar de jogo de pneus repõe os quatro. Nenhum carro vem blindado de origem.
- **Reparação.** Atribui o kit Estiva (Dockhand) ao slot 3 ou 4 da barra rápida. Com o inventário fechado, prime a tecla do slot enquanto estás parado e com os pés no chão. Se te moveres, a reparação é cancelada e conservas o kit. A reparação demora 6 segundos e pode ser iniciada de qualquer lado do carro parado, até 1,8 m dos limites da carroçaria. O capô abre automaticamente durante a reparação e regressa à posição anterior quando esta termina ou é interrompida. O kit repõe a integridade a 100% e repara vidros, pneus, carroçaria, motor e depósito, mantendo a blindagem. Funciona mesmo com integridade a zero, desde que o carro não tenha explodido. O regresso à garagem e a troca de modelo também repõem os pneus. O regresso à garagem conserva a blindagem.
- **Reparação em rede.** Os outros jogadores veem o capô abrir, a ferramenta na mão e o gesto de reparação. Em 17/12/2026, `Tests/DamageNet.ps1 -Repair` passou no Pátio da Foz com um Bica, servidor dedicado local e dois clientes, também com `-LagMs 80`. O observador confirmou o fecho do capô e o fim do gesto tanto ao cancelar por movimento como ao concluir. O servidor só consumiu o kit na conclusão.

**O que vem do GTA V.** Cada pneu tem a sua vida. Conta como furado abaixo de 1000 e como rebentado a 0 ([ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/Entities/Vehicles/VehicleWheel.cs)). O jogo distingue o pneu furado da roda em jante ([SET_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyreBurst.md), [IS_VEHICLE_TYRE_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/IsVehicleTyreBurst.md)). Os pneus à prova de bala são uma opção do veículo ([SET_VEHICLE_TYRES_CAN_BURST](https://github.com/citizenfx/natives/blob/master/VEHICLE/SetVehicleTyresCanBurst.md)). Há servidores de FiveM que usam [um script à parte](https://forum.cfx.re/t/free-release-tyre-damage-force-vehicle-to-stop-when-tyres-have-popped/4818319) para parar os carros furados. Daí concluímos que, por defeito, continuam a andar. No Shadyport não existe o estado intermédio, por decisão do jogador.

**O que é estimativa nossa.** Não encontrámos documentação sobre o número de tiros nem sobre as forças que o GTA V aplica à roda furada. Os 4 e 12 tiros, as percentagens e o desvio foram afinados no nosso modelo. A derrapagem com quatro furos segue a descrição do jogador. Os nossos pneus blindados acabam por ceder, porque o pedido era que durassem mais.

As regras estão em [ShadyportTyres.h](../../Source/Shadyport/Gameplay/Vehicles/ShadyportTyres.h). O ensaio de rede corre com `Tests/PneusRede.ps1` e a gravação do som com `-ShadyportRimProbe -ShadyportAudioProbe=<pasta>`.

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

Para gerar `mare.fvc` e `mareBay.fvc`, executa `node Tools/exportar_tidal.mjs` na raiz. O exportador lê `mare.glb` e `motor.json` de `Assets/Veiculos/Modelos/Mare/`. Um argumento opcional indica uma pasta de destino para comparar os ficheiros sem substituir os da frota.

Com `UE_ROOT` definido e o editor Development compilado, `python Tests/frota_rede.py --development --tidal` testa a entrada do Tidal e do Bica no mesmo servidor local.

## Regente

A Regente mede 3,164 m entre eixos. A garagem e a Baía usam o identificador 5. O Bica continua a ser o carro inicial.

Consulta a [garagem e os controlos](../BaiaAberta.md#garagem-da-base), os [perfis de condução](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h) e o [catálogo da frota](../../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp).

## Lugares e troca de lugar

Quando o condutor sai, o volante fica vazio e os passageiros mantêm o lugar. Dentro do carro, **Q** (a ação de alternar a arma, reatribuível em **Teclas**) abre um mini HUD com os lugares do carro. Os lugares livres escolhem-se com **1**, **2** e **3** ou com o rato e um clique. Q ou Esc fecham sem mudar. O servidor recusa os lugares ocupados. Se o condutor mudar de lugar em andamento, o carro segue a rolar sem condutor.

O mini HUD segue o inventário: o mesmo véu, os cartões com a cor a subir da base e as teclas no rodapé. Verde é livre, dourado é o teu lugar e os ocupados ficam apagados com o nome de quem lá vai. As imagens saem de [model_seats.py](../../Assets/Interface/HUD/Seats/model_seats.py) e importam-se com `Tools/import_seat_pictures.py`.

De fora, F ocupa o primeiro lugar livre, a começar pelo volante. O código está em [ShadyportSeats.cpp](../../Source/Shadyport/Gameplay/Vehicles/ShadyportSeats.cpp) e o teste de rede corre com `python Tests/lugares_rede.py`.

## Bagageiras no jogo

No lugar do condutor, a tecla E abre e fecha a mala. O Bica, o Vértice e o Regente abrem a 40° e o Tidal GT a 35°. O Cais abre as duas portas laterais da traseira e o Trovão baixa a portinhola da caixa.

Para regenerar os painéis dos cinco modelos além do Tidal, corre `node Tools/export_fleet_panels.mjs`. O Tidal mantém o exportador próprio. Para testar os seis modelos na Baía, cria `output/fleet-boots` e arranca o jogo com `-ShadyportWalkthrough -ShadyportShoulderTest -FleetBootCheck`. Verifica as seis linhas `FLEET_BOOT PASS` e as capturas fechada, a meio e aberta.

## Postura de condução · 18 de dezembro de 2026

A proposta aprovada é a **04 Desportiva**. No GT da garagem, a proposta original recuava o banco 7 cm, baixava-o 4 cm e subia a coluna de direção 7,9 cm. O ajuste no Unreal alinha agora a almofada com a bacia e afasta o encosto do tronco. A coluna do condutor inclina-se mais 12° com compensação no pescoço. O [perfil de cada carro](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDrivingPose.h) posiciona a cabeça e o aro em relação ao chassis e os pés em relação à bacia. Os passageiros conservam os seus lugares. A mochila modular fica oculta enquanto se conduz.

O Lambo usa o volante de base plana do próprio habitáculo. O aro, a marca vermelha, os raios e os comandos rodam em conjunto. O banco do condutor acompanha o novo alinhamento da coluna. A atualização dos ossos do condutor continua ativa quando a carroçaria tapa a personagem, incluindo no cliente do Cais.

Ao reexportar os interiores, verificar os intervalos das peças em ShadyportFleetMeshes.cpp, a orientação lateral do volante, as mãos no aro e a altura dos olhos através da janela. Testar separadamente o GT de estúdio e o da garagem.

Com o volante centrado, as mãos ficam 16° acima das posições das 9 e das 3 horas. Os braços, as palmas e os dedos acompanham a rotação do aro em torno do eixo da coluna. A amplitude visual é de 42° para cada lado. Em movimento segue a direção simulada e, parado, segue o comando do condutor. A inclinação e as dimensões do aro variam com o modelo. O volante e o condutor acompanham a mesma suspensão. O carro conserva o ângulo apresentado até ao fim do fotograma para as mãos usarem o mesmo valor, mesmo quando o cálculo dos ossos termina depois da física.

Para verificar no Unreal em modo de jogo, entra como condutor no Pátio da Foz e imobiliza o carro. Executa separadamente `Shadyport.TestSteering -1`, `Shadyport.TestSteering 0` e `Shadyport.TestSteering 1`. O teste solta automaticamente a tecla de direção. As linhas `STEERING` medem o ângulo, as distâncias dos dedos à pega e a proximidade da malha visível ao aro. Confirma também o contacto com o banco de perfil. No ensaio em rede, repõe o Lambo durante uma curva com a medição ativa. O teste compara a rotação do componente com o ângulo guardado para o fotograma atual. Depois da reposição, o valor da curva anterior já não serve de referência.

### Passageiros · Desportiva 04

Os oito carros têm lugar dianteiro direito. O terceiro ocupante viaja atrás do passageiro da frente, no lugar lateral direito, nos dois GT, no Bica, no Cais, no Trovão, no Vértice e no Regente. O Lambo tem dois lugares. Os passageiros seguem a suspensão do habitáculo, recolhem a mochila e apoiam as mãos junto às coxas. O ângulo das pernas depende do espaço para os pés. Só o condutor acompanha o volante.

No Pátio da Foz, o ensaio em rede usa duas instâncias Unreal em modo de jogo com `-RenderOffscreen`. Depois de `Shadyport.TestSteering road N` no anfitrião, usa `Shadyport.TestPassenger 1` ou `Shadyport.TestPassenger 2` no anfitrião, espera pela replicação e inicia `Shadyport.TestPassenger sample` nos dois jogadores. O cliente conduz com `Shadyport.TestSteering road sample`. Verifica as duas curvas, a fixação à carroçaria, a posição da anca, a altura da roupa em relação à almofada prevista e os ângulos dos joelhos e cotovelos. O ensaio atribui o lugar diretamente e não avalia a entrada pela porta.
