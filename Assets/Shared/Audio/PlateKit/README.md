# Plate and medic kit

Archive since 21 December 2026. The user rejected this mix for being cluttered and the game uses [Consumables](../Consumables/README.md). `Sources/` still provides the holster and draw layers of `WeaponGesture`.

Sounds of Palm (plate, 2.0 s) and Shoulder (kit, 5.0 and 5.5 s), of 20 December 2026. In the game they replace the Placa and Posto clips of Recorte 09, which are archived. The **Direto** proposal is integrated until the user chooses in the preview `.runtime/previews/shadyport-sons-placa-kit-01`.

WAV mono, 48 kHz, 16 bit, three takes per duration. Each file is the complete gesture, played in 2D only for the local player.

## Instants

- Plate: stow the weapon 0.18 · grab 0.45 · slide in 1.07 to 1.24 · pat 1.51 · draw 1.94 s. They follow `GestureBeat` and `HandProgress` in ShadyportConsume.cpp.
- Kit at 5.0 s: stow the weapon 0.18 · latches 0.84 and 0.98 · lid 1.51 · compress 1.71 · shoulder 2.16 to 3.32 · lid 4.06 · latches 4.19 and 4.28 · put away 4.66 · draw 4.94 s. The 5.5 s version stretches the instants and keeps the pitch.

## Provenance

Layers generated in [ElevenLabs](https://elevenlabs.io/app/flows/4tnoSEa7X8KPVgE3w81i) with eleven_text_to_sound_v3, Creator plan. The descriptions are in the project. The takes used and the assembly are in `Sources/`. Confirm the rights of the plan before commercial distribution.

## Change proposal

Run `python Sources/mix_plate_kit.py`, copy the nine takes of the proposal to this folder with the same names and reimport with Tools/Audio/import_support.py and `-ShadyportPlacaKit`. With `-ShadyportVerifySupport` it only verifies. There is no need to compile.
