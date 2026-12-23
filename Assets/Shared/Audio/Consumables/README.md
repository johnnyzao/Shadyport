# Medic kit, plate, pills, vials and syringe

Clean sounds approved by the user on 21 December 2026, proposal **Direto**. Each file is the complete gesture and has only the main actions, with digital silence between them. No clothing, holster, draw, latches or room. It is the reference for the skill [shadyport-sound](../../../../.agents/skills/shadyport-sound/SKILL.md).

| Files | Duration | Actions and instants |
|---|---|---|
| `Kit_50`, `Kit_55` | 5.0 and 5.5 s | open the case 1.16 · take out the dressing 1.73 · stick it on 2.18 · close the case 4.06 s |
| `Plate_20` | 2.0 s | slide the plate in 1.22 · settle it with the hand 1.51 s |
| `Pills_20`, `Pills_25` | 2.0 and 2.5 s | open the bottle 0.59 · close 0.95 · bite 1.42 s |
| `Drink_25` | 2.5 s | ADREX and ORVEX: the teeth pull the cap 0.99 · gulp 1.66 s |
| `Syringe_40` | 4.0 s | self-revive: the needle goes in 1.66 · the plunger pushes the liquid 2.09 s |

The instants are those of the shortest versions. The others stretch the instants and keep the pitch. WAV mono, 48 kHz, 16 bit, takes A, B and C, in 2D only for the local player, with gain 0.14 in ShadyportConsumeAudio.cpp.

`Drink_25` was approved by the user on 23 December 2026, also **Direto**. It stops while a shot, a reload or a grenade takes the hand back.

`Syringe_40` was approved by the user on 23 December 2026, also **Direto**. It stops when the hold is released and resumes from the saved progress.

## Redo

`Drink_25` comes from the recipe [drink.json](drink.json) and `Syringe_40` from [syringe.json](syringe.json), with `clean_sound.py mix` of the skill. The steps below are for the others.

1. `python Assets/Shared/Audio/Consumables/mix.py output/<pasta>` assembles the five proposals (Direto, Cinema, Curto, Macio and Firme) from `raw/`.
2. Copy the takes of the proposal to this folder, with the names above.
3. Reimport with Tools/Audio/import_support.py and `-ShadyportConsumables`, update the hashes in the inventory and run `python Tests/test_slice_audio.py`. With `-ShadyportVerifySupport` it only verifies. If the names do not change, there is no need to compile.

The previous layered mix, rejected for being cluttered, is archived in [PlateKit](../PlateKit/README.md).

## Provenance

Hits generated in [ElevenLabs](https://elevenlabs.io/app/flows/jp0yaPbSoz4DPjUqy61d) with eleven_text_to_sound_v3, Creator plan. The vial comes from [this flow](https://elevenlabs.io/app/flows/dnAPDeeZvi0XpuVakwuk) and the syringe from [this one](https://elevenlabs.io/app/flows/3TMokfNh8nK9bW0QHZh3). Confirm the rights of the plan before commercial distribution.
