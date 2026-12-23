# Kill grunts

**Retired on 23 December 2026:** the user found them out of place and chose the [bone cue](../KillBone/README.md). The game no longer plays them and the importer no longer covers this bank. The text below is history.

Chosen by the user on 22 December 2026 to replace `Series13_Safe` as the kill cue: a short, dry "oof" in a retro finish. The voice follows the character that died.

| Files | Victim |
|---|---|
| `Series13_Hush_A`, `Series13_Hush_B` | Hush and any other man |
| `Series13_Raven_A`, `Series13_Raven_B` | Raven |

The two takes of each voice alternate. Only the credited killer hears the cue, with the same delay, gain and ducking as before: see [HUD sound](../../../Interface/HUD/SafeBase/README.md). The server reads the look of the victim in `AShadyportCharacter::WearsRaven` and sends it in `ConfirmOpponent`.

## Redo

1. `python Assets/Shared/Audio/KillGrunts/mix.py [folder]` rebuilds the takes from `raw/`: cut, 11 025 Hz with about 100 steps, loudness −14.1 dB, the same as `Series13_Safe`.
2. Reimport with Tools/Audio/import_support.py and `-ShadyportKillGrunts`, update the hashes in the inventory and run `python Tests/test_slice_audio.py`. With `-ShadyportVerifySupport` it only verifies.

## Provenance

Original voices designed in ElevenLabs with eleven_ttv_v4, Creator plan, saying only "Uhh! Oof! Ugh!". No sample of another game was used. Generated voice ids: `comic1` okpvvA773bxgz3B8FAAD, `comic2` ki0eZb6fVv0Dtqrr4AeI, `woman1` ZzkYHgdL3L1QI9P0QJbW, `woman3` 9lymyQLiDHdvwktT1uiF. Confirm the rights of the plan before commercial distribution.
