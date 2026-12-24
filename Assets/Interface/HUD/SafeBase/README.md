# Base elimination and Safe

## Bone and ceramic, until 24 December 2026

Replaced by the smaller [hit marks](../HitMarks/README.md), which reuse these materials. Tools/Series13/import_safe.py now imports those instead of BoneKill.png and CeramicBreak.png.

Chosen by the player on 22 December 2026, version 4 of five, to match the weapon, ammunition and grenade icons. BoneKill.png is the elimination (bone skull, folded notes) and CeramicBreak.png is the shield break. Only the painted art changed: motion, duration, size, position, grid and sounds are those of BleedFall.png and PierceShield.png, described below, which are kept as the motion source.

Source/render.py rebuilds both files from Source/skull.png, shield.png and note.png, the rifle cutout in Assets/Equipment/Ammo/Icons2D and the motion that track.py measures in the previous atlases. Tools/Series13/import_safe.py -EstouroOnly imports them to /Game/Shadyport/Art/Clay/HUD. They have their own asset names because an open game locks the asset it has loaded.

`Shadyport.TestHitBadges <folder>` in the TestZone breaks a vest and eliminates through the regular damage path, and saves captures of both animations in slow motion.

## History and sound

**Kill cue since 24 December 2026:** the [knock and kill cues](../../../Shared/Audio/KnockKill/README.md) replace the bone cue, which had replaced the kill grunts and, before them, the Safe. It keeps the times and ducking described here for the Safe. The gains are half, because it is stereo.

Approved by the player on 20 December 2026 in the comparison of the Duna bursts, option 05. The confirmation applies to every elimination attributed by the server. Knocking down or assisting does not trigger the effect. The sequence keeps the counter and always uses Base. The five variants Series13_2 to Series13_6 are reserved for Prestige, with no unlocking by streak.

BaseSafe.png uses the Series13_1 skull and the HUD rifle bullet. The 2048 × 2048 RGBA atlas has 52 useful frames at 60 fps, in 256 × 256 cells in reading order. The pause and the fade are already included. The bullet comes in at 56 ms. The original is preserved.

BaseBurst.png preserves the first variant with notes. BaseBleed.png is the Bleed variant of Burst, approved on 20 December 2026. The six notes lose their red along with the skull between 283 and 600 ms and release one drop each. The animation is drawn at 132 × 132 HUD units with the same contact time. The version BleedFall.png, active until 22 December 2026, makes the skull follow the notes at the end, keeping the trajectories of the six notes and the drops.

PierceShield.png is the previous Break, with the perforation from proposal 03 and three fragments separated by the cracks themselves. The HUD uses 100 × 100 units, 50 cells at 60 fps and ends at 820 ms. Tools/Series13/import_safe.py imports the two active atlases and the Safe. With -EstouroOnly it updates only the images.

The isolated Safe keeps the gain 0.19 and comes in at 56 ms. With a local shot in the last 350 ms and the weapons channel active, it comes in at 110 ms with gain 0.65. The Lighthouse lowers the local Shipyard shots by 5 dB for 75 ms on impact with a 70 ms recovery. On the Safe it lowers them by 12 dB for 180 ms and recovers in 150 ms. When they coincide, only the stronger reduction applies. To compare two Duna bursts, use -ShadyportCofreBurst -ShadyportAudioProbeFarol -ShadyportAudioProbe=<pasta> -ShadyportAudioProbeVolume=100. Only the second burst includes the elimination confirmation.

The headshot uses the normal impact according to the protection. Only the crosshair distinguishes it. To measure in the TestZone, use -ShadyportHitDistanceProbe -ShadyportCofreProbe -ShadyportAudioProbe=<pasta> -ShadyportAudioProbeVolume=100. The sequence is body, protection, break, head and Safe. Compare 400 ms windows after the Lighthouse processing with the categories at 100%.

Series13_Safe.wav is the approved edit of 5.mp3, ElevenLabs Sound Effects v2, a take of 6 credits. Parameters in 5.json. Cut, filter, low boost, soft saturation and harmonics. PCM16 mono at 48 kHz, 360 ms. SHA-256 B4368E53262B4184CADD0CD5776FADB6AAA0EF4724C11A7D600B8E93D1B53D44. The shots and the impacts are played separately by the game.
