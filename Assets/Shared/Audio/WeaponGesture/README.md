# Repair, cocaine and vest with the weapon

Sounds of 20 December 2026 for the gestures that now stow and draw the weapon within the same usage time. WAV mono, 48 kHz, 16 bit. Each file is the complete gesture, played in 2D only for the local player.

No new sounds are generated. `mix_weapon_gesture.py` places the already approved sounds of each gesture (screwdriver from `Screwdriver/`, sniff from `Cocaine/`, vest from `Slice09/`) at the times of `HandProgress` in ShadyportConsume.cpp, and adds the stow and draw from `PlateKit/`. The provenance and the rights are in those folders.

## Instants

- Repair at 6.0 s: stow 0.18 · five tightenings between 1.20 and 5.00 · draw 5.94 s. The 6.5 s version follows the same clock.
- Cocaine, 3.2 s: stow 0.26 (0.40 s in total, at the pace of a weapon swap) · sniff 1.20, as before · draw 3.14 s.
- Vest, 2.0 s: stow 0.18 · pick up 0.36 · put on 0.88 · fasten 1.57 · draw 1.94 s.

If `HandProgress` changes, run `python mix_weapon_gesture.py` and reimport with Tools/Audio/import_support.py and `-ShadyportGestoArma`. With `-ShadyportVerifySupport` it only verifies.
