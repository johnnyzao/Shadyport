# Motores de motas · 20 de dezembro de 2026

Em revisão. Foram ouvidas isoladamente as 14 camadas. A audição em jogo e a aprovação do jogador são etapas separadas.

## Referências mecânicas

- Wind_RS segue o [BMW R 1300 RS](https://www.press.bmwgroup.com/global/article/attachment/T0449763EN/631225#page=32), boxer bicilíndrico de 1300 cm³. Pulsação grave e válvulas presentes.
- Spark_600 segue a [Yamaha XJ6](https://global.yamaha-motor.com/news/2008/0909/xj6s.html), quatro em linha de 600 cm³. Pulsação mais cerrada e admissão mais aguda.

Os sons são interpretações geradas no ElevenLabs Sound Effects v3. Quatro pedidos com duração automática, influência de 30% e loop desligado. O saldo passou de 7218 para 6950 créditos, um consumo de 268. Os ficheiros em Originals preservam as duas primeiras variantes de cada pedido. As variantes de 8 s correspondem ao arranque, as de 5 s ao motor sob carga.

## Pedidos

Cada pedido junta a descrição da mota, uma ação e a frase de captação, separadas por um espaço.

- BMW R 1300 RS sport touring motorcycle, 1300cc flat boxer twin, heavy distinct even exhaust pulses and dry rattling valve gear, deep throaty bark.
- Yamaha XJ6 street motorcycle, 600cc inline four, silky tightly spaced pulses, smooth bright high harmonic whine and clear raspy exhaust.

Ações

- Short electric starter whirr, engine catches immediately then idles steadily for four seconds.
- Stationary engine already running held at constant 4500 rpm under steady load for five seconds, fixed pitch throughout.

Captação

- Authentic close exhaust microphone recording, dry isolated motorcycle only, no wind, no traffic.

## Edição

WAV PCM 16 bits mono a 48 kHz. Start dura 2,14 s e toca uma vez. As seis camadas contínuas por mota fecham com uma mistura de potência constante de 180 ms, exceto Shift com 120 ms.

- Arranque 2 em Start, Idle e Shift. A primeira variante já tinha o motor ligado. Shift usa o ataque do motor após pegar, para acompanhar o corte de binário.
- Carga 1 em Torque e Exhaust com a mesma posição e velocidade de leitura, com passa-baixo de 490 Hz no escape. Bass isola a pulsação inferior.
- Carga 2 em Intake, com a admissão filtrada entre 430 e 4900 Hz.
- A velocidade de leitura de Torque, Exhaust e Intake foi multiplicada por 1,55 na Wind e 2,16 na Spark antes da modulação pelo jogo. As rotações dos pedidos servem de orientação artística e não constituem medições de motores reais.

## Integração e revisão no Pátio

As 14 camadas estão importadas em /Game/Shadyport/Audio/Motores. Verificação PCM dos 14 assets PASS. Em Development a solo no Pátio da Foz, FleetEchoTest e FleetGearTest PASS.

Na audição das duas passagens de 10,41 s da mistura do Unreal, a Wind tem uma pulsação mais grave e separada. A Spark sobe com um som mais contínuo e agudo. Ambas se distinguem sobre o ambiente e perdem intensidade à medida que se afastam. As capturas incluem ambiente e começam com um ataque curto. Não permitem avaliar o arranque completo nem todas as mudanças na perspetiva do condutor.

As cópias de audição em output/bike-audio-1220/ são Wind_RS.wav e Spark_600.wav. Os originais FleetEcho_8.wav e FleetEcho_9.wav têm oito canais PCM a 48 kHz. A conversão assume a disposição habitual de 7.1, mantém as frentes e soma o centro e as duas vias envolventes de cada lado a −3 dB. O canal LFE está silencioso. Foi aplicado um ganho comum de 0,68032 às duas misturas para evitar saturação. Não houve cortes, compressão ou normalização individual.

A revisão cobre estas duas passagens a solo. Faltam a avaliação do jogador e a comparação em rede para uma aprovação global.
