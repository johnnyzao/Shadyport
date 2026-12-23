# Display glass

Sounds of the elbow on the glass of a display. Only the main actions: the first blow that cracks, which only the pharmacy cabinet has, and the blow that breaks. The clothes, the arm and the robbery stay silent here. The user heard the first breaks in the game on 23 December 2026 and found at least one weak: all three were replaced by fuller, louder takes, **approved by the user the same day** on a before and after page, outside the game. Do not change them unasked.

| Files | Moment | Length |
|---|---|---:|
| `Glass_Crack_1` to `3` | First blow of a wait of 1.45 s or more, 0.92 s before the piece opens | 0.16 s |
| `Glass_Break_1` to `3` | The glass breaks, 0.42 s before the piece opens | 0.64 s |

They play at the point of the blow, for everyone near it, with the range of the drawers: full level up to 5 m, gone at 14 m. Gain 0.14 in `SoundGlass` of `ShadyportFieldCache.cpp`: about −23 dB for the crack, the level of the consumables, and −15.6 dB for the break, under a reload (−13 dB) and any shot. No take repeats twice in a row.

## Rebuild

`python Assets/Shared/Audio/Glass/build.py` cuts and levels the takes of `raw/`. Then run `Assets/Environments/Interiors/BrokenGlass/import.ps1 sounds`, update the hashes in the [inventory](../../../../Docs/Identity/Audio-Inventory.csv) and run `python Tests/test_slice_audio.py`.

## Provenance

ElevenLabs text to sound v3, flow `8lYFvlrJ9g8uHpk3SQQi`, generated on 23 December 2026, prompt influence 0.5, sixteen takes in two rounds, 8 and about 13 credits. No sample of another game was used.

- Crack: "Thick glass pane cracking once under an elbow hit, short dull knock with a sharp glass crack, close-mic, dry"
- Break 1: "Large shop display window smashed once by a hard hit, loud powerful glass shatter with a heavy low impact, close-mic, dry"
- Break 2 and 3: "Thick glass cabinet door breaking once, loud full crash of heavy glass shards, punchy, close-mic, dry"

The retired breaks had almost nothing below 2 kHz, which is why they sounded thin. Do not go back to a "bright, brittle" prompt.
