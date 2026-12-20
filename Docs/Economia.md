# Shadyport · Comércio na Baía

Para jogar, consulta os [percursos e alarmes dos 37 locais](Assaltos.md). Para comparar assaltos, vê os [resultados por ID](#resultados-por-local) e os [tempos de compra](#tempo-até-cada-mochila). A [referência histórica](#comércio-anterior) e a [proposta do lobby e da casa](#economia-prevista) têm regras de arranque próprias.

## Economia dos assaltos

**Uma volta sem ferramentas por H1, C2 e G2 cobre a Bica se conseguires vender as três pilhas de notas.** O mínimo é 75 + 600 + 600 = 1 275 cr. O teste de nível 1 vendeu 1 388 e deixou 188 após a compra. Os 10,12 min do percurso mínimo são uma estimativa com a entrada mais distante, sem perdas, disputas ou esperas por reposição. Com 15% de viagens perdidas, a simulação de poupança dá 11,61 min em média. Não há garantia de compra em 15 min.

### Venda e ferramentas

O servidor calcula `FieldLootValue` sobre a mochila, exclui objetos pessoais e soma seda, relógios, notas e os tipos 110–137. A venda no cais exige 2 s a pé. Armas, munições, ferramentas e consumíveis não entram neste total. Os contadores `Cloth` e `Watches` continuam disponíveis para os percursos antigos. O limite de saldo em `ShadyportTrade::Limit` é 2 000 000 000 cr.

| Tipo | Artigo | Grelha | Compra legal | Como obter ou gastar |
|---|---|---|---:|---|
| 100 | Lockpick | 1 × 1 | 100 | Pilha até 5. Gasta uma por fechadura. H1 garante uma. A rua tem 25% de hipótese de dar 1–2. |
| 101 | Crowbar | 2 × 1 | 400 | Reutilizável. Prateleira da bomba (1/3), rua e caixote do armazém (1/5). |
| 102–104 | Chaves C1–C3 | 1 × 1 | — | Uma utilização na loja correspondente. Gavetas de H2–H6 abastecidas têm 30% de hipótese de dar uma das três. |
| 105 | Medical pass | 1 × 1 | — | H2–H6 abastecidas (10%) ou secretária do hospital (25%). Consome-se na porta reservada. |
| 106 | Drill | 2 × 2 | 3 000 | Três utilizações. Cada uma custa 1 000 se usares as três. Caixote do armazém (25%), armário da casa de penhores (20%) ou armazém da retrosaria (10%). |
| 107 | Police pass | 1 × 1 | — | Arquivo do hospital (20%) ou Night Shift. Um acesso por cartão. |
| 108 | Bank pass | 1 × 1 | — | Cofre da Townhouse e arquivo do hospital (10% cada) ou Inside Job. Consome-se nas traseiras. |
| 109 | Código do despacho | — | — | Conhecimento por jogador e por reposição. Não ocupa uma célula. |

Preços em [ShadyportShops.cpp](../Source/Shadyport/Gameplay/ShadyportShops.cpp). O traço indica que o catálogo legal não vende esse acesso. As probabilidades referem-se ao sorteio de um recipiente abastecido.

### Valor de venda por unidade

A largura e a altura contam separadamente. Seis células dispersas podem não acomodar um servidor. As dimensões vêm de [ShadyportFieldGrid.cpp](../Source/Shadyport/Gameplay/ShadyportFieldGrid.cpp) e [TierTwo.h](../Source/Shadyport/Gameplay/Heists/TierTwo.h).

| Tipo | Saque | Grelha | Venda (cr) |
|---|---|---|---:|
| 64 | Silk | 1 × 1 | 450 |
| 65 | Watch | 2 × 1 | 950 |
| 67 | Cash | 1 × 1 por pilha | 1 por nota |
| 110 | Silver cutlery | 2 × 1 | 240 |
| 111 | Portable radio | 1 × 1 | 400 |
| 112 | Bottle of liquor | 1 × 2 | 160 |
| 113 | Tobacco | 1 × 1 | 100 |
| 114 | Perfume | 1 × 1 | 300 |
| 115 | Mobile phone | 1 × 1 | 650 |
| 116 | Digital camera | 2 × 1 | 700 |
| 117 | Ring | 1 × 1 | 550 |
| 118 | Game console | 2 × 1 | 800 |
| 119 | Medicine box | 2 × 1 | 550 |
| 120 | Necklace | 1 × 1 | 1 250 |
| 121 | Laptop | 2 × 1 | 2 200 |
| 122 | Antique coins | 1 × 1 | 1 250 |
| 123 | Surgical supplies | 2 × 2 | 1 800 |
| 124 | Documents | 1 × 1 | 1 000 |
| 125 | Diamonds | 1 × 1 | 3 000 |
| 126 | Painting | 3 × 2 | 4 200 |
| 127 | Statuette | 2 × 2 | 3 200 |
| 128 | Server | 3 × 2 | 5 000 |
| 129 | Antibiotics crate | 2 × 2 | 3 600 |
| 130 | Gold bar | 2 × 1 | 6 000 |
| 131 | Antique violin | 3 × 2 | 9 000 |
| 132 | Bahia crown | 3 × 2 | 15 000 |
| 133 | Evidence bag | 2 × 1 | 1 000 |
| 134 | Special cargo | 3 × 2 | 1 500 |
| 135–137 | Red sails, Blue lighthouse, White bridge | 2 × 1 | 2 500 cada |

### Prémios e acontecimentos

Os montantes em [MissionRules.h](../Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h) são totais por missão. Os participantes elegíveis partilham créditos e gazuas. Os cartões têm um destinatário. A recompensa de venda e o prémio de missão são contas separadas.

| Perfil | Missões e prémios em créditos |
|---|---|
| Ladrão | First Night 500 e 3 gazuas · Shopping List 1 500 · Quiet Hands 1 200 · Smash and Run 2 500 (45 s) · Night Shift 3 000 e cartão da polícia |
| Ladrão | The Wrong Painting 2 800 · Special Delivery 3 500 · Lost Evidence 5 000 · Inside Job 1 000 e cartão do banco · Captain's Safe 4 000 |
| Polícia | Patrol 600 · Alarm Response 500 (60 s) · Recovered Goods 10% do apreendido, arredondado para baixo · Stakeout 900 (180 s) |
| Civil | Bank Parcel 300 · Pharmacy Run 1 050 · Shop Restock 600 · Good Witness 400 |

Fora das missões, encerrar uma ocorrência elegível paga até 200 cr e uma detenção paga 450 cr. [ShadyportRoles.h](../Source/Shadyport/Gameplay/ShadyportRoles.h) fixa o salário em 5 000 cr por 30 min de serviço e o limiar de inatividade em 5 min.

**Armoured Van** rende 10 000 em notas após 60 s de broca. **Hot Goods** acrescenta metade do valor da categoria ativa, arredondada para baixo. Eletrónica abrange 111, 115, 116, 118, 121 e 128, joalharia 65, 117, 120 e 125, medicina 119, 123 e 129. **Auction Night** tenta colocar a coroa e, em alternativa, uma barra. **Shipment** usa a estatueta 127 (3 200 cr). **Blackout** altera o risco sem prémio direto. Os ensaios excluem os acontecimentos. Só a [comparação por perfil](#recalibração-por-perfil) inclui missões.

## Resultados por local

**370 000 sorteios de locais**, 10 000 por ID, com as tabelas `RollTierOne` a `RollTierFour`. Cada décimo é a média dos 1 000 resultados mais baixos ou mais altos. A coluna de células inclui a carga sorteada, mesmo sem valor de venda. Marcha é o tempo estimado da entrada mais próxima até ao local e daí ao cais. Total inclui interação e venda. A coluna cr/min divide a média bruta pela duração total em minutos. A última coluna usa a visita e a reposição do mesmo sítio, com a deslocação absorvida pela espera. O simulador do nível 1 não imprime essa coluna.

| Nível | ID · Local | Média cr | Pior 10% | Melhor 10% | Células | Marcha s | Total s | cr/min | Repetição cr/min |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0 · Small House | 1202,72 | 586,72 | 2116,23 | 6,40 | 255,8 | 300,8 | 239,93 | — |
| 1 | 1 · Small House | 1196,86 | 87,32 | 2210,80 | 6,22 | 129,6 | 172,5 | 416,38 | — |
| 1 | 2 · Small House | 1193,63 | 91,15 | 2211,58 | 6,22 | 90,8 | 133,7 | 535,75 | — |
| 1 | 3 · Small House | 1205,48 | 95,72 | 2217,17 | 6,22 | 250,7 | 293,6 | 246,39 | — |
| 1 | 4 · Small House | 1202,74 | 107,73 | 2215,11 | 6,25 | 318,0 | 360,9 | 199,93 | — |
| 1 | 5 · Small House | 1204,01 | 117,19 | 2211,79 | 6,25 | 323,3 | 366,2 | 197,24 | — |
| 1 | 6 · Corner Store | 1499,15 | 966,72 | 2472,66 | 4,24 | 124,8 | 171,8 | 523,59 | — |
| 1 | 7 · Corner Store | 1488,03 | 967,92 | 2471,52 | 4,20 | 235,5 | 282,5 | 316,07 | — |
| 1 | 8 · Corner Store | 1497,24 | 966,55 | 2476,18 | 4,24 | 330,0 | 377,0 | 238,27 | — |
| 1 | 9 · Gas Station | 1297,64 | 965,50 | 1633,67 | 6,66 | 145,1 | 176,1 | 442,08 | — |
| 1 | 10 · Gas Station | 1298,60 | 965,24 | 1632,49 | 6,66 | 230,6 | 261,6 | 297,83 | — |
| 1 | 11 · ATM | 899,99 | 764,86 | 1035,81 | 1,00 | 130,2 | 177,2 | 304,77 | — |
| 1 | 12 · ATM | 899,42 | 763,62 | 1035,07 | 1,00 | 61,9 | 108,9 | 495,32 | — |
| 1 | 13 · ATM | 899,95 | 764,47 | 1035,01 | 1,00 | 245,2 | 292,2 | 184,82 | — |
| 1 | 14 · ATM | 900,52 | 764,46 | 1035,88 | 1,00 | 319,6 | 366,6 | 147,37 | — |
| 1 | 15 · Street | 597,38 | 329,70 | 869,41 | 2,65 | 167,3 | 193,3 | 185,41 | — |
| 1 | 16 · Street | 601,33 | 329,96 | 871,67 | 2,65 | 82,1 | 108,1 | 333,71 | — |
| 1 | 17 · Street | 598,34 | 329,78 | 869,78 | 2,65 | 66,0 | 92,0 | 390,32 | — |
| 1 | 18 · Street | 598,24 | 329,99 | 870,58 | 2,64 | 106,7 | 132,7 | 270,40 | — |
| 1 | 19 · Street | 599,17 | 327,83 | 870,97 | 2,66 | 221,9 | 247,9 | 145,00 | — |
| 1 | 20 · Street | 599,23 | 329,10 | 871,00 | 2,66 | 232,9 | 258,9 | 138,87 | — |
| 1 | 21 · Street | 599,32 | 329,42 | 871,48 | 2,65 | 236,7 | 262,7 | 136,87 | — |
| 1 | 22 · Street | 597,31 | 328,59 | 871,86 | 2,65 | 205,4 | 231,4 | 154,90 | — |
| 1 | 23 · Street | 600,29 | 331,22 | 870,29 | 2,65 | 317,7 | 343,7 | 104,79 | — |
| 1 | 24 · Street | 599,70 | 329,48 | 870,67 | 2,66 | 302,0 | 328,0 | 109,70 | — |
| 2 | 25 · Townhouse | 3500,73 | 2402,47 | 4591,25 | 6,19 | 110,7 | 167,7 | 1252,30 | 219,94 |
| 2 | 26 · Townhouse | 3504,39 | 2393,13 | 4592,12 | 6,20 | 61,1 | 118,1 | 1780,10 | 220,17 |
| 2 | 27 · Townhouse | 3506,30 | 2418,82 | 4595,26 | 6,20 | 330,9 | 387,9 | 542,36 | 220,29 |
| 2 | 28 · Fabric Shop | 2505,37 | 1727,02 | 3271,62 | 5,40 | 93,3 | 124,3 | 1209,67 | 238,99 |
| 2 | 29 · Electronics Store | 3796,02 | 3550,00 | 4050,00 | 5,49 | 328,9 | 356,9 | 638,11 | 305,31 |
| 2 | 30 · Pawn Shop | 4013,97 | 2651,62 | 7484,05 | 5,50 | 238,9 | 294,9 | 816,55 | 252,45 |
| 3 | 31 · Hospital | 9103,72 | 8294,65 | 9905,49 | 15,06 | 260,6 | 296,6 | 1841,78 | 442,64 |
| 3 | 32 · Jewelry Store | 8007,37 | 7061,68 | 8901,50 | 9,49 | 89,1 | 175,1 | 2743,31 | 374,18 |
| 3 | 33 · Dock Warehouse | 7005,70 | 6577,75 | 7429,48 | 13,39 | 66,0 | 106,0 | 3966,41 | 339,53 |
| 3 | 34 · Marina Yacht | 13224,09 | 10100,06 | 16301,12 | 14,00 | 345,3 | 431,3 | 1839,83 | 500,91 |
| 4 | 35 · Police Station | 18408,06 | 17174,11 | 19636,33 | 8,54 | 117,64 | 176,64 | 6252,57 | 512,05 |
| 4 | 36 · Bay Bank | 30010,92 | 28308,35 | 31799,24 | 21,97 | 87,02 | 252,02 | 7144,85 | 628,94 |

**Progressão observada em cr/min por viagem** — N1 104,79–535,75 · N2 542,36–1 780,10 · N3 1 839,83–3 966,41 · N4 6 252,57–7 144,85. A margem entre H3 e a Townhouse 27 é de apenas 6,61 cr/min. Um desvio real pode inverter essa ordem. Na repetição, o maior teto nominal do N1 é 187,50 (1 500 / 8 min, antes de contar a abertura), abaixo dos 219,94 do N2. Os máximos de N2 e N3 ficam em 305,31 e 500,91, abaixo dos mínimos seguintes de 339,53 e 512,05.

**[assumido] Ajustes aos alvos** — Hospital de 6 000 para 9 100 e Marina Yacht de 7 500 para 13 200 para compensar a viagem e superar a Townhouse 26. Police Station de 12 000 para 18 400 para ultrapassar o iate na repetição. Com 12 000 e um ciclo de 2 157 s, a esquadra renderia 333,80 cr/min. Os alvos são parâmetros de ensaio. A média efetiva depende do sorteio.

## Tempo até cada mochila

Minutos médios por pessoa até juntar cada preço a partir de zero, incluindo o percurso de compra. Cada coluna representa uma estratégia. As compras são independentes, sem descontar uma mochila anterior. Os preços vêm de [ShadyportTradeRules.h](../Source/Shadyport/Gameplay/ShadyportTradeRules.h). Os ensaios usam a grelha de campo de 6 × 5 e distinguem-na dos espaços do comércio antigo.

| Mochila | Preço cr | N1 inicial | N2 equipado | N3 equipado | Esquadra ÷ 3 | Banco ÷ 3 |
|---|---:|---:|---:|---:|---:|---:|
| Bica | 1 200 | 11,61 | 17,18 | 7,99 | 10,70 | 14,16 |
| Vazante | 5 000 | 25,58 | 17,18 | 7,99 | 11,48 | 14,16 |
| Giro | 9 000 | 44,38 | 20,90 | 8,01 | 53,16 | 32,18 |
| Mareta | 15 000 | 69,82 | 35,97 | 32,24 | 95,51 | 70,53 |
| Calafate | 40 000 | 176,68 | 86,08 | 61,60 | 286,62 | 238,79 |

### Ganho por hora com perdas

| Percurso por ID | Meta por pessoa (cr/h) | Resultado (cr/h) | Hipóteses |
|---|---:|---:|---|
| Novo · 0 → 7 → 10 | 12 000–18 000 | 14 144,14 | Gazua de H1, sem chave de C2 nem pé de cabra. Ciclo médio de 643 s. |
| Equipado · 18 → 21 → 0 → 7 → 10 → 22 → 12 | 25 000–35 000 | 27 261,36 | Pé de cabra já adquirido. Ciclo médio de 682,30 s. |
| Equipado · 25 → 28 → 29 | 25 000–35 000 | 31 383,93 | Ciclo de 955 s. Não desconta a renovação de gazuas. |
| Equipado · 33 → 32 | 25 000–35 000 | 33 033,57 | 183,59 s de percurso total, ciclo de 1 284 s. Código no contentor, seis células de carga separadas e uma carga de broca de 1 000 por tentativa. |
| Equipa de três · 25 → 28 → 32 → (36) → 33 e 30 → 34 → 27 → 29 → 26 | 30 000–45 000 | **30 311,22** | Alterna as rotas, compra uma broca por visita e entra no banco quando disponível. Perda de 15% por portador. |
| Polícia · Patrol e Alarm Response | 12 000–20 000 | **14 101,88** | Uma patrulha seguida de dois alertas, espera média de 240 s por alerta. Inclui salário por serviço ativo. |
| Civil · Bank Parcel e Pharmacy Run | 8 000–12 000 | **8 105,76** | Escolha equiprovável, 10% de interrupções antes da última entrega. |

**Repetir um único local** fica aquém da meta da equipa. O [ensaio de N4](../Tests/heist_economy_four.cpp) inclui a carga a 1 000 e as gazuas. Os custos são de 1 100 na esquadra e 2 200 no banco. A estimativa é de apenas 8 093 e 9 769 cr/h por pessoa. Aplica-se `(0,85 × média − custo) × 3 600 / (3 × ciclo em segundos)` com ciclos de 2 157 e 2 863 s.

**[assumido] Poupança por nível.** Marcha a 5 m/s, distância plana multiplicada por 1,25, 20 s adicionais por local, venda de 2 s, compra com 5 s ao balcão e perda integral da carga em 15% das tentativas de poupança. O banco soma as 12 fechaduras em série e os 90 s de broca sem encravamento. A marcha com ouro, a preparação de cartões, a condução, a concorrência e a espera por jogadores dentro dos 80 m podem alterar os resultados. Os simuladores partilham o sorteio do jogo, mas mantêm coordenadas, hipóteses de viagem e parte das dimensões em C++ autónomo.

### Recalibração por perfil

**As três médias entram nas metas.** A equipa fica 311,22 cr/h acima do mínimo e o civil 105,76. A margem da polícia é de 2 101,88. São resultados de simulação. O pagamento em servidor e os tempos dos jogadores exigem validação em partida.

[heist_economy_roles.cpp](../Tests/heist_economy_roles.cpp) lança cada compra, perda e pagamento em duas contas sobre os mesmos percursos e sorteios. Cada um dos 14 cenários mede 10 000 horas consecutivas após uma hora de aquecimento. Cada décimo é a média das 1 000 horas extremas após a alteração. Valores líquidos em cr/h por pessoa.

| Perfil | Antes | Depois | Variação | Pior 10% | Melhor 10% |
|---|---:|---:|---:|---:|---:|
| Equipa de três | 26 812,62 | 30 311,22 | +3 498,60 | 17 820,43 | 41 229,18 |
| Polícia | 4 260,38 | 14 101,88 | +9 841,50 | 11 384,55 | 16 322,30 |
| Civil | 4 802,35 | 8 105,76 | +3 303,41 | 5 817,60 | 10 158,30 |

**[assumido] Condições comuns.** Cada perfil corre separadamente, a pé a 5 m/s, com desvio terrestre de 25% e travessia das pontes pelos extremos. Sem concorrência pela carga ou bloqueios de reposição aos 80 m. O custo entra na hora da compra e a receita na do pagamento. Perder saque ou falhar uma missão impede o crédito, sem segundo débito.

- **Equipa.** A broca baixa de 6 000 para 3 000. As ferramentas saem no fim da visita, pelo que a equipa paga a broca inteira mesmo quando sobram cargas. Em 34 986 compras, a poupança por pessoa e hora é `34 986 × 3 000 / (3 × 10 000)`. As compras descem de 8 688,21 para 5 189,61 cr/h. Mantêm-se 31 710,68 de vendas e 3 790,15 de missões. Os três jogadores têm saldo para o material, partem de entradas distintas e esperam pelo último no mercado. A primeira rota leva três pés de cabra e três gazuas, mais doze se houver banco. A segunda leva um pé de cabra e quatro gazuas. Nos 8 747 bancos, entram pela frente, resolvem a cifra em 10 s e abrem cofres durante a perfuração de 90 s, com 5 s por retoma e até dois encravamentos. Cada um leva uma barra. Há 30 s até nova visita à mesma cidade. Os prémios de Smash and Run e Captain's Safe repartem-se uma vez e conservam-se nas perdas a caminho do cais. Cada portador vende a sua carga. A média por três não implica transferência entre jogadores.
- **Polícia.** Os prémios e as ocorrências rendem 4 260,38 cr/h. O salário acrescenta 19 683 pagamentos de 5 000 em 10 000 horas. O contador começa a zero após o aquecimento, acumula períodos completos de 1 800 s e conserva o remanescente entre horas. Só o excesso de cada espera imóvel acima de 300 s suspende a contagem. A espera varia uniformemente entre 120 e 360 s. Há 5–15 s de reação e 20–80 s de presença do suspeito. Se o polícia chegar antes da saída, tem 50% de hipótese de deter. Das 74 677 respostas, 21 968 chegam a tempo. Contam ainda 37 338 patrulhas, 7 508 detenções e 29 192 fechos únicos antes de o alarme expirar.
- **Civil.** Pharmacy Run sobe de 500 para 1 050. Com 60 062 entregas concluídas, o acréscimo é `60 062 × 550 / 10 000`. Bank Parcel mantém 300 por entrega, pagos uma vez em 59 975 conclusões. Cada aceitação e interação demora 5 s. A farmácia exige passar pelo hospital e por duas casas. O banco suspende a recolha durante 105 s por assalto, com 2 010 esperas. Cada uma das 13 045 interrupções custa 30 s e uma nova entrada aleatória.

**Limite do modelo policial.** O ensaio pressupõe movimento válido entre esperas e uma visita contínua. [PoliceShift.h](../Source/Shadyport/Gameplay/Heists/PoliceShift.h) exige uma deslocação horizontal de pelo menos 2 m para iniciar ou renovar a janela de atividade. Se o polícia continuar parado entre chamadas, o ensaio pode sobrestimar o salário. A verificação do código confirma a chamada em `TradeStep` e os valores do contrato. A simulação não executa o servidor.

**Sensibilidade.** Com 30% de perdas por portador a equipa desce para **24 675,58**. A 4 m/s, equipa e civil descem para **26 269,40** e **6 591,24**. Com espera média de 480 s por alerta, a polícia recebe **10 304,25**, dos quais 7 451,50 de salário. Estes quatro cenários ficam abaixo das metas. Numa cidade sem crimes, fazer apenas Stakeout rende 19 879,12. Só Bank Parcel rende 8 627,76 e só Pharmacy Run rende 9 004,91. Convém medir tempos de viagem, perdas e frequência dos alertas antes de voltar a alterar preços.

### Reproduzir sem Unreal

Em Developer PowerShell x64 com MSVC, a partir da raiz. Mantém as asserções ativas. As sementes de N1 a N4 são 1220, 1221, 1222 e 1254. A comparação por perfil usa 1283–1289. Cada programa deve terminar com `PASS`. Nos perfis, `PASS` confirma a contabilidade e as regras. Consulta `before` e `after` para saber se cada média está na meta.

```powershell
$raiz = (Get-Location).Path
$destino = New-Item -ItemType Directory -Path "output/loot-bahia/sim-$([guid]::NewGuid())"
$antesTemp, $antesTmp = $env:TEMP, $env:TMP
Push-Location $destino.FullName
try {
    $env:TEMP = $env:TMP = $destino.FullName
    foreach ($sufixo in '', '_two', '_three', '_four', '_roles') {
        $nome = "heist_economy$sufixo"
        cl /nologo /std:c++20 /EHsc /utf-8 /O2 "$raiz/Tests/$nome.cpp"
        if ($LASTEXITCODE) { throw "Falhou a compilação de $nome" }
        & ".\$nome.exe" | Tee-Object -FilePath "$nome.log"
        if ($LASTEXITCODE) { throw "Falhou o ensaio $nome" }
    }
} finally {
    $env:TEMP, $env:TMP = $antesTemp, $antesTmp
    Pop-Location
}
```

## Comércio anterior

As secções até «Economia prevista» preservam a referência do comércio anterior. Os dois balcões com entrega automática, o prazo de 60 s e os comandos antigos não descrevem os assaltos atuais. Para ensaios no motor, usa os [comandos em Development](Assaltos.md#ensaios-de-referência).

**Referência do projeto.** [Saque e venda](#saque-e-venda) · [Preços e capacidade](#catálogo) · [Arte e capturas](#arte-e-capturas) · [Persistência e ensaios](#persistência-e-ensaios)

## Regras aprovadas

O saque de um assalto só rende créditos quando o vendes. O equipamento compra-se na Casa da Maré e fica associado ao jogador, mesmo que morra. Só o saque pode passar de mão em mão. As mochilas aumentam a capacidade e não são opções de personalização. Não há equipamento espalhado pelo mapa.

A visita começa com o equipamento do teu cofre. Um jogador novo tem dois bolsos e zero créditos. As três profissões partilham as compras do perfil local. Abre o mapa com **M** para ver os quatro pontos de comércio. O verde indica a loja, o coral assinala os dois assaltos e o dourado assinala a venda.

## A primeira mochila

1. Entra na Bahia como ladrão. A seda e o relógio rendem 1 400 créditos em duas visitas. Também podes juntar saldo com detenções ou entregas.
2. Permanece a pé durante dois segundos na faixa marcada do cais de carga ou junto ao balcão lateral. O anfitrião fica na cidade e o cliente regressa à base.
3. Na próxima visita encontra a **Casa da Maré** em frente à garagem de Poente. Aproxima-te do balcão verde e usa **E**. Escolhe a Bica e confirma a compra. O saldo desce 1 200 créditos e os dois espaços passam a quatro. A mochila acompanha a personagem.
4. Consulta a carga com **B**. Podes usar artigos de consumo. Na loja, as **setas** e a roda do rato percorrem as peças, **Tab** e **Shift+Tab** mudam de categoria e **Enter** confirma. **Backspace** guarda um artigo na reserva ou desequipa a peça. **Esc** fecha. Podes também clicar no artigo e na ação.

## Saque e venda

| Origem | Carga | Espaços | Venda no cais |
| --- | --- | ---: | ---: |
| Retrosaria | Seda | 1 | 450 cr |
| Ourivesaria | Relógio | 2 | 950 cr |

Usa **E** ao balcão de uma loja assaltável com o perfil de ladrão. O servidor só atribui a mercadoria se couber. O assalto marca o jogador como procurado e esgota o balcão por 60 segundos para toda a cidade. Um relógio e seda juntos ocupam três espaços e valem 1 400 créditos. A Bica consegue transportar ambos e uma Conserva.

Sem mala na mão, **G** larga a mercadoria. Se o jogador cair a pé, a mercadoria pode ficar numa caixa por dois minutos. Outro ladrão pode usar **E** para recolher o que couber. A detenção apreende o saque. **Home** abandona a visita sem depósito. Nenhuma destas ações retira as compras. A mala amarela continua a usar as regras próprias do banco, incluindo a bagageira. Não há itens espalhados pelo mapa nem receitas de fabrico.

## Catálogo

| Mochila | Espaços totais | Compra |
| --- | ---: | ---: |
| Common (`Bica`) | 4 | 1 200 cr |
| Uncommon (`Vazante`) | 5 | 5 000 cr |
| Rare (`Giro`) | 6 | 9 000 cr |
| Epic (`Mareta`) | 8 | 15 000 cr |
| Legendary (`Calafate`) | 5 | 40 000 cr |

Os consumíveis iguais empilham e cada pilha ocupa o espaço de uma unidade, tanto na grelha como na carga: 5 placas, 5 caixas de comprimidos, 3 kits médicos (Posto), 3 kits de reparação (Estiva) e 10 doses de cocaína. A seringa e os restantes artigos não empilham. Podes levar até 10 unidades de cada consumível.

Desde 19 de dezembro de 2026, os cinco níveis são a mesma mala, a [Duffel bag](../Assets/Equipamento/Mochilas/Duffel/README.md), e distinguem-se pela cor da raridade. Os preços, os espaços e os identificadores são os de sempre. Os modelos antigos saíram do jogo.

A primeira pilha de Estivas ocupa só um espaço na Legendary. O Lota acrescenta um à capacidade de qualquer conjunto. Se a carga exceder a capacidade da nova combinação, a troca fica bloqueada. Guarda artigos no balcão ou vende o saque. Uma peça comprada volta a ser equipada sem novo pagamento. Levantar uma unidade na reserva tem prioridade sobre adquirir outra.

Os valores de 5 000, 15 000 e 40 000, Bica, Giro, os assaltos a lojas e os restantes preços são valores iniciais para testar no Shadyport. A tabela usada pelo servidor está em [ShadyportTradeRules.h](../Source/Shadyport/Gameplay/ShadyportTradeRules.h).

| Categoria | Artigos e preços em créditos |
| --- | --- |
| Coletes | Lota 4 000 · Barra 7 500 · Turno 10 000 · Vigia 15 000 · Ribeira 40 000 |
| Utilitários | Escuta 2 700 · Norteiro 12 000 · Estiva 750 |
| Consumíveis | Fonte 50 · Conserva 125 · Posto 350 · Meia-noite 180 · Placa 180 |

### Proteção dos coletes

Todos os coletes dão até 100 pontos de proteção, separados da vida. A raridade determina quantas aplicações precisas de completar para encher um colete vazio. A mesma placa serve em todos os modelos e cada pilha de até cinco ocupa um espaço de carga.

| Raridade | Colete | Placas | Custo para encher |
| --- | --- | ---: | ---: |
| Comum | Lota e Barra | 4 | 720 |
| Raro | Turno | 3 | 540 |
| Épico | Vigia | 2 | 360 |
| Lendário | Ribeira | 1 | 180 |

Na Casa da Maré, equipa o colete e compra placas em **Consumíveis**. Abre o inventário com **B** e atribui uma placa à barra rápida. Um toque na tecla desse número começa logo a aplicação, sem clicar. O mesmo vale para os outros consumíveis. A seringa usa-se em knock, ao manter Interagir, mesmo que esteja só no inventário. A aplicação demora dois segundos, mesmo em movimento ou com a Mareta cheia. Se tiveres pouco espaço, podes comprar e aplicar uma de cada vez.

Cada aplicação completa o próximo segmento. O Turno passa por 33, 67 e 100 pontos. Se tiveres 60 pontos, a próxima placa leva-te aos 67. O dano consome primeiro a proteção e o excesso desconta na vida. Se a aplicação for interrompida ou o colete já estiver cheio, conservas a placa. Ao renascer ou trocar de colete, recomeças sem proteção.

O preço de 180 créditos é um valor inicial de teste. A [Bastilha](../Assets/Equipamento/Bastilha/HANDOFF.md) é o modelo aprovado para o artigo **Placa balística**. Todas as raridades usam o mesmo artigo, ícone e modelo.

O HUD Cápsula mostra a proteção acima da vida, com a mesma largura. Cada colete divide a barra no número de segmentos indicado na tabela. O preenchimento ciano avança durante dois segundos. A proteção só entra em vigor quando o servidor confirma a aplicação. O dano desconta de imediato e a zona perdida mostra uma fratura vermelha durante 0,6 segundos.

O equipamento fica associado ao jogador. Os artigos de uso único saem da carga quando o uso termina com sucesso. A Estiva exige que fiques parado e com os pés no chão. Atribui o kit ao slot 3 ou 4 da barra rápida, fecha o inventário e prime a tecla desse slot junto ao carro. Se começares a andar ou te afastares mais de 1,8 m da carroçaria, a reparação é interrompida e conservas o kit. O dano recebido interrompe a aplicação. Para vestir coletes abaixo de épico, fica parado. Ao vestir Vigia ou Ribeira podes andar junto ao balcão. As regras gerais de regeneração do jogo mantêm-se. O café dá mais 8% de velocidade a correr durante 15 segundos. O Norteiro indica o cais de carga e a Estiva repara um carro danificado e parado, antes do regresso à garagem.

**Limites desta fase.** As cinco mochilas usam as malhas aprovadas. A aquisição e a carga dos restantes artigos são funcionais. Ainda faltam a apresentação dos coletes no corpo, os grupos privados e a voz do Escuta, o sinal do Ribeira, a flutuação do Barra e a proteção rodoviária do Vigia. Estes efeitos aparecem identificados na loja. A regra antiga de uma Vazante a boiar como loot foi retirada. Facho e Volta permanecem fora da venda.

## Arte e capturas

As regras e os preços atuais estão nesta página. Os estudos guardam a evolução das ideias, incluindo hipóteses entretanto descartadas.

| Revisão | Decisão | Materiais |
| --- | --- | --- |
| [01 · Coleção](Identidade/Equipamento.md) | Identidade visual aprovada para as 20 peças. | [Vista de conjunto](../Assets/Equipamento/Colecao.png) |
| [02 · Utilização](Identidade/Equipamento-02.md) | Revisão dos efeitos e do acabamento da Dobra. | [Ver a ligadura](../Assets/Equipamento/Revisao-02/index.html#penso) |
| [03 · Mochilas](Identidade/Equipamento-03.md) | Cinco mochilas aprovadas. A loja tem 18 artigos. Facho e Volta ficam em reserva. | [Galeria](../Assets/Equipamento/Revisao-03/index.html#mareta) · [Inventário CSV](../Assets/Equipamento/Revisao-03/inventario.csv) · [Kit original](../Assets/Equipamento/Revisao-03/kit.zip) |

**No jogo** · [Mapa](Economia/Mapa.png) · [Fachada da Casa da Maré](Economia/Fachada.png) · [Loja](Economia/Loja.png) · [Carga](Economia/Carga.png) · [Recibo](Economia/Recibo.png)

**Mochilas antigas, retiradas a 19 de dezembro de 2026** · [Bica](Economia/Bica.png) · [Vazante](Economia/Vazante.png) · [Giro](Economia/Giro.png) · [Mareta](Economia/Mareta.png) · [Calafate](Economia/Calafate.png)

O [guia do jogador](Economia/Guia.md) e o [arquivo da entrega](Historico/FUGA-Economia-2026-12-12.zip) registam a versão de 12 de dezembro de 2026. O [importador do Unreal](../Tools/import_equipamento.py) lê o kit da revisão 03 guardado neste projeto.

## Questão em aberto

Quantas extrações bem-sucedidas deve exigir cada melhoria? A primeira Bica custa o equivalente a uma mala do banco. Para avaliar o salto até à Vazante, convém medir quantas visitas demora a juntar 5 000 créditos depois de pagar os consumíveis e contar também as visitas em que se perdeu o saque. Os preços atuais mantêm-se até revermos esses resultados.

## Persistência e ensaios

Cada visita lê uma vez o perfil do cofre local. O servidor valida o balcão, o perfil, os preços, a capacidade, a aplicação dos artigos e a permanência no cais. A base grava o extrato recebido pelo canal do dono e recusa substituir um ficheiro que mudou noutra janela. O formato aceita o cofre original com quatro campos. As compras acrescentam propriedade, mochila, colete, carga e reserva. A conta inicial depende do ficheiro local. Uma economia pública requer ainda autenticação e armazenamento fora do PC do jogador.

Registo histórico dos testes em Unreal 5.9 DebugGame. Os comandos abaixo estão arquivados. Usam perfis descartáveis, posicionamento controlado e comandos do jogo. A queda é induzida no servidor de teste.

```powershell
Tests/check.ps1
python -B Tests/economia_solo.py --capture output/economia/solo
python -B Tests/economia.py --port 18842 --capture output/economia/rede
python -B Tests/mochilas.py --port 18843 --capture output/economia/modelos
python -B Tests/baia_aberta.py --port 18844
python -B Tests/placas_rede.py --port 18845
```

O ensaio das placas usa três máquinas: servidor, ladrão e um segundo jogador que observa. Compra e aplica placas nos cinco coletes, troca de câmara com **Z** a meio de cada gesto e interrompe a aplicação com dano na vida, dano na proteção e eliminação. Confirma nos dois ecrãs a Bastilha na mão, a entrada no colete, a barra Cápsula e a conservação da placa. Com `--capture output/<pasta>` guarda as duas vistas. `Tests/plate_interrupt.py --consumables` repete a interrupção a solo e `Tests/PlatePose.ps1` verifica as poses. As duas faixas azuis ficam viradas para fora. O dono vê a fita com pesponto em X.

## Economia prevista

**Especificação de 19 de dezembro de 2026, pendente de integração.** Os valores seguintes aplicam-se ao [novo percurso](BaiaAberta.md#percurso-previsto). Os preços iniciais e as hipóteses de equilíbrio seguem o [plano do percurso](Futuro/Prompt-Lobby-Loja-BlackMarket.md#pontos-assumidos).

### A primeira compra

Um perfil novo recebe **10 000 créditos uma vez** e uma bolsa vermelha vazia. Começas sem armas, utilitários ou consumíveis. Fala com Ksum Nole na Porta Sul para receberes o Bica gratuito e abrires a loja legal. Uma PX9-S verde e uma pilha de munições do calibre certo deixam-te com **8 300 créditos**. Confirma o espaço antes de comprar. Se o saldo ou o espaço forem insuficientes, conservas o dinheiro e a carga.

Sem casa, só tens o que transportas. No mapa-mundo, confirma a compra da casa por **100 000 créditos**. O preço só se cobra uma vez. Passas a ter 60 células de arrumação em duas grelhas de 30 e acesso ao mercado negro pelo computador. Podes mandar as compras para a arrumação ou levá-las contigo.

### Venda no novo percurso

Na Bahia não há lojas para comprar. Como bandido, usa **E** na retrosaria ou na ourivesaria. O servidor só entrega o que couber. O primeiro crime torna-te procurado. A máscara por si só não dá o alerta.

| Origem | Carga | Espaços | Venda no cais |
| --- | --- | ---: | ---: |
| Retrosaria | Seda | 1 | 450 cr |
| Ourivesaria | Relógio | 2 | 950 cr |

Fica dois segundos a pé na zona de venda do cais. Uma seda e um relógio rendem 1 400 créditos. Mesmo de mãos vazias, sais pelo cais e escolhes o destino no mapa-mundo. A outra fonte de rendimento é o [serviço policial](BaiaAberta.md#serviço-policial).

#### Sorteio dos recipientes

Esta proposta de sorteio genérico não se aplica aos 37 locais de assalto. Cada um usa a tabela do seu nível.

Quando cria um recipiente do cenário, o servidor faz até 16 tentativas. Estes valores provisórios de `ShadyportFieldGrid::LootRarity` aplicam-se a cada tentativa. A frequência observada nos objetos recolhidos depende também do espaço.

| Raridade | Casos em 10 000 | Probabilidade |
| --- | ---: | ---: |
| Verde | 7 500 | 75% |
| Azul | 1 900 | 19% |
| Roxa | 550 | 5,5% |
| Vermelha | 45 | 0,45% |
| Dourada | 5 | 0,05% |

Escolhida a raridade, todos os tipos dessa cor que couberem têm a mesma probabilidade. Se nenhum couber, a tentativa termina sem objeto. Entram os artigos do catálogo de Bica a Seringa, seda, relógio e a bolsa vermelha, única peça vermelha. Ficam de fora as armas, munições, utilitários e bolsas roxa e dourada.

### Catálogo das duas lojas

A loja legal vende armas, mochilas e coletes verdes e azuis. O mercado negro vende os roxos, vermelhos e dourados. O cinzento passa a verde, incluindo nos dados recebidos com raridade zero. A mudança não altera o dano.

| Arma · créditos | Verde | Azul | Roxo | Vermelho | Dourado |
| --- | ---: | ---: | ---: | ---: | ---: |
| PX9-S | 1 500 | 3 000 | 6 000 | 12 000 | 24 000 |
| Desert Hawk | 2 000 | 4 000 | 8 000 | 16 000 | 32 000 |
| MX7, VX-9 | 3 500 | 7 000 | 14 000 | 28 000 | 56 000 |
| R-880, GR-12 | 4 000 | 8 000 | 16 000 | 32 000 | 64 000 |
| MK4-A, KA-47 | — | — | 18 000 | 36 000 | 72 000 |
| AWX | — | — | — | 50 000 | 100 000 |

A tabela reserva preços para a Desert Hawk. A loja só pode oferecê-la quando existir em `Estaleiro::Designs`.

| Artigo · créditos | Loja legal | Mercado negro |
| --- | ---: | ---: |
| Munições, pilha completa | 200 | — |
| Fonte / Conserva / Escuta | 50 / 125 / 2 700 | — |
| Placa balística | 180 | 126 |
| Kit médico (Posto) | 350 | 245 |
| Kit de reparação (Estiva, azul) | 750 | 525 |
| Cocaína / seringa / Norteiro | — | 180 / 25 000 / 12 000 |
| Granada ou outro utilitário, por unidade | — | 1 500 |
| Bolsa dourada | — | 25 000 |

O desconto de 30% nos quatro artigos comuns às duas lojas calcula-se sobre o [preço legal](../Source/Shadyport/Gameplay/ShadyportTradeRules.h). O cálculo em créditos inteiros descarta a fração. O mercado negro tem catálogo fixo.

| Raridade | Mochila · identificador e preço | Colete e preço |
| --- | --- | --- |
| Verde | Bica 1 200 · Vazante 5 000 | Lota 4 000 · Barra 7 500 |
| Azul | Giro 9 000 | Turno 10 000 |
| Roxa | Mareta 15 000 | Vigia 15 000 |
| Dourada | Calafate 40 000 | Ribeira 40 000 |

As mochilas usam a [Duffel bag](../Assets/Equipamento/Mochilas/Duffel/README.md). O identificador Bica da mochila é independente do carro gratuito.

### Bolsa protegida

A bolsa equipada e o conteúdo ficam contigo mesmo em caso de morte ou detenção. O servidor verifica os espaços, os básicos e os pontos ao mover, juntar pilhas ou mudar de bolsa. Uma troca recusada deixa tudo no lugar.

| Bolsa | Espaços totais | Máximo de básicos | Pontos | Exemplo além dos básicos |
| --- | ---: | ---: | ---: | --- |
| Roxa, fora do saque | 2 | 2 | 0 | Nada |
| Vermelha inicial | 4 | 2 | 2 | Dois azuis ou um roxo |
| Dourada | 6 | 2 | 4 | Quatro azuis, dois roxos, um roxo e dois azuis ou um dourado |

- **Verde** ocupa um dos dois espaços de básicos. Aceita placas, comprimidos, Fonte, Conserva e munições de qualquer calibre. Os pontos livres não permitem um terceiro básico.
- **Azul** custa um ponto por kit médico ou de reparação. Cada kit ocupa uma célula na bolsa e duas na mochila.
- **Roxo** custa dois pontos por pilha de cocaína. **Vermelho** custaria três, mas ainda não há consumíveis vermelhos. **Dourado** custa quatro pela seringa.
- Cada pilha conta uma vez. Cabem até cinco placas ou caixas de comprimidos, três kits do mesmo tipo ou dez doses de cocaína por pilha. Dinheiro, seda, restante saque, armas, utilitários, Escuta e Norteiro ficam de fora.

Usa os consumíveis pela barra rápida, recarrega ou usa a seringa em knock diretamente da bolsa. A recarga gasta munições do calibre certo em todos os modos, incluindo na TestZone.

### Fim da visita

| Situação | Resultado |
| --- | --- |
| Cais | Vendes o saque e levas o resto da carga para o mapa-mundo. |
| Morte | Perdes a carga e o equipamento, mesmo os comprados. Os outros podem recolher os objetos na caixa uma única vez. Entrar em knock ainda não causa perda. |
| Abandono ou jogo fechado na Bahia | Aplicam-se as perdas da morte. Regressas à casa ou, sem casa, ao lobby. |
| Detenção | Conservas a bolsa, os consumíveis legais que couberem e a mochila e o colete verdes ou azuis. Sem mochila, só tens os bolsos para esses consumíveis. A polícia apreende armas de qualquer cor, munições fora da bolsa, utilitários, saque e artigos exclusivos do mercado negro. |
| Falha de ligação com o jogo aberto | Recuperas o estado da entrada. |

O saldo da conta, a casa, a arrumação e a bolsa equipada com o seu conteúdo estão protegidos. As notas recolhidas na cidade continuam em risco até à venda.

### Novo perfil e ensaios

O perfil local versionado guarda saldo, reputação, tempo de serviço por pagar, posse da casa, chegada vista, inventário, equipamento, atalhos, bolsa e arrumação com quantidades, raridades e posições. A substituição do ficheiro é atómica. O perfil antigo é descartado sem migração. Um ficheiro danificado dá origem a um perfil novo. Preservam-se definições, teclas, mira e guilda.

Antes de viajar, grava-se a marca de visita à Bahia. O servidor decide o resultado e o cliente grava-o e limpa a marca. Encontrá-la no arranque seguinte significa abandono. A TestZone e as salas Alpha-Tester não gravam no perfil.

Em Development, testa uma compra sem saldo e outra sem espaço, confirma o saldo após venda e reinicia depois de comprar para a arrumação. Com dois clientes, verifica a caixa da morte, a proteção da bolsa e a ausência de duplicados após reiniciar. Compara ainda a detenção, o fecho do jogo e a perda de ligação. São critérios de verificação, sem aprovação implícita.
