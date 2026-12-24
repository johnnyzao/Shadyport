# Kill cue: bone

**Retired on 24 December 2026:** the user chose the [knock and kill cues](../KnockKill/README.md). The game no longer plays this bank and the importer no longer covers it. The text below is history.

Chosen by the user on 23 December 2026 (proposal Osso) to replace the [kill grunts](../KillGrunts/README.md), which felt out of place in the game. The bullet goes in, the skull cracks about 0.1 s later, shards scatter to both sides and two small ticks close the sound as the notes fall. It follows the [bone skull animation](../../../Interface/HUD/SafeBase/README.md).

`Series13_Bone_A` and `Series13_Bone_B` alternate and are the same for every victim. Only the credited killer hears them, with the same delays and ducking as before.

This cue departs on purpose from the clean sound rule: the user asked for rich detail here. It is also the only stereo bank. The engine plays a mono wave at half volume on each side, so the gains in `ShadyportHitFeedback.cpp` are half of those used for the mono cues: 0.095 alone and 0.325 during a burst.

**Softened on 23 December 2026:** the user liked the cue in the game but asked for it lower and subtler. It is 5 dB quieter, the opening snap is softer and the top end is halved. Those two controls are `LEVEL` and the high shelf in `mix.py`.

## Redo

1. `python Assets/Shared/Audio/KillBone/mix.py [folder]` rebuilds both takes from `raw/`, at −19.1 dB.
2. Reimport with Tools/Audio/import_support.py and `-ShadyportKillBone`, update the hashes in the inventory and run `python Tests/test_slice_audio.py`.

## Provenance

Generated for Shadyport in ElevenLabs with eleven_text_to_sound_v3, influence 0.5. The low body is synthesised in `mix.py`. No sample from another game was used. Confirm the rights of the plan before commercial distribution.

| Files | Description |
|---|---|
| `snap` | Bullet punching through a thick ceramic plate, very sharp bright snap with a hard low punch, close-mic, dry |
| `bone` | Thick bone snapped once with a heavy blow, crunchy crack over a deep body thud, close-mic, dry |
| `shards` | Bone and ceramic shards bursting apart and scattering on stone, crisp crunchy detailed debris, close-mic, dry |
