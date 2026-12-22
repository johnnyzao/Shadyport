# Grenade throw, bounces and blasts

Made and approved by the user from a listening mix on 22 December 2026 for the new throw, described in [Open bay](../../../../../Docs/OpenBay.md). One physical action per sound and silence otherwise. The game picks one take at random; the cue table is `Cues` in ShadyportCaldera.cpp and, while a package is missing, the earlier single sound plays.

| Files | Heard when | Level after the game mix |
|---|---|---|
| `S_Pin_1..3` | the arm is pulled back | −21 dB |
| `S_Throw_1..3` | the grenade leaves the hand | −20 dB |
| `S_Tremor_Bounce_1..3` | cast iron hits a surface | −15 to −17 dB |
| `S_Glare_Bounce_1..3` | steel tube hits a surface | −16 dB |
| `S_Mist_Bounce_1..3` | tin canister hits a surface | −16 dB |
| `S_Kelp_Bounce_1..3` | aluminium can hits a surface | −16 to −17 dB |
| `S_Tremor_1..3` | blast | −9 to −11 dB |
| `S_Glare_1..3` | flash bang | −8 to −10 dB |
| `S_Mist_1..2`, `S_Kelp_1..2` | the canister opens, then a hiss that dies in 7 s | −14 to −18 dB at the opening |

Levels are at the ear, before distance. On the same scale the KA-47 is −9.8 dB and a reload −13.1 dB.

## Redo

1. `python Assets/Grenades/Caldera/Audio/Throw/mix.py [cue ...]` rebuilds the WAVs from `raw/`.
2. Reimport with Tools/Audio/import_support.py and `-ShadyportGrenades`, update the hashes in the inventory and run `python Tests/test_slice_audio.py`. With `-ShadyportVerifySupport` it only verifies. If the names do not change, there is no need to compile.

## Provenance

Original effects generated in ElevenLabs with eleven_text_to_sound_v3, Creator plan, flow `VDmOYYHkXvkpquQkXzd6`, prompt influence 0.5 (0.3 for `air`). No recording from any other source was used. Confirm the rights of the plan before commercial distribution.

- `pin`: Metal safety pin pulled out of a hand grenade once, short bright steel ring click, close-mic, dry
- `air`: Quick airy whoosh, smooth hissing rush of wind passing by, high frequency air noise, no impact
- `tremorb`: Solid cast iron grenade hits concrete once, short heavy dense metal clack, close-mic, dry
- `glareb`: Small hollow steel tube bounces on concrete once, bright metallic clink with a short ring, close-mic, dry
- `mistb`: Full tin smoke canister bounces on concrete once, dull thin metal can knock, close-mic, dry
- `kelpb`: Pressurised aluminium spray can dropped on concrete once, resonant hollow metal clonk, close-mic, dry
- `tremor`: Fragmentation grenade explodes once outdoors, instant punchy blast with deep bass thump and short rumbling tail, powerful game sound effect
- `glare`: Flashbang stun grenade detonates once, very sharp loud crack bang with a quick bass punch and short airy tail, powerful game sound effect
- `mist`: Smoke grenade canister pops open once, then pressurised smoke rushes out in a steady airy hiss that slowly fades to nothing, close-mic, dry
- `kelp`: Gas valve bursts open once with a sharp pop, then thin high-pressure gas leaks in a steady sharp hiss that slowly fades to nothing, close-mic, dry
