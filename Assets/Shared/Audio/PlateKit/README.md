# Placa e kit médico

Sons da Palma (placa, 2,0 s) e do Ombro (kit, 5,0 e 5,5 s), de 20 de dezembro de 2026. Substituem no jogo os clipes Placa e Posto do Recorte 09, que ficam arquivados. Está integrada a proposta **Direto** até o utilizador escolher na preview `.runtime/previews/shadyport-sons-placa-kit-01`.

WAV mono, 48 kHz, 16 bits, três tomadas por duração. Cada ficheiro é o gesto completo, tocado em 2D só para o jogador local.

## Instantes

- Placa: guardar a arma 0,18 · agarrar 0,45 · enfiar 1,07 a 1,24 · pancada 1,51 · sacar 1,94 s. Seguem `GestureBeat` e `HandProgress` em ShadyportConsume.cpp.
- Kit a 5,0 s: guardar a arma 0,18 · fechos 0,84 e 0,98 · tampa 1,51 · compressa 1,71 · ombro 2,16 a 3,32 · tampa 4,06 · fechos 4,19 e 4,28 · arrumar 4,66 · sacar 4,94 s. A versão de 5,5 s estica os instantes e mantém o tom.

## Proveniência

Camadas geradas no [ElevenLabs](https://elevenlabs.io/app/flows/4tnoSEa7X8KPVgE3w81i) com eleven_text_to_sound_v3, plano Creator. As descrições estão no projeto. As tomadas usadas e a montagem estão em `Sources/`. Confirmar os direitos do plano antes de distribuição comercial.

## Trocar de proposta

Correr `python Sources/mix_plate_kit.py`, copiar as nove tomadas da proposta para esta pasta com os mesmos nomes e reimportar com Tools/Audio/import_support.py e `-ShadyportPlacaKit`. Com `-ShadyportVerifySupport` só verifica. Não é preciso compilar.
