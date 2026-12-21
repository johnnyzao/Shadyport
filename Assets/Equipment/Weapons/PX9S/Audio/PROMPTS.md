# PX9S · sound (ElevenLabs)

**Player's choice (18-12-2026): Direto for everything.** Final files in `Approved/`: `PX9S_Shot.wav` (take B), `PX9S_ShotEmpty.wav` (Direto synthesis) and `PX9S_Reload.wav` (Direto 06, original bytes).

ElevenLabs flow: `4MutU5ZovBXOTCMgKqhO` · model `eleven_text_to_sound_v3` · 0.5 s · prompt_influence 0.6 · loop off.
Reference heard before generating: `02-brasa.wav` from Direto 06 (reload) and the PX9S Estalo `shot1_0` (current shot).

## Suppressed shot · 18-12-2026 · 2 takes (2 credits)

> Single suppressed pistol shot, close to the listener, first-person. A muffled, dry thump with a clear short attack, followed by the crisp mechanical clack of the slide cycling about 20 ms later. Short body, natural tail fading out fully within 250 milliseconds. No echo, no reverb room, no music, no ringing metallic tone, no second shot.

| Take | Generation | Original | WAV (48 kHz, 16 bit, mono, peak −6 dBFS, attack at 1 ms) | Reading |
| --- | --- | --- | --- | --- |
| A | `KTntsVZRCyT7QLF6CngQ` | `Originals/PX9S_Shot_EL_A.mp3` | `PX9S_Shot_EL_A.wav` (480 ms, −25.5 LUFS) | Initial snap, muffled thump 20–40 ms, bolt 50–70 ms. Long low body, −38 dB at 230 ms. |
| B | `Owh6I0ZgNXvYhODbWkKn` | `Originals/PX9S_Shot_EL_B.mp3` | `PX9S_Shot_EL_B.wav` (464 ms, −26.6 LUFS) | Drier: attack 10 ms, muffled thump 20–30 ms, bolt 50–60 ms, below −45 dB at 150 ms. Stray tick at ~120 ms (cut in the proposals). |

The bolt arrives at ~50 ms in both, and not at the 20 ms requested. In the animation, the slide moves back with the click, at 50 ms.

The first attempt (earlier the same day) returned «Free generations are busy… Nothing was charged» and was not repeated in that turn. It was repeated after the player upgraded the subscription.

## Empty shot · Direto synthesis approved (no ElevenLabs take)

> Pistol dry fire on an empty chamber, close to the listener: a single short trigger pull ending in one small, firm hammer click of polymer and steel. Clear attack, very short body, silence after. No gunshot, no echo, no reverb, no rattling, no repeated clicks, no high pitched ringing.

The player approved the Direto synthesis (`Approved/PX9S_ShotEmpty.wav`, hammer click at 45 ms). The prompt is kept for a future take, only if requested.

## Reload

It keeps Direto 06 (`02-brasa.wav`, marks at 208 and 667 ms). It is not generated.

## Preview proposals

`build_sound_preview.py` (run from the Shadyport root) writes `.runtime/previews/shadyport-px9s-01/som/`:
Direto = B dry; Cinema = A with short reflections; Polpa = B with low end; Trinco = B with the metal of the bolt; Camurça = A soft and short.
`Provisional/` holds the old syntheses of the shot, for history only. Nothing is integrated in the game yet. The integration is up to the orchestrator.
