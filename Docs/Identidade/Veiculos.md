# Identidade dos veículos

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

A Regente mede 3,164 m entre eixos. A garagem e a Baía usam o identificador 5. O Bica continua a ser o carro inicial.

Consulta a [garagem e os controlos](../BaiaAberta.md#garagem-da-base), os [perfis de condução](../../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h) e o [catálogo da frota](../../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp).
