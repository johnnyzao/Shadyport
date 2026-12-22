> Final name: **Auroch Matador**. Layers imported as `Auroch_Matador_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# Urus engine · 22 December 2026

Name **Auroch V8** and engine sound approved by the player on 22 December 2026. Nothing was imported or tested in the game yet.

Seven layers and `auroch_demo.wav` for a 4.0 litre twin-turbo V8 sports SUV: low, full and aggressive, deeper than the Lambo.

## Requests

ElevenLabs Sound Effects v3 (`eleven_text_to_sound_v3`), flow `Unq1Bb5oZe67ICFn52IO`. Two requests of four takes, 9 s each, influence 0.5, loop off. The eight takes are in `originals`.

- `start1` to `start4`: "Twin-turbo 4.0 litre V8 performance SUV cold start. Short electric starter whirr, engine catches with one deep bark, then settles into a steady low burbling V8 idle for six seconds, heavy uneven exhaust pulses, full bass, no revving. Close exhaust microphone recording, dry isolated engine only."
- `load1` to `load4`: "Twin-turbo 4.0 litre V8 performance SUV engine already running, held at constant 4000 rpm under heavy steady load, fixed pitch throughout, deep thick aggressive cross-plane V8 growl, full low end, throaty sport exhaust. No gear change, no revving. Close exhaust microphone recording, dry isolated engine only."

**Cost.** 120 credits: the service reported 15 for each of the eight takes. The estimate beforehand was 198 per request. The account balance cannot confirm the figure, because other sessions were generating at the same time.

## Editing

`python output/auroch-engine/tools/build.py` from the project root rebuilds everything, and `tools/check.py` measures it against the Lambo.

- **Torque and Exhaust.** `load1` at 1.561 times its speed, same position in both, so they stay in phase. V8 firing pulse at 290 Hz at pitch 1, which the game takes from 90 to 328 Hz. Exhaust has a 490 Hz low-pass. The sped-up take is shorter than 6.32 s, so it is extended with itself through a 180 ms crossfade.
- **Bass.** Synthesised: crank orders 2 to 6, with strengths derived from `load1` and the higher ones reduced. 81.9 Hz, tuned to match Torque at full revs.
- **Intake.** `load2` between 430 and 4900 Hz with the fixed notes flattened, because the game never changes its pitch.
- **Idle.** `start2` from 4.0 s, 56 Hz pulse, extended with itself.
- **KeyStart.** `start2`. The starter is extended at its own pitch to catch at 1.5 s, 16.5 dB below the catch. After the flare it fades into the Idle layer at the level the game uses.
- **Shift.** Synthesised 72 Hz tone, as in the existing cars, where it is 83 Hz.

Continuous layers from recordings close with a 180 ms constant power crossfade. Bass and Shift hold whole cycles.

## Measurements

WAV PCM 16 bit mono at 48 kHz, no clipping. Loop seam is the level of the 100 ms around the join.

| Layer | Length | RMS dB | Peak dB | Loop seam dB | Lambo length / RMS dB |
| --- | --- | --- | --- | --- | --- |
| Idle | 6.000 s | −22.4 | −12.7 | −22.6 | 6.000 s / −22.4 |
| KeyStart | 3.422 s | −21.2 | −5.7 | plays once | 3.422 s / −21.2 |
| Torque | 6.320 s | −16.6 | −5.6 | −16.3 | 6.320 s / −16.6 |
| Bass | 0.293 s | −13.7 | −8.1 | −13.7 | 0.287 s / −13.7 |
| Exhaust | 6.320 s | −15.4 | −5.8 | −15.1 | 6.320 s / −15.4 |
| Intake | 4.000 s | −15.9 | −4.0 | −15.9 | 4.000 s / −15.9 |
| Shift | 1.000 s | −9.0 | −6.0 | whole cycles | 1.000 s / −9.0 |

The waveform step at every join is smaller than steps found elsewhere in the same file. The spectral centre of Torque is 417 Hz, against 901 Hz on the Lambo and 444 Hz on the Apex that the Urus borrows today.

## Demo

`auroch_demo.wav`, 10.4 s, peak −3 dB: start, idle, acceleration from 4.4 s and one gear change at 7.1 s. It uses the layer gains, pitches and three-gear box of the Apex in the game code, for a listener beside the car, without road, echo, distance or the master compressor.

## Integration

The game loads `<Name>_<Layer>`, with spaces turned into underscores, so these files become `Auroch_V8_Idle`, `Auroch_V8_KeyStart` and so on once the label is `Auroch V8`. `EngineVoice` and the gearbox profile need their own entry for the car. It uses the Apex for both today.
