# Movement 12

Only Pack still plays from this bank: on 22 December 2026 the footsteps moved to [Movement 13](../Movement13/README.md), which also has the mixer test, and on 23 December 2026 Equip moved to [Weapon swap](../WeaponSwap/README.md).

Selection approved on 14 December 2026. The folder contains 64 local mono 16-bit PCM signals at 24 kHz. Each gesture has four variants per floor. Hard means hard floor and Sand means sand.

| Gesture | Take | Duration | Route gain |
| --- | --- | --- | --- |
| Walk | Lastro | 230 ms | 0.18 |
| Run | Lastro | 200 ms | 0.24 |
| Crouch | Lastro | 240 ms | 0.09 |
| Jump | Lastro | 340 ms | 0.44 |
| Land | Lastro | 440 ms | 0.52 to 0.72 |
| Equip | Mola limpa | 360 ms | 0.68 |
| Pack | ElevenLabs, replaced on 24 December 2026 | 446 to 495 ms | 0.27 |
| Stop | Mola limpa | 270 ms | 0.18 |

The gains apply outside the WAVs. In Equip, the cut occupies the 160–260 ms interval from the trigger. In Stop, the closure comes before the final footfall at 164 ms. The viewer pre-roll belongs only to the demonstration.

## Origin and reproduction

Pack no longer comes from the layers below. The player chose it on 24 December 2026: one ElevenLabs take (`eleven_text_to_sound_v3`) in eight takes less than a semitone apart, 24 kHz. Import only these with `-only=M12_Pack`.

The user chose the gestures. The local editing and synthesis were done by Codex from FUGA's SupportV3/Sources.zip, including paving, dune, path and sole, and from synthesis layers of friction and resonance. The Stable Audio 3 Small SFX Base parameters are in the JSON files of Sources.zip. The selection excludes the rejected ElevenLabs takes, voices, music and archive mixes.

The SHA256SUMS file identifies the final WAVs. From the project root, run Python with Tools/Audio/import_movement12.py to check the signatures and the format. To rebuild the WAVs from the revision ZIP, add the argument --build output/audio-movimento-12/selecao.zip. The ZIP is only needed for the rebuild from layers. The script validates the signature of the selection before summing, in integers, the existing layers of each gesture with no volume matching, timing change or further trimming.

| Origin | SHA-256 |
| --- | --- |
| SupportV3/Sources.zip | d526b4f2b9c6ebb1b08efad99cf21e491fcf44bf44c5baaaad11e3b3836aa60e |
| selecao.zip | 13c83b0958ea3736f35037691071374953c7f4d5eb8bcf9e0bd97bfd987f287d |
| selecao.wav | 38c8dab49e84a59f7fcc2dcf88b930e3816966d0a53093e3c23a6c3f2c972c9f |
| selecao.json | d2e9d3470dde5e44be7ce3e2f0620e1522d7011af0fbcfd6e9540a86dbef082d |

To import, run the Unreal 5.9 PythonScript commandlet with Shadyport.uproject, -run=pythonscript and -script pointed at Tools/Audio/import_movement12.py. Use -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding. In a new run add -FugaVerifyMovimento12 to read and verify only the saved assets. The destination is /Game/Shadyport/Audio/Movement12. The importer requires PCM, FORCE_INLINE, unity volume and pitch and no looping.

The 583 680 samples of the sum of the gallery bank matched the production WAVs. After import and reopening in Unreal 5.9.0, the SoundExporterWAV export had a difference of one unit in 959 samples, within the tolerance of the Support importer. The rest matched. This check covers the assets, without measuring the output of the match mixer.

## Playback in the game

The local player hears the footfalls by the contact of the feet or by the fallback cadence. Crouching takes priority over speed. Running starts at 510 cm/s. Braking requires a recent footfall and a speed below 45 cm/s, without a jump. The backpack plays when the visible equipment changes to a backpack after the simulated walk has started. The swap keeps the equipment channel. The remaining gestures use Effects. The old banks stay available for the historical tests.

To record the eight gestures per floor, open the Menu map in UnrealEditor in game mode with rendering enabled and the arguments `-FugaWardrobe -FugaAudioProbeMovement -FugaAudioProbeVolume=60 -FugaAudioProbe=<pasta> -abslog=<pasta>/render.log`. Use an isolated folder inside output. Run `python -B Tests/test_movement13_audio.py <pasta>/render.log <pasta>/FugaAudioProbe.wav`. To observe the contacts in a match, use `-FugaFootProbe -FugaAudioProbeMovement` without giving the recording folder.
