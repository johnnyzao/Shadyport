# Dune · som · prompts e créditos

Gerado com o gerador de efeitos sonoros do ElevenLabs (MCP `elevenlabs`) a 18/12/2026 para o Shadyport.
Modelo `eleven_text_to_sound_v3`, influência do prompt 0.3, sem loop, flow `Vqhml2uEySX0yWxKR2Co`.
Os originais (MP3 44,1 kHz) estão em `Originais/`. Os masters, em WAV PCM 16 bits, mono e 48 kHz, saem de `processar_audio_dune.py`.

| Ficheiro | Geração | Créditos | Notas |
| --- | --- | --- | --- |
| `Originais/Dune_Disparo_ElevenLabs_SBZ7K4xJ1XczaCn9LkUZ.mp3` | SBZ7K4xJ1XczaCn9LkUZ (tomada A) | 50 | **Aprovada**: base do master `Dune_Disparo.wav`, com o processamento Fundição |
| `Originais/Dune_Disparo_ElevenLabs_6CoR6fMbug5b48LiepGe.mp3` | 6CoR6fMbug5b48LiepGe (tomada B) | 8 | Alternativa: decai sem segundo golpe e chega a −20 dB aos 122 ms |
| `Originais/Dune_Disparo_ElevenLabs_v1aoXnqInT242tJlfRZw.mp3` | v1aoXnqInT242tJlfRZw (tomada C) | 8 | Segundo golpe aos 60–80 ms (soa a tiro duplo), não recomendada |
| `Originais/Dune_Vazio_ElevenLabs_Z7TEsoCjf27kpl6d5olO.mp3` | Z7TEsoCjf27kpl6d5olO | 50 | **Aprovada**: base do master `Dune_Vazio.wav`, com o processamento Fundição |

As tomadas B e C foram geradas a pedido do jogador, depois de ele aumentar a subscrição. O MCP cobrou 8 créditos por tomada, com o desconto de lançamento de 50 % para efeitos sonoros indicado pelo serviço.

## Prompts (literais)

**Disparo** (as três tomadas):
> Single gunshot from a 7.62 wooden-stock assault rifle, close first-person perspective, dry outdoor recording. Sharp clear crack attack, dense punchy mid-low body with a slight wooden-steel rattle, short natural tail that fades out within 0.3 seconds. One shot only, no echo, no music, no shell casing, no ringing.

**Disparo a vazio**:
> Dry fire of an empty assault rifle: trigger pull and the hammer snapping forward on an empty chamber. A single close, short, dull metallic click with a little wooden body, clean attack, very short tail under 0.15 seconds. No gunshot, no ringing, no echo, no handling noise.

## Masters aprovados (pelo jogador a 18/12/2026)

| Ficheiro | Origem | Duração | Pico | RMS 80 ms | SHA-256 (início) |
| --- | --- | --- | --- | --- | --- |
| `Dune_Disparo.wav` | Tomada A com Fundição: banda de 380–950 Hz saturada e cauda de 0,32 s | 0,32 s (15 360 amostras) | −3,9 dBFS | −12,8 dBFS | 199eb92a2772606d |
| `Dune_Vazio.wav` | Vazio com Fundição | 0,16 s (7 680 amostras) | −6,0 dBFS | −19,8 dBFS | 02982a403678e4e8 |

Os dois masters são idênticos, byte a byte, a `disparo-fundicao-a.wav` e `vazio-fundicao.wav` da preview, que foram os ouvidos e aprovados. Estão em WAV PCM 16 bits, mono e 48 kHz e saem de `processar_audio_dune.py`.
**Recarga:** mantém-se o `06-duna.wav` do Direto 06, sem ser regenerado. O SHA-256 coincide com `Docs/Identidade/SomArmas/Direto-06.sha256`.
