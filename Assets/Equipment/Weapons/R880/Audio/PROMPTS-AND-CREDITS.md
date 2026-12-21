# R880 · ElevenLabs takes (18/12/2026)

Generator: ElevenLabs Sound Effects, model `eleven_text_to_sound_v3`, prompt influence 0.3, no loop. Player's account (their credits). Flow `VAgmEbmnergT8WJxrKxP`. A single generation per gesture, two takes each; none repeated. Stated cost: 2 + 2 credits (shot) and 1 + 1 (empty).

| File | Gesture | Generation | Requested duration |
| --- | --- | --- | --- |
| `Originals/shot_01.mp3` → `shot_01.wav` | Shot | n6zYPsNhJ7KKQmvkzi1n | 1.5 s |
| `Originals/shot_02.mp3` → `shot_02.wav` | Shot | NbwOAdPH2O6Roi23l1sa | 1.5 s |
| `Originals/empty_01.mp3` → `empty_01.wav` | Empty shot | hn3derP8tz4joVKqwX7m | 0.8 s |
| `Originals/empty_02.mp3` → `empty_02.wav` | Empty shot | pUHIpVzkPGe8qMyLOIyn | 0.8 s |

**Prompt for the shot:** "Single 12-gauge pump-action shotgun shot, close-miked first-person perspective, dry outdoor harbour, sharp clear transient with a heavy short low-end body, natural tail that fades out within 0.6 seconds, no reverb wash, no echo, no music, no shell ejection, no pump action, one isolated shot only."

**Prompt for the empty:** "Pump-action shotgun dry fire: trigger pulled on an empty chamber, a single crisp metallic hammer click with a short solid steel body, very close first-person perspective, no gunshot, no pump action, no reverb, no echo, the click decays within 0.25 seconds, one isolated click only."

## Treatment of the WAVs

MP3 44.1 kHz → mono, 48 kHz (resample_poly), PCM 16 bit; initial silence cut (2 ms margin); peak at −1 dBFS. Minimal editing, with no EQ or compression:

- Shots: a single attack each. The low tail only fell to −40 dB at ~540 ms (02) and ~830 ms (01), with a low hum up to 1.3 s. Cut at 650 ms with a cos² fade from 450 to 650 ms, so that the tail dies out before the first contact of the pump.
- Empties: the takes had a spurious second tap (390 ms in 01, 540 ms in 02, at −44/−48 dB). Cut at 300 ms (01) and 350 ms (02) with a fade over the last 100 ms.

Script: `output/R880-20261218/scripts/el2wav.py` (temporary, reproduced here in summary).

## Pump and reload

They keep Direto 06 (`03-R880.wav`, `04-R880-vazio.wav`), sample by sample: the contacts of the R880 are the same as those of the R880 (pump back and forth). Nothing generated for them.

## State

**Approved by the player on 18/12/2026: Direto for every gesture.** Shot = `shot_02.wav` as edited; empty = `empty_01.wav` as edited; pump = `03-R880.wav` and empty reload = `04-R880-vazio.wav` from Direto 06, unchanged. Not yet integrated in the game (the shots still need mastering to about −13.5 LUFS). The proposals Direto, Cinema, Maré, Chumbo and Cais of the preview are mixes of these takes; «Anterior» is the Estalo in the game (`Lambda0_shot2_0`).
