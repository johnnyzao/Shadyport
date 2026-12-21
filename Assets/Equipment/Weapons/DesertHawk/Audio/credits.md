# DesertHawk · sound (18/12/2026)

Format: WAV PCM 16 bit, mono, 48 kHz. Original MP3 44.1 kHz files as delivered by ElevenLabs, in `Originals/`.

## Generated takes (ElevenLabs, `eleven_text_to_sound_v3`, prompt influence 0.3, loop off)

| File | Original | Prompt | Generation |
| --- | --- | --- | --- |
| `Previous/DesertHawk_Shot_EL_A.wav` (v1, rejected) | `Originals/shot_a.mp3` | Single heavy .50 caliber handgun shot, close-mic, deep punchy low-end crack, short dry body, natural tail fading quickly, no echo | xoV2a4MR0co4tom5xDaJ |
| `Previous/DesertHawk_Shot_EL_B.wav` (v1, rejected) | `Originals/shot_b.mp3` | (same) | ovUwGojLSAk9NVYnuYJh |
| `DesertHawk_Empty_EL_A.wav` | `Originals/empty_a.mp3` | Heavy pistol dry fire, hammer falling on empty chamber, single close metallic click with short dull steel body, no echo | c7zqIgNqIf2TPYmmQVtT |
| `DesertHawk_Empty_EL_B.wav` | `Originals/empty_b.mp3` | (same) | HHcsmbc2dtxVft6GrlVa |

| `DesertHawk_Shot_EL_Deagle_A.wav` | `Originals/shot_deagle_a.mp3` | Desert Eagle .50 AE pistol single gunshot, extremely loud sharp crack with a big mid-range bark, heavy slide snapping back with a metallic clack, close-mic, short outdoor tail | 0FSggpnQlvOJEizsHptg |
| `DesertHawk_Shot_EL_Deagle_B.wav` | `Originals/shot_deagle_b.mp3` | (same) | maAuVhV4LW8AMA3d1OYp |
| `DesertHawk_Shot_EL_Magnum_A.wav` | `Originals/shot_magnum_a.mp3` | Powerful magnum handgun shot, violent high-pressure blast, bright snappy transient, ringing steel, punchy body, fast decay, no reverb | tuufUSQNcipdgTn6rwA7 |
| `DesertHawk_Shot_EL_Magnum_B.wav` | `Originals/shot_magnum_b.mp3` | (same) | PmdUNWg3nTzNyBY57dbL |

Shot v2 (18/12): the player thought v1 did not sound like a Deagle. v1 had 80–89 % of its energy below 200 Hz (dull boom). The v2 takes have 14–20 % (Deagle) and 4–11 % (Magnum) below 200 Hz, 45–52 % between 0.5 and 3 kHz, and drop 20 dB in 0.06–0.12 s.

ElevenLabs flow `hrgAjDg6TCs2nXp4IT7l`. Cost: v1 4 × 8.33 credits and v2 4 × 8.33 credits (≈ 67 credits in total, from the player's account). One generation per gesture, two takes, no repeats.
Conversion: resampling 44.1 → 48 kHz (polyphase), mono, start 2 ms before the attack, end at −50 dB + 20 ms fade. Unity gain.

## Proposals (`Proposals/`, shot v2 assembled with `Proposals/proposals.py`; empty v1)

| Proposal | Shot (v2) | Empty (v1) |
| --- | --- | --- |
| Direto | Deagle A, trimmed at 0.55 s | EL B |
| Cinema | Deagle A + low end (+3 dB < 150 Hz) + 4 short reflections, 0.95 s | EL B + reflections |
| Desert Hawk | Deagle B + sub layer (EL B v1 filtered < 110 Hz, −10 dB), 0.6 s | EL A + low end |
| Cais | Magnum B, 0.6 s (audible slide snap) | EL A |
| Trovão | Magnum A saturated, 0.5 s | EL B saturated |

Peaks matched to Direto. The v1 shot proposals are in `Previous/` (`*_v1.wav`) and the v1 Direto appears in the preview as «Anterior (v1)».

Reference outside the five: PX9S shot (approved Estalo, `shot1_0` from Docs/Identity/Impacts02).
Reload: Direto 06 · `02-brasa.wav` unchanged (the reload gesture is the PX9S one). **Approved by the player on 18/12/2026: Cinema for the shot and the empty shot**, with the Direto 06 reload. Copies in `Approved/`.
