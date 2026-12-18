# Brine · tomadas ElevenLabs (18/12/2026)

Gerador: ElevenLabs Sound Effects, modelo `eleven_text_to_sound_v3`, influência do prompt 0,3, sem loop. Conta do jogador (créditos dele). Fluxo `VAgmEbmnergT8WJxrKxP`. Uma única geração por gesto, duas tomadas cada; nenhuma repetida. Custo indicado: 2 + 2 créditos (disparo) e 1 + 1 (vazio).

| Ficheiro | Gesto | Geração | Duração pedida |
| --- | --- | --- | --- |
| `Originais/disparo_01.mp3` → `disparo_01.wav` | Disparo | n6zYPsNhJ7KKQmvkzi1n | 1,5 s |
| `Originais/disparo_02.mp3` → `disparo_02.wav` | Disparo | NbwOAdPH2O6Roi23l1sa | 1,5 s |
| `Originais/vazio_01.mp3` → `vazio_01.wav` | Disparo a vazio | hn3derP8tz4joVKqwX7m | 0,8 s |
| `Originais/vazio_02.mp3` → `vazio_02.wav` | Disparo a vazio | pUHIpVzkPGe8qMyLOIyn | 0,8 s |

**Prompt do disparo:** "Single 12-gauge pump-action shotgun shot, close-miked first-person perspective, dry outdoor harbour, sharp clear transient with a heavy short low-end body, natural tail that fades out within 0.6 seconds, no reverb wash, no echo, no music, no shell ejection, no pump action, one isolated shot only."

**Prompt do vazio:** "Pump-action shotgun dry fire: trigger pulled on an empty chamber, a single crisp metallic hammer click with a short solid steel body, very close first-person perspective, no gunshot, no pump action, no reverb, no echo, the click decays within 0.25 seconds, one isolated click only."

## Tratamento dos WAV

MP3 44,1 kHz → mono, 48 kHz (resample_poly), PCM 16 bits; silêncio inicial cortado (folga de 2 ms); pico a −1 dBFS. Edição mínima, sem EQ nem compressão:

- Disparos: um só ataque cada. A cauda grave descia a −40 dB só aos ~540 ms (02) e ~830 ms (01), com zumbido baixo até 1,3 s. Corte a 650 ms com desvanecimento cos² dos 450 aos 650 ms, para a cauda se apagar antes do primeiro contacto da bomba.
- Vazios: as tomadas traziam um segundo toque espúrio (390 ms no 01, 540 ms no 02, a −44/−48 dB). Corte a 300 ms (01) e 350 ms (02) com desvanecimento nos últimos 100 ms.

Script: `output/brine-20261218/scripts/el2wav.py` (temporário, reproduzido aqui em resumo).

## Bomba e recarga

Mantêm o Direto 06 (`03-salina.wav`, `04-salina-vazio.wav`), amostra a amostra: os contactos da Brine são os mesmos da Salina (ida e volta da bomba). Nada gerado para eles.

## Estado

**Aprovado pelo jogador a 18/12/2026: Direto em todos os gestos.** Disparo = `disparo_02.wav` tal como editado; vazio = `vazio_01.wav` tal como editado; bomba = `03-salina.wav` e recarga a vazio = `04-salina-vazio.wav` do Direto 06, sem alterações. Ainda não integrado no jogo (falta masterizar os disparos para cerca de −13,5 LUFS). As propostas Direto, Cinema, Maré, Chumbo e Cais da preview são misturas destas tomadas; o «Anterior» é o Estalo em jogo (`Lambda0_shot2_0`).
