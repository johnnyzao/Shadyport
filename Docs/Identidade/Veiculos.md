# Identidade dos veículos

**Aprovada em 14 de dezembro de 2026.** A tabela define as velocidades e distâncias de travagem da frota jogável do Shadyport.

| Classe | Modelo | Massa relativa | Máxima | Marcha-atrás | 60–0 km/h | 100–0 km/h |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Utilitário de entrada | Bica | 0,73 | 74,9 km/h | 29,5 km/h | 3,3 m | — |
| Supercarro | Maré GT | 1,00 | 106,2 km/h | 35,3 km/h | 3,6 m | 9,9 m |
| SUV desportivo | Vértice | 1,40 | 103,3 km/h | 27,4 km/h | 15,8 m | 43,8 m |
| Carrinha | Cais | 1,48 | 67,0 km/h | 24,5 km/h | 4,1 m | — |
| Jipe | Trovão | 2,95 | 83,2 km/h | 21,2 km/h | 5,6 m | — |

Distâncias teóricas com Espaço em linha reta, sem tempo de reação. O traço indica que o carro não chega aos 100 km/h. A massa de referência adotada para o Maré GT é 1 500 kg. Para o Vértice estimámos 2 100 kg, com 3,058 m entre eixos medidos no modelo. Em piso seco a desaceleração é o menor valor entre força dividida pela massa (18 500 N / 2 100 kg) e aderência (0,95 × 9,81 m/s²). São parâmetros de jogo. Os restantes modelos conservam a travagem original.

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

## Regente

A berlina desportiva usa provisoriamente o perfil do Vértice, com 3,164 m entre eixos medidos na Regente. Mantém os limites de 103,3 km/h e 27,4 km/h em marcha-atrás, a massa relativa de 1,40 e a mesma travagem. Na pista, a Regente travou de 64,8 km/h até parar em 18,31 m com passos de 1/120 s. A garagem e a Baía usam o identificador 5. O Bica continua a ser o carro inicial.

## Vértice

A massa de 2 100 kg e a força de travagem de 18 500 N dão uma desaceleração de 8,81 m/s². A 64,8 km/h, a distância teórica é de 18,39 m. Na Doca 08, o ensaio no Unreal 5.9 mediu 18,31 m com passos de 1/120 s.

Consulta a [garagem e os controlos](../BaiaAberta.md#garagem-da-base), os [perfis de condução](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h) e o [catálogo da frota](../../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp).
