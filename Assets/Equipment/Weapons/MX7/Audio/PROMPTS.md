# MX7 · sound takes (ElevenLabs)

Model: `eleven_text_to_sound_v3`, one take per request (`generations_count: 1`), `duration_seconds: 1`.
Flow: `ln9CKAQemsFvqWvVFXAj` («Shadyport · MX7 · disparos 1218»). Convert each mp3 with
`python -I converter.py originals/<nome>.mp3 <nome>.wav --max <s>` (45 Hz high-pass, PCM 16 bit, mono, 48 kHz, peak −1 dBFS).
Shots `--max 0.3`, Cais `--max 0.4`, empty `--max 0.15`. The original mp3 files are in `originals/`.

The new weapon has a suppressor, so the five proposals start from a suppressed shot.
The reload **keeps Direto 06 (`07-MX7.wav`)**: the magazine comes out and goes back along the same path, with the same contacts.

| File | Proposal | Prompt | State |
| --- | --- | --- | --- |
| `shot_direct.wav` | Direto | Single suppressed submachine gun shot, close-mic, dry, tight muffled pop with crisp mechanical bolt clack, short tail, no echo | generated · `x1KzIfX1F112BZd2cIWP` · 0.30 s |
| `shot_cinema.wav` | Cinema | Single suppressed submachine gun shot, close-mic, deep low-end thump under a muffled pop, brief small room reflection, short tail | generated · `IiaRcmndTKi7fgMplml5` · 0.30 s |
| `shot_bolt.wav` | Ferrolho | Single suppressed SMG shot dominated by a fast metallic bolt cycling clack, soft muffled puff, close-mic, dry | generated · `0cj21eNAxwb3AchkQIgj` · 0.30 s |
| `shot_wharf.wav` | Cais | Single suppressed submachine gun shot outdoors by a concrete harbour wall, muffled pop with a short slapback echo | generated · `nUCkaKNUGVsRHTxxqBL0` · 0.40 s |
| `shot_pressure.wav` | Pressão | Single subsonic suppressed gunshot, soft pneumatic thud with a short air puff, no crack, close-mic, very short | generated · `7OnEtdoWdM1apJsgZjIL` · 0.30 s |
| `empty_direct.wav` | Empty shot (shared) | Empty submachine gun dry fire, single crisp trigger click with a light hammer snap, close-mic, dry, no shot | generated · `eM8wfardJBMmLgvtnQvA` · 0.15 s |

**Credits:** generated for Shadyport with the player's ElevenLabs account. Confirm the commercial licence of the plan before integrating into the game.

**Log:** 18/12/2026 09:4x — the first generation (Direto) was refused with «Free generations are busy right now»; nothing was charged.
The tool asked not to try again in the same turn, so no take was generated in this session.

18/12/2026 10:12 — after the subscription upgrade, the six takes were generated at the first attempt (1.67 credits each, ≈10 in total). No repeats.
18/12/2026 — **Player's approval:** shot **Ferrolho** (`shot_bolt.wav`) and reload **Direto 06** (`07-MX7.wav`). The other four proposals stay as archive.
18/12/2026 — Confirmed by the player («Podes avançar»): Ferrolho for the shot, `empty_direct.wav` for the empty shot and Direto 06 for the reload.
