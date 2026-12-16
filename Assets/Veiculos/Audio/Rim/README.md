# Sons dos pneus furados

## Jante nua no asfalto

Ciclo que se ouve quando o pneu se desfaz e a roda anda sobre o metal. O jogo toca-o de cada lado do carro com rodas em jante.

| Ficheiro | Conteúdo |
| --- | --- |
| [RimRoll-ElevenLabs.mp3](RimRoll-ElevenLabs.mp3) | Tomada original, 5 s |
| [RimRoll.wav](RimRoll.wav) | Ciclo do jogo, mono, 48 kHz, 16 bits, 4,65 s, −20 dBFS RMS |

- **Origem.** Gerado a 16 de dezembro de 2026 no ElevenLabs com `eleven_text_to_sound_v3`, a pedido do jogador. É a segunda de quatro tomadas, geração `mkdsezKBQDExiIz8QGmg`.
- **Pedido.** «Bare steel car wheel rim rolling and grinding on rough asphalt at steady speed, harsh metallic scraping with a fast rhythmic clatter, gritty, dry, close-mic, mono, no engine, no music»
- **Escolha.** Foi feita por medição, porque tinha o nível mais estável e mais energia entre 1 e 4 kHz. O jogador aprovou o som a 16 de dezembro de 2026.
- **Edição.** Passagem a mono, corte abaixo de 70 Hz, reforço acima de 2,6 kHz, nível alisado e junção cruzada de 350 ms.

## Estouro

Toca uma vez quando o pneu passa de bom a furado, na posição da roda. As quatro variantes alternam.

| Ficheiro do jogo | Estouro | Ar |
| --- | --- | --- |
| [TyreBurst1.wav](TyreBurst1.wav) | [estouro3](TyreBurst-ElevenLabs-estouro3.mp3) | [ar1](TyreBurst-ElevenLabs-ar1.mp3) |
| [TyreBurst2.wav](TyreBurst2.wav) | [estouro1](TyreBurst-ElevenLabs-estouro1.mp3) | [ar3](TyreBurst-ElevenLabs-ar3.mp3) |
| [TyreBurst3.wav](TyreBurst3.wav) | [estouro2](TyreBurst-ElevenLabs-estouro2.mp3) | [ar2](TyreBurst-ElevenLabs-ar2.mp3) |
| [TyreBurst4.wav](TyreBurst4.wav) | [estouro4](TyreBurst-ElevenLabs-estouro4.mp3) | [ar4](TyreBurst-ElevenLabs-ar4.mp3) |

- **Origem.** Gerado a 16 de dezembro de 2026 no ElevenLabs com `eleven_text_to_sound_v3`. O jogador pediu que fosse feito com o Opus em vez do Astra 6.3.
- **Pedido do estouro.** «Single car tire blowout: one sharp explosive rubber bang with a deep punchy body, immediately followed by a fast burst of pressurized air rushing out and a short flapping of torn rubber, then silence. Starts instantly, dry, close-mic, outdoors, no gunshot, no engine, no skid, no music»
- **Pedido do ar.** «Loud violent rush of pressurized air escaping from a torn car tire, strong broadband hiss at full force from the first instant, quickly losing pressure and fading over one second, with loose rubber flapping fast in the airflow. Dry, close-mic, no bang, no explosion, no engine, no music»
- **Edição.** O ar entra 18 ms depois do estouro e perde força e agudos. O bater da borracha é uma variação de volume que abranda de 32 para 6 vezes por segundo. Mono, 48 kHz, 16 bits, 1,35 s, pico a −1,5 dB.
- **Audição.** A montagem foi verificada por medição. O jogador aprovou o som a 16 de dezembro de 2026.

## Tiro no pneu inteiro

`TyreHit1` a `TyreHit4` são os primeiros 80 ms dos impactos aprovados em [PaineisV4](../PaineisV4), `Tyre1` a `Tyre4`. Fica só a pancada na borracha, sem mudança de volume nem de timbre. O corte cai em silêncio, antes do furo e da saída do ar. Os originais mantêm-se em arquivo. A origem destes quatro é a do banco PaineisV4, não o ElevenLabs.

## Licença dos sons do ElevenLabs

A conta estava no plano gratuito quando os sons foram gerados. Os [termos dos efeitos sonoros](https://elevenlabs.io/sound-effects-terms) só permitem uso comercial se o plano o incluir, e a [tabela de preços](https://elevenlabs.io/pricing) indica a licença comercial a partir do Starter. Antes de vender ou monetizar o jogo, é preciso confirmar os direitos com o ElevenLabs ou gerar os sons de novo num plano pago. Não está confirmado se mudar de plano cobre sons já gerados.

A importação para `/Game/Shadyport/Audio/Rim` faz-se com [import_rim.py](../../../../Tools/Audio/import_rim.py).
