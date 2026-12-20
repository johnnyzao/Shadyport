# DesertHawk · som (18/12/2026)

Formato: WAV PCM 16 bits, mono, 48 kHz. Originais MP3 44,1 kHz tal como o ElevenLabs os entregou, em `Originais/`.

## Tomadas geradas (ElevenLabs, `eleven_text_to_sound_v3`, prompt influence 0.3, loop off)

| Ficheiro | Original | Prompt | Geração |
| --- | --- | --- | --- |
| `Anterior/DesertHawk_Disparo_EL_A.wav` (v1, recusada) | `Originais/disparo_a.mp3` | Single heavy .50 caliber handgun shot, close-mic, deep punchy low-end crack, short dry body, natural tail fading quickly, no echo | xoV2a4MR0co4tom5xDaJ |
| `Anterior/DesertHawk_Disparo_EL_B.wav` (v1, recusada) | `Originais/disparo_b.mp3` | (igual) | ovUwGojLSAk9NVYnuYJh |
| `DesertHawk_Vazio_EL_A.wav` | `Originais/vazio_a.mp3` | Heavy pistol dry fire, hammer falling on empty chamber, single close metallic click with short dull steel body, no echo | c7zqIgNqIf2TPYmmQVtT |
| `DesertHawk_Vazio_EL_B.wav` | `Originais/vazio_b.mp3` | (igual) | HHcsmbc2dtxVft6GrlVa |

| `DesertHawk_Disparo_EL_Deagle_A.wav` | `Originais/disparo_deagle_a.mp3` | Desert Eagle .50 AE pistol single gunshot, extremely loud sharp crack with a big mid-range bark, heavy slide snapping back with a metallic clack, close-mic, short outdoor tail | 0FSggpnQlvOJEizsHptg |
| `DesertHawk_Disparo_EL_Deagle_B.wav` | `Originais/disparo_deagle_b.mp3` | (igual) | maAuVhV4LW8AMA3d1OYp |
| `DesertHawk_Disparo_EL_Magnum_A.wav` | `Originais/disparo_magnum_a.mp3` | Powerful magnum handgun shot, violent high-pressure blast, bright snappy transient, ringing steel, punchy body, fast decay, no reverb | tuufUSQNcipdgTn6rwA7 |
| `DesertHawk_Disparo_EL_Magnum_B.wav` | `Originais/disparo_magnum_b.mp3` | (igual) | PmdUNWg3nTzNyBY57dbL |

v2 do disparo (18/12): o jogador achou que a v1 não soava a Deagle. A v1 tinha 80–89 % da energia abaixo de 200 Hz (estrondo surdo). As tomadas v2 têm 14–20 % (Deagle) e 4–11 % (Magnum) abaixo de 200 Hz, 45–52 % entre 0,5 e 3 kHz, e caem 20 dB em 0,06–0,12 s.

Flow ElevenLabs `hrgAjDg6TCs2nXp4IT7l`. Custo: v1 4 × 8,33 créditos e v2 4 × 8,33 créditos (≈ 67 créditos no total, da conta do jogador). Uma geração por gesto, duas tomadas, sem repetições.
Conversão: reamostragem 44,1 → 48 kHz (polifásica), mono, início 2 ms antes do ataque, fim a −50 dB + 20 ms de fade. Ganho unitário.

## Propostas (`Propostas/`, disparo v2 montado com `Propostas/propostas.py`; vazio v1)

| Proposta | Disparo (v2) | Vazio (v1) |
| --- | --- | --- |
| Direto | Deagle A, recortada a 0,55 s | EL B |
| Cinema | Deagle A + grave (+3 dB < 150 Hz) + 4 reflexões curtas, 0,95 s | EL B + reflexões |
| Desert Hawk | Deagle B + camada sub (EL B v1 filtrada < 110 Hz, −10 dB), 0,6 s | EL A + grave |
| Cais | Magnum B, 0,6 s (estalo da corrediça audível) | EL A |
| Trovão | Magnum A saturada, 0,5 s | EL B saturado |

Picos igualados ao Direto. As propostas v1 do disparo estão em `Anterior/` (`*_v1.wav`) e o Direto v1 aparece na preview como «Anterior (v1)».

Referência fora das cinco: disparo da PX9S (Estalo aprovado, `shot1_0` de Docs/Identidade/Impactos02).
Recarga: Direto 06 · `02-brasa.wav` sem alterações (o gesto da recarga é o da PX9S). **Aprovado pelo jogador a 18/12/2026: Cinema no disparo e no vazio**, com a recarga Direto 06. Cópias em `Aprovado/`.
