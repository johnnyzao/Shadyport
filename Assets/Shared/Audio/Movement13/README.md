# Movement 13

Footsteps, jump and landing, approved by the user on 22 December 2026 («Toque + mochila»): a short dry sole tap with a light backpack rustle 10 dB below it, quiet in the mix. They replace the Movement 12 footsteps. The equipment change and the backpack still play from [Movement 12](../Movement12/README.md).

120 local mono 16-bit clips at 48 kHz: six cues, two floors (Hard and Sand) and ten takes, at about -20 dB with their natural level differences.

| Cue | When | Gain |
| --- | --- | --- |
| Run | normal pace (440), below 540 cm/s | 0.040 |
| Sprint | from 540 cm/s | 0.053 |
| Crouch | crouched, softened above 1.8 kHz | 0.022 |
| Jump | take-off | 0.035 |
| Land | both feet, less gain on a short fall | 0.057 to 0.079 |
| Stop | last footfall when braking | 0.040 |

The code never repeats the previous take and shifts the pitch between -100 and +50 cents. In the simulated game mix the run sits at -33 dB, the sprint at -31 and the landing at -26, against -13 for a reload.

The user heard Run, Sprint, Jump and Land on the hard floor before integration and approved the whole bank, with Crouch, Stop and Sand, on 22 December 2026.

## Redo

1. `python Assets/Shared/Audio/Movement13/mix.py [folder]` rebuilds the clips from `raw/`.
2. Import with Tools/Audio/import_support.py and `-ShadyportFootsteps`, update the hashes in the inventory and run `python Tests/test_movement13_audio.py`. With `-ShadyportVerifySupport` it only verifies.

## Provenance

ElevenLabs sound effects, eleven_text_to_sound_v3, prompt influence 0.5, flow «Footsteps 01», Creator plan. Confirm the rights of the plan before commercial distribution.
