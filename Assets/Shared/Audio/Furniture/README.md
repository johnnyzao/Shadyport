# Furniture

Drawer opening approved by the user on 22 December 2026, proposal **Direto**. One wooden slide of 0.8 s: starts at once, rolls for about half a second and fades. No knock, latch or room.

| Files | Use |
|---|---|
| `Drawer_A`, `Drawer_B` | drawer chest, one picked at random when the hold starts |

Played by `AShadyportFieldCache::SoundDrawers` at the piece, gain 0.14, full level up to 5 m and silent at 14 m. Letting go of the key early fades it out in 0.08 s. The drawers follow the sound: fast at first and easing out over the two seconds.

Rejected before: long slides, too long and noisy, and single knocks, which sounded like hitting and not opening.

## Redo

1. `python Assets/Shared/Audio/Furniture/mix.py [folder]` builds both takes from `raw/`.
2. Reimport with Tools/Audio/import_support.py and `-ShadyportFurniture`, update the hashes in the inventory and run `python Tests/test_slice_audio.py`. With `-ShadyportVerifySupport` it only verifies.

## Provenance

Generated in [ElevenLabs](https://elevenlabs.io/app/flows/YWd3K7KePC0LilWGTJ92) with eleven_text_to_sound_v3, Creator plan, with the prompt «Heavy wooden dresser drawer pulled open once, deep muffled rolling glide inside a wood cabinet, short, close-mic, dry». Confirm the rights of the plan before commercial distribution.
