> Final name: **Rennard Blitz**. Layers imported as `Rennard_Blitz_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# Rennard TS engine sound (P911)

Seven layers for the game's engine mix plus a ten-second demo. The user approved the name Rennard TS and this sound on 22 December 2026. Nothing has been imported or changed in the game yet, where the car is still called Aurel TS.

Target: rear-mounted twin-turbo flat six with a hoarse, dense beat. Engine only, without wind, road, ambience or music.

## Requests and cost

ElevenLabs Sound Effects v3 (`eleven_text_to_sound_v3`), loop off, two variants per request. Three requests, the agreed maximum. No request was repeated.

| Request | Files | Duration | Prompt influence | Credits |
| --- | --- | --- | --- | --- |
| Start and idle | `start1`, `start2` | 9 s | 0.3 | 30.0 |
| Load at 4500 rpm | `load1`, `load2` | 8 s | 0.3 | 26.7 |
| Load at 6500 rpm | `howl1`, `howl2` | 8 s | 0.5 | 26.7 |
| **Total** | | | | **83.3** |

Credits are the price reported for each generation. The first two requests were estimated before generating, at 99 and 88 credits, above what was charged. The third had the same length and variants as the second and was not estimated separately. The account total rose by more in the same period and is not this job's cost.

Prompts, all original text:

- Start: "Porsche 911 Turbo S sports car, 3.8 litre twin-turbo flat six boxer, dense hoarse gravelly exhaust beat. Short electric starter whirr for one second, engine catches with one firm bark, then idles steadily for six seconds. Authentic close exhaust microphone recording, dry isolated car engine only, no wind, no traffic."
- Load at 4500: same description, then "Stationary engine already running, held at constant 4500 rpm under steady heavy load, fixed pitch throughout." and the same recording phrase.
- Load at 6500: "Porsche 911 Turbo S flat six on a dyno, engine screaming at constant 6500 rpm full throttle, loud hoarse metallic boxer howl with a clear steady musical pitch and strong harmonics, raspy sport exhaust, no change of revs. Close exhaust microphone, dry isolated engine only."

The 4500 rpm takes came out as a low rumble without a clear note, so they could not carry the acceleration. That is why the third request exists.

## Editing

`build.py` rebuilds everything from `originals/`, and `measure.py` prints the measurements. Run both from the project root.

- `howl1` and `howl2` drifted in pitch. Their playback speed was corrected so the firing note stays at 286 Hz, about 5720 rpm on a flat six.
- **Torque**: `howl2`, with the band below 235 Hz of `howl1` for the uneven beat, and more level above 1 kHz.
- **Exhaust**: same position, length and speed as Torque, low-passed at 490 Hz. The two must stay aligned.
- **Bass**: `howl1`, 85 to 330 Hz.
- **Intake**: `load1`, 700 to 4900 Hz, with its 610 Hz note removed because the game plays this layer at a fixed speed.
- **Idle**: `start1` from 3.6 s, firing note about 46 Hz (920 rpm).
- **Shift**: dense part of `start1`, 45 to 800 Hz. It is a loop, because the game shapes the hit.
- **KeyStart**: the first 1.5 s are the **approved Lambo starter motor**, slowed by 7%. Neither new start take had a usable starter whirr. The catch comes from `start2` and settles on this car's own Idle.
- Loops close with a 180 ms crossfade (120 ms on Shift), at the length with the best phase match and with gain corrected for how alike the two sides are.

## Measurements

All files are WAV PCM16 mono 48 kHz, like the Lambo.

| Layer | Duration | RMS dB | Peak dB | Lambo duration | Lambo RMS dB | Lambo peak dB |
| --- | --- | --- | --- | --- | --- | --- |
| Idle | 4.559 s | -22.3 | -13.0 | 6.000 s | -22.4 | -10.1 |
| KeyStart | 3.400 s | -20.6 | -5.2 | 3.422 s | -21.2 | -6.4 |
| Torque | 5.753 s | -16.6 | -4.8 | 6.320 s | -16.6 | -7.3 |
| Bass | 5.013 s | -14.0 | -5.1 | 0.287 s | -13.7 | -8.9 |
| Exhaust | 5.753 s | -15.4 | -5.2 | 6.320 s | -15.4 | -4.5 |
| Intake | 4.001 s | -15.9 | -3.2 | 4.000 s | -15.9 | -3.2 |
| Shift | 0.941 s | -12.0 | -3.0 | 1.000 s | -9.0 | -6.0 |

- Loops: the jump from the last sample to the first is below the 99th percentile of the jumps inside each file, and the hiss level at the join stays inside the range heard along the rest of the loop.
- KeyStart: the engine catches at 1.50 s. Level goes from -28 dB just before 1.50 s to -13 dB at 1.60 s. The Lambo goes from -28 to -16 dB.
- Demo: built with the volume and pitch formulas of `ShadyportCar.cpp` and the default gearbox, then raised by 9.9 dB for listening. Before that gain, each second is within 0.7 dB of the Lambo layers in the same mix.
- Shift is 3 dB below the Lambo file, close to the two motorcycles (-11.9 dB).

## Not tested

Not imported and not heard in the game. The demo leaves out tyres, distance, the master compressor and other sounds.
