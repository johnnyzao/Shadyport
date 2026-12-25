## Clean sounds by default

- Any sound in the game has only the main actions, with silence between them. Noise, clothing, room or extra layers only come in at the player's request. Follow the skill [shadyport-sound](../../.agents/skills/shadyport-sound/SKILL.md).

## Mandatory sound identity of the weapons

- Read and apply the [sound identity of the weapons](../../Docs/Identity/Weapon-Sound.md) before creating, reviewing or integrating any weapon sound in Shadyport. Use the approved references of that identity as the mandatory standard for timbre, dynamics and synchronisation. For reloads, use Direto 06 as the main reference and consult the archive of the complete selection to compare proposals.
- Import the approved takes from the WAV files of the identity and check the sample-by-sample match before integrating them into the game.

## Sounds in the world

- Every sound with a place in the world passes `ShadyportSfx::Direction()` as its attenuation. Without one Unreal plays it centred, with no direction on stereo or surround.
- Another player's shot is heard up to 150 m, or 75 m with a silencer (`ShadyportWeaponAudio::ShotReach`). The visual sound option uses the same reach.
- Crouched footsteps are heard only by the player who makes them, and the visual sound option does not show them to others (asked by the player on 25 December 2026). Walking reaches 12 m and running 18 m (`FShadyportFootAudio::Reach`).
- Sounds built in code from raw samples, like the car doors, hood and boot, also pass `ShadyportSfx::Route`. Without it they ignore the category volumes in Settings.
- Output follows the speaker layout set in Windows: stereo, 5.1 or 7.1. The game has no layout option of its own.
