# Damage taken

Chosen by the user on 24 December 2026: bone, vest and punch, proposals 1, 2 and 3. Every hit the player takes plays one of the three at random, never the same twice in a row. They replace the earlier `Hurt` takes and the body impact the victim also heard.

| File | Sound | Length |
|---|---|---|
| `Hurt_Bone` | Sharp snap with the punch right behind it | 61 ms |
| `Hurt_Vest` | Hit on gear, the punch lands 32 ms later | 85 ms |
| `Hurt_Punch` | Snap and punch together | 60 ms |

Each one is a single hit in two parts: a dry snap above 330 Hz and a tight low punch below 170 Hz, with almost nothing between them. That hollow and the short length keep it apart from a gunshot. The vest is 1.5 dB lower so that it covers the player's own shot no more than the bone does.

Gain 0.8 in `React_Implementation`. Other players still hear the body impact in the world. The victim does not.

**Rejected on the way:** five softer single impacts of up to 250 ms, without the snap.

## Redo

Run `python Assets/Shared/Audio/HitTaken/build.py` from the project root, import with Tools/Audio/import_support.py and `-ShadyportHitTaken`, update the hashes in the inventory and run `python Tests/test_slice_audio.py`.

## Provenance

Every take in `raw/` was generated for Shadyport in ElevenLabs with eleven_text_to_sound_v3. No sample from another game was used. Confirm the rights of the plan before commercial distribution.

| File | Description |
|---|---|
| `bone` | Celery bundle snapped inside a wet towel |
| `vest` | Hit on an armour vest |
| `punch` | Hard punch to a clothed chest |
| `thump` | Heavy body impact |
