# Knock and kill cues

Chosen by the user on 24 December 2026 (proposal 5c). The knock cue is new. The kill cue replaces the [bone cue](../KillBone/README.md).

| Files | Heard by | When |
|---|---|---|
| `Series13_Knock_A`, `Series13_Knock_B` | The player who knocks | The victim goes down and can still be revived |
| `Series13_Kill_A`, `Series13_Kill_B` | The player credited with the kill | The victim is out |

Both takes of each cue alternate. Every player is knocked before the elimination, so a normal kill plays one cue and then the other. When a knocked victim is finished by someone else or bleeds out, the kill cue still goes to whoever knocked.

**Knock:** a full hit, a second one about 0.12 s later, a fast cut and small casings falling. **Kill:** two quick cracks, a dark low tail and a closing tick at about 0.5 s.

The bank is stereo and rich on purpose, at the user's request. The engine plays a mono wave at half volume on each side, so the gains in `ShadyportHitFeedback.cpp` are half of those of a mono cue: 0.095 alone and 0.325 during a burst, the same as the bone cue.

**Rejected on the way:** muffled hits, a synthesised falling kick (it sounded like a drum) and full scenes without a clear rhythm. Do not synthesise the body of these cues.

## Redo

The four WAVs are the masters, at 48 kHz, 1.3 s and −19.1 dB. They were mixed by hand from `raw/`, up to three layers per hit, so there is no script that rebuilds them. After replacing one, import with Tools/Audio/import_support.py and `-ShadyportKnockKill`, update the hashes in the inventory and run `python Tests/test_slice_audio.py`.

## Provenance

Every layer was generated for Shadyport in ElevenLabs with eleven_text_to_sound_v3. No sample from another game was used. Confirm the rights of the plan before commercial distribution.

| Files | Description |
|---|---|
| `body` | Flesh hit with a bone snap, clothing and gear collapsing, small metal pieces |
| `double`, `triple` | Flesh hit followed by one or two bone snaps |
| `skull`, `weight`, `crush` | Skull cracking, bone under a steel weight, plate and bone crushed together |
| `ceramic`, `plate`, `glass`, `shatter` | Ceramic armour breaking, armour plate struck, dark hit with a glassy crack, shattering crack with debris |
| `punch`, `drop`, `gavel`, `mallet`, `door`, `sub` | Punch, body on concrete, wooden gavel, padded mallet, vault door, low boom |
| `casing`, `blade`, `bolt` | Brass casings, steel blade, gun bolt |
