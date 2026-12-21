# VX9 · audio (study, not integrated)

All WAVs: PCM 16 bit, mono, 48 kHz.

## Approved by the player (18/12/2026): «Ferrolho em tudo»

| Gesture | File to integrate |
| --- | --- |
| Shot | `Proposals/VX9_Shot_03_Bolt.wav` (take B, 320 ms) |
| Empty shot | `VX9_Empty.wav` (empty B, 120 ms; shared by all the proposals) |
| Reload | `Proposals/VX9_Reload_03_Magazine.wav` (Direto 06 with +3.5 dB below 220 Hz from the insertion onwards; marks f4 and f14 intact) |

On integration, import these WAVs and check the sample by sample match.

## Generated in ElevenLabs (18/12/2026)

Model `eleven_text_to_sound_v3`, prompt influence 0.3, no loop. Flow `eEwJBswTZfH3Bq6oVRhO`. 2 takes per gesture, 8 credits each (32 in total). No generation was repeated. The original MP3s are in `Originals/`, with the WAV conversion next to them (PyAV, 48 kHz mono).

| File | Gesture | Prompt |
| --- | --- | --- |
| `shot_a.mp3` → `VX9_Shot_TakeA.wav` | shot | *Single shot from a suppressed 9mm submachine gun, close to the listener, first-person. Tight muffled thump with a sharp mechanical bolt clack, short dry body, no echo, no reverb, tail fades out within 0.25 seconds. One shot only, isolated, no music.* |
| `shot_b.mp3` → `VX9_Shot_TakeB.wav` | shot | the same |
| `dry_a.mp3` → `VX9_Empty_TakeA.wav` | empty shot | *Dry fire click of an empty submachine gun, close to the listener, first-person: a single crisp trigger and hammer click with a small metallic body, no shot, no echo, no reverb, tail under 0.15 seconds. One click only, isolated.* |
| `dry_b.mp3` → `VX9_Empty_TakeB.wav` | empty shot | the same |

Measurements (peak, activity at −40 dB, spectral centroid):

- **Shot A**: −7.4 dBFS, 0–297 ms, 4.8 kHz. A single attack, muffled, as the concept's suppressor calls for.
- **Shot B**: −2.2 dBFS, 0–308 ms, 5.6 kHz. Shot and bolt clack 50 ms later.
- **Empty A**: −22 dBFS, with noise up to 403 ms. **Rejected.**
- **Empty B**: −2 dBFS, 0–95 ms. **Proposed:** `VX9_Empty.wav`, cut at 120 ms.
- Reference outside the five: the **approved MX7 Ferrolho** shot (preview `shadyport-mx7-01`), with 5.75 kHz and 283 ms. By the centroid, Direto (4.8 kHz) and Abafado (2.3 kHz) are the furthest proposals. Ferrolho (5.6 kHz) and Cobalto (7.1 kHz) are close to the MX7: it is worth comparing them in bursts before choosing.

## Proposals (`Proposals/`)

Derived by local DSP (`numpy`/`scipy`), with no new generations. The source gain is kept: the volume matching is only in the preview.

| Shot | How it was made |
| --- | --- |
| 01 Direto | Take A cut at 320 ms (40 ms fade) |
| 02 Cinema | Take A, +4 dB below 180 Hz and reflections at 11, 23 and 41 ms (−13, −17 and −22 dB), 420 ms |
| 03 Ferrolho | Take B (with the bolt clack), 320 ms |
| 04 Abafado | Take A with a 2.6 kHz low-pass, 200 ms (the shortest, for a high fire rate) |
| 05 Cobalto | Body of A (3 kHz low-pass) with the first 30 ms of B in high-pass (2.5 kHz), 300 ms |
| Reference outside the five | Approved Ferrolho of the MX7 (the other SMG), only in the preview |

| Reload | How it was made |
| --- | --- |
| 01 Direto | `07-MX7.wav` from Direto 06, **byte for byte** (SHA-256 `b81573b8…85a1`, the same as in the approved manifest) |
| 02 Cinema | `Cinema/07-MX7.wav` from the selection, byte for byte |
| 03 Carregador | Direto with +3.5 dB below 220 Hz from mark 14 (insertion), for a larger AR magazine |
| 04 Seco | Direto with the tails faded to −9 dB 140 ms after each mark |
| 05 Doca | Direto with a short echo at 9 ms (−11 dB, 300 Hz to 5 kHz) |

The contact marks of Direto stay at frames 4 and 14 at 24 fps (167 and 583 ms), as on the MX7. The reload reuses the MX7 gesture, so **no new reload takes were generated**. They are only justified if pulling the charging handle becomes part of the empty reload (see `HANDOFF.md`).
