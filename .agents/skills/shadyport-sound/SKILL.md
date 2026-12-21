---
name: shadyport-sound
description: Generate, edit, review and integrate clean Shadyport sounds with ElevenLabs, with only the main actions and silence between them. Use when creating or changing any sound effect, such as consumables, equipment, interactions, weapons, vehicles or interface, and when a sound is cluttered, noisy or too loud.
---

# Clean Shadyport sounds

**Player's rule:** a sound has only what the character is doing. Between the actions there is silence. No background noise, rustling clothes, zips, holster, room, echo or decorative layers, unless the player asks for them for that sound.

Approved reference: [medic kit, plate and pills](../../../Assets/Shared/Audio/Consumables/README.md), Direto proposal. The kit has four sounds in five seconds: open the case, take out the dressing, stick it on, close the case. The previous version, with every layer of the gesture, was rejected as cluttered.

Also read [Sound](../../../Docs/Rules/Sound.md) and [Previews and sound](../../../Docs/Rules/Previews.md). For weapons, the sound identity still rules the timbre, the dynamics and the tail of the shot. Clean means without elements foreign to the action, not cutting what belongs to the weapon.

## 1. Choose the actions

- Write the list of actions the player would recognise with eyes closed. Normally two to four. If the player listed them, use those and no others.
- Take the instant of each one from the real contact in the animation or in the code, not from the start of the movement.
- One action gives one sound. Two takes are only joined at the same instant to form a single hit, like the hand and the adhesive.
- When in doubt, remove. Different proposals change the timbre and never add sounds.

## 2. Generate in ElevenLabs

First look for a suitable take in `Assets/Shared/Audio/`. To generate, use `creative_generate_in_flow` with `node_type` `sfx`, `eleven_text_to_sound_v3`, four takes, 0.5 to 0.8 s and `prompt_influence` 0.5. It costs about one credit per take. Reuse the same `flow_id` for the whole job and use `estimate_only` if in doubt about the cost.

Describe a single physical hit, in English: object and material, action, «once», short character, «close-mic, dry».

- Worked: «Plastic toolbox lid dropped shut once, short solid hollow plastic thud, close-mic, dry».
- Failed: the same lid with «silence before and after, no latches, no rattle» and influence 0.7. The four takes came out almost mute. Avoid lists of prohibitions; silence is handled in the edit.

Read the result with `creative_get_flow_run_status`. Request at least 16 sessions at once so that the response is saved to a file, because it carries signed addresses that must not appear in the conversation. Pass that file to `fetch`. If there are unfinished takes, request the status again. Never repeat the generation.

## 3. Measure, edit and check

The [script](scripts/clean_sound.py) does everything from the project root:

```
python .agents/skills/shadyport-sound/scripts/clean_sound.py fetch ESTADO.txt output/meu-som/raw fecha="Plastic toolbox" cola="Hand slapping"
python .agents/skills/shadyport-sound/scripts/clean_sound.py measure output/meu-som/raw
python .agents/skills/shadyport-sound/scripts/clean_sound.py mix output/meu-som/receita.json output/meu-som/wav
python .agents/skills/shadyport-sound/scripts/clean_sound.py check "output/meu-som/wav/*.wav" --sounds 2 --gain 0.14
```

- `measure` refuses takes that are almost mute or noisy and warns when there are several hits. Generate again only what failed.
- `mix` cuts out each hit, puts the peak at the requested instant and leaves absolute zeros in the rest. Without `versions`, it builds Direto, Cinema, Curto, Macio and Firme.
- `check` fails if there are too many or too few sounds, a wrong format or clipping. `--sounds` is the number of actions in the list. With `--gain` it shows the volume after the game mix.

```json
{"name": "mala", "raw": "raw", "seconds": 2.0, "loudness": -20,
 "actions": [{"at": 0.50, "files": ["cola1", "cola2", "cola3"], "db": -4, "post": 0.12},
             {"at": 1.40, "files": ["fecha1", "fecha2", "fecha3"], "db": 0, "post": 0.18}]}
```

`files` has one take per variation A, B and C. `db` is the relative weight and `pre`/`post` the seconds kept before and after the peak. For a sound with noise, ambience or several layers, expressly requested by the player, make a dedicated edit and say that it departs from this rule.

## 4. Volume

Consumables and interactions sit 7 to 10 dB below shots and reloads. The game mix compresses loud sounds, so always compare after it, with `check --gain`. References on that scale: KA-47 −9.8, MK4-A −12.4, reload −13.1, plate −20, pills −21, kit −22 dB. Consumables play with gain 0.14 in ShadyportConsumeAudio.cpp.

## 5. Show and integrate

1. Show five proposals in sync with the animation, with the previous sound and a shot for comparison, following the preview rules. Start from the preview the player has already approved for the same type of sound, or say so if there is no base. Wait for the choice.
2. Copy the chosen takes to the bank in `Assets/Shared/Audio/`, with README, instants, recipe and provenance. Keep only the takes used.
3. Import with Tools/Audio/import_support.py, update `Docs/Identity/Audio-Inventory.csv` and run the audio tests. Follow Bulk before changing the game. If the open game holds the files, do not close it: tell the player or use a new bank.
4. Confirm in Unreal that the sound plays and that no resource is missing. Say what you measured and what only the player's ear can judge.
