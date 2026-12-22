> Final name: **Sopra Kaido**. Layers imported as `Sopra_Kaido_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# Supra engine, 22 December 2026

Seven layers and a demo for car 15, **Sopra 80**. The player chose the name and accepted this sound on 22 December 2026. Not in the game yet. Everything below was measured.

A 3.0 twin-turbo inline six, deep and full, smooth as it climbs. It has to sit lower than the R34, the other inline six.

`sopra_demo.wav` lasts 10.5 s: starter, engine catches at 1.5 s, idle, throttle at 4.3 s, one gear change at 7.1 s, lift at 9.2 s. It follows the gear and mix rules of the game (`ShadyportMotorGears.h`, `ShadyportCar.cpp`, default gearbox), without space, echo or the master compressor.

## Requests

ElevenLabs Sound Effects v3 (`eleven_text_to_sound_v3`), 22 December 2026, three requests of four takes each, loop off. All twelve takes are in `originals/`.

| Takes | Length | Influence | Credits |
| --- | ---: | ---: | ---: |
| `start1` to `start4` | 10 s | 0.3 | 66.7 |
| `load1` to `load4` | 10 s | 0.3 | 66.7 |
| `crank1` to `crank4` | 3 s | 0.5 | 20.0 |

Total 153.3 credits, from the price of each take. The estimate before the first two requests was higher, 220 each. The account balance fell by more in the same minutes; other sessions were generating too.

- Start: 1990s Japanese sports coupe, 3.0 litre twin-turbo inline six, deep full smooth exhaust, thick low hum. Short electric starter whirr, engine catches immediately, then idles steadily at low rpm for eight seconds. Authentic close exhaust microphone recording, dry isolated car engine only, no wind, no traffic.
- Load: 1990s Japanese sports coupe, 3.0 litre twin-turbo inline six, deep full smooth exhaust note, thick low harmonics, silky even pulses. Stationary engine already running, held at constant 4500 rpm under steady load, fixed pitch throughout. Authentic close exhaust microphone recording, dry isolated car engine only, no wind, no traffic.
- Crank: Car electric starter motor cranking a large six-cylinder engine, steady rhythmic whirring churn, engine does not fire, close-mic, dry

The third request was needed because the starter in the start takes was almost silent or covered by the engine.

## Editing

`python output/sopra-engine/build.py`, from the project root, rebuilds every file and prints the measurements.

- Torque and Exhaust: `load3` played 1.5 times faster, same position and speed, so they stay in phase. Its strongest pulse goes from 175 to 262 Hz. Torque is lifted 9 dB above 400 Hz, Exhaust is cut above 520 Hz.
- Intake: the band from 900 to 4300 Hz of the same take. The low pulse is left out because the game never changes the pitch of this layer.
- Idle: `start4`, the smoothest take, lifted 8 dB above 250 Hz.
- Bass: six clean sines on the partials of `load3`, main tone 131 Hz, on whole periods.
- Shift: one sine at 66 Hz. The seven current cars share one at 83 Hz.
- KeyStart: `crank1` alone, then the catch of `start2` at 1.5 s, which melts into `start4`, the same take as Idle.
- Loops: the end melts into the start over 180 ms at the length where both waves agree, then the loop is resampled by under 0.5 % to the exact time.

## Measurements

WAV PCM 16 bit mono 48 kHz, no clipped samples. Lambo in brackets.

| Layer | Seconds | Peak dB | RMS dB |
| --- | ---: | ---: | ---: |
| Idle | 6.000 (6.000) | -12.7 (-10.1) | -22.4 (-22.4) |
| KeyStart | 3.300 (3.422) | -6.4 (-6.4) | -23.7 (-21.2) |
| Torque | 6.320 (6.320) | -5.2 (-7.3) | -16.6 (-16.6) |
| Bass | 0.290 (0.287) | -7.3 (-8.9) | -13.7 (-13.7) |
| Exhaust | 6.320 (6.320) | -6.3 (-4.5) | -15.4 (-15.4) |
| Intake | 4.000 (4.000) | -4.1 (-3.2) | -15.9 (-15.9) |
| Shift | 1.000 (1.000) | -6.0 (-6.0) | -9.0 (-9.0) |

- Seams: on the six loops, the change of slope at the join is 0.12 to 0.56 of the sharpest bends in the rest of the loop, so no click is expected.
- KeyStart: the low engine pulse rises at 1.500 s. Before 1.45 s it is 18 dB or more below that threshold.
- Against the R34 (`output/nightline-engine`, as it was at the time): the middle of the energy of Torque is at 263 Hz, 734 Hz in the R34. Under load in the demos, 251 and 393 Hz.

## Still to hear in the game

- Is it full, or too dark on small speakers? Most of the energy is under 300 Hz.
- Does the starter sound like the same car as the engine? They come from different takes.
- Is the air of Intake heard as a turbo or only as hiss?
- Does it stand apart from the R34 while driving?
