# Loot drag

Sounds of the hand that drags a whole pile into the backpack ("Remexer", chosen by the user from three). One continuous bed while the hand is on the loot and one close when the backpack takes the last object. Nothing else is heard.

| File | Moment |
|---|---|
| `LootDrag_Notes`, `LootDrag_Gold` | From 0.33 s until the hand reaches the backpack, faded out in 0.22 s |
| `LootDrag_Notes_Close`, `LootDrag_Gold_Close` | The backpack closes on the last object. Its peak is 0.12 s into the file |

Notes play at the cash table and gold at the gold cart. Only the player who takes the loot hears them, from `Cue` in [ShadyportShelfSweep.cpp](../../../../Source/Shadyport/Visuals/Characters/ShadyportShelfSweep.cpp): gain 0.13 for the beds and 0.14 for the closes, about −30 to −23 dB and −21 dB. An interruption fades the bed in 0.15 s and the close never plays.

## Rebuild

`python Assets/Shared/Audio/LootDrag/build.py` cuts and levels the takes of `raw/`. Then run `import.ps1`, update the hashes in the [inventory](../../../../Docs/Identity/Audio-Inventory.csv) and run `python Tests/test_slice_audio.py`.

## Provenance

ElevenLabs text to sound, flow `0zlCthH9ERXAvDPkrJKe`, generated on 23 December 2026. No sample of another game was used.
