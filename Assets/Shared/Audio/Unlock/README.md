# Unlock

Sounds of the pick and tension wrench gesture. Only the main actions: a pin, the pick that breaks and the lock that gives. The hands, the clothes and the weapon stay silent here. **The user has not heard them yet.**

| Files | Moment |
|---|---|
| `Unlock_Pin_1` to `4` | At the end of a swing of the pick, at least 0.4 s apart |
| `Unlock_Snap_1` to `3` | The pick breaks, only in waits of 3 s or more |
| `Unlock_Open_1` to `3` | The lock gives, 0.45 s before the piece opens |

Only the player who opens the piece hears them, at gain 0.14 in `ShadyportUnlock.cpp`: about −29, −23 and −21 dB in the game. No take repeats twice in a row.

## Rebuild

`python Assets/Shared/Audio/Unlock/build.py` cuts and levels the takes of `raw/`. Then run `Assets/Equipment/Lockpicks/import.ps1 sounds`, update the hashes in the [inventory](../../../../Docs/Identity/Audio-Inventory.csv) and run `python Tests/test_slice_audio.py`.

## Provenance

ElevenLabs text to sound v3, flow `K8D0iaoXdPQhwJJTdHXX`, generated on 23 December 2026, prompt influence 0.5. No sample of another game was used.

- Pin: "Lock pin set by a steel lockpick once, short small crisp metal click inside a lock cylinder, close-mic, dry"
- Snap: "Thin steel lockpick snapping in half once, short sharp brittle metal snap, close-mic, dry"
- Open: "Metal cabinet lock bolt springing open once, short solid mechanical clack, close-mic, dry"
