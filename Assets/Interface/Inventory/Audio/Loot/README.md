# Loot sounds: old slot machine

Chosen by the player on 22 December 2026 among four casino directions. Mono, 48 kHz, 16 bits.

| File | When |
|---|---|
| `Loot_Rarity0` to `Loot_Rarity5` | The reel stops on the item, Common to Legendary. Common and Uncommon climb a pentatonic scale through the drawers |
| `Loot_Reel3` to `Loot_Reel5` | At the end of the count of an Epic, Covert or Legendary item, 0.60 / 0.80 / 1.10 s. Cut when the reel stops |
| `Loot_Land` | The closed reels of a drawer touch the grid, once for all of them |
| `Loot_LandHigh` | Not used since 23 December 2026: it would tell the rarity too soon |

`build.py` is the synthesis script as it was run. It also uses short takes made with ElevenLabs Sound Effects v3 on the player's account (dial, bolt, felt, coin), which are not archived here, so it is a record and not a rebuild. Prompts and measurements are in the study notes of the same day.

In the game: `/Game/Shadyport/Audio/Loot/`, imported by `Tools/import_loot_sounds.py` and played by `FieldRevealTick` in `Source/Shadyport/UI/ShadyportFieldInventoryInput.cpp`. Closing the window silences them.
