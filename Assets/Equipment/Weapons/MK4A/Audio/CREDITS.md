# MK4A · audio · prompts and credits

State: **approved by the player on 18/12/2026** for the shot, the empty shot and the reload. Nothing here is integrated in the game.

- **Approved shot:** `MK4A_Shot_EL04.wav` (ElevenLabs · Cheio). In the preview the player heard it with «take B» active, but Cheio has only one take: A and B play the same EL04.
- **Approved empty shot:** `MK4A_Empty_EL01.wav` (ElevenLabs, single take).
- **Approved reload:** Direto 06, `01-MK4A.wav` (SHA-256 `6badb3ef…540e`), unchanged.
- Import the approved WAV and check the match sample by sample before integrating it.

## Generated takes (ElevenLabs)

| File | Gesture | Model | Prompt (literal) | Settings | Credits | Date |
| --- | --- | --- | --- | --- | ---: | --- |
| `MK4A_Empty_EL01.mp3` (original) · `MK4A_Empty_EL01.wav` | Empty shot | `eleven_text_to_sound_v3` (Sound Effects v3) | Rifle dry fire, single hammer click on an empty chamber, close-mic, short dull metallic snap, no ringing | prompt influence 0.3 · loop off · 1 variation | 50 | 18/12/2026 |
| `MK4A_Disparo_EL01…EL04.mp3` (originals) · `MK4A_Disparo_EL01…EL04.wav` | Shot | `eleven_text_to_sound_v3` (Sound Effects v3) | Single 5.56 carbine rifle gunshot, close-mic, sharp clean crack with tight punchy body and a short natural tail that dies quickly, dry, no echo | prompt influence 0.3 · loop off · 4 variations (default) | 33.3 (4 × 8.33) | 18/12/2026 |

- ElevenLabs flow: «Shadyport MK4A SFX 1218» (generation `SrwSSrIpMJJZhyPJ1Mk4`). Original duration 0.48 s.
- The WAV is PCM 16 bit, mono, 48 kHz, converted from the MP3 without gain or normalisation. It only has the initial silence cut (2 ms margin) and an 8 ms fade at the end, with 0.301 s.
- Use follows the terms of the player's ElevenLabs account.

- Shot: same flow, node `IoY3a5z0i2MHEMeEn42m`, generations `LH9U4FWGfi3EqAKEqUwN` (EL01), `sToyGYpv1hxXPbKZysBj` (EL02), `M6ZQmXkBd5MyPeeD2atN` (EL03) and `31E03Y0rVDzrgFoojGIn` (EL04). Generated after the player upgraded the subscription. Each original is 3 s long.
- The shot WAVs are PCM 16 bit, mono, 48 kHz, without gain or normalisation. They have the initial silence cut (2 ms margin) and the tail cut at 470 ms, the duration of Estalo, with a 40 ms quadratic fade. Peaks of the originals: EL01 −1.1 dBFS, EL02 −7.1, EL03 −1.3 and EL04 −5.4.

### Not generated

The **mode switch** was refused on 18/12 («Free generations are busy», no cost) and was left to be generated. It only makes sense if the game has a mode selector. Prepared prompt: `Rifle fire selector lever flicked, single crisp detent click, close-mic, very short, no ringing`

## Reused sounds (approved, exact copy)

- **Reload · Direto 06:** `01-MK4A.wav` from `Docs/Identity/WeaponSounds/Reloads-Direct.zip`, with SHA-256 `6badb3ef…540e`, which matches `Direct-06.sha256`. The mechanism (magazine out and in, marks 6 and 20) stays the same, so there is no new reload proposal.
- **Reload · Cinema, Polpa, Trinco, Camurça and Anterior:** `01-MK4A.wav` from each folder of `Reloads-Selection.zip`, for comparison only.
- **Shot · Estalo:** `shot0_0` and `shot0_1` from `Docs/Identity/Impacts02/bank.js`.
- **Impacts:** Estalo (wall, metal, wood, glass, character) and Polpa (head, body) from the same bank. See `Docs/Identity/Impacts02/credits.txt`.

## Comparison mixes of the shot (preview)

`Cinema` is a local processing of Estalo `shot0_0` (low shelf and short reflections, in `prepare_audio.py`). Proposals 3 to 5 of the preview are the ElevenLabs takes: Seco (EL01, with EL02 as take B), Duplo (EL03) and Cheio (EL04). The mixes Cais, Ferro and Compacto were removed from the preview.
