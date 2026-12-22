> Final name: **Kouki Touge**. Layers imported as `Kouki_Touge_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# S14 engine · 22 December 2026

2.0 litre turbo inline four of a drift car with an open exhaust. **Approved by the user on 22 December 2026, for the car named Kouki 41.** Do not retune it unasked. It is not in the game yet, and nobody has heard it there.

`kouki_demo.wav` lasts 10.4 s: starter, catch at 1.5 s, idle, throttle from 4.0 s, one gear change near 7.3 s, release at 9.0 s. It mixes the seven layers with the gains, pitches and gears of `ShadyportCar.cpp` and `ShadyportMotorGears.h`, using the default gearbox, and the game's compressor. It has no echo, road or tyres.

## Requests

ElevenLabs Sound Effects v3 (`eleven_text_to_sound_v3`), influence 30 %, loop off, flow `i31qTFEkzoLElB0F9eKT`. Two requests of four takes each, no retries.

1. 9 s, `Originals/start1` to `start4`: Tuned Japanese drift coupe, 2.0 litre turbo inline four, open straight-pipe exhaust, raw raspy uneven bark, nervous metallic edge. Short electric starter whirr, engine catches at once, then idles steadily and lumpy for six seconds, no revving. Authentic close exhaust microphone recording, dry isolated car only, no wind, no traffic.
2. 8 s, `Originals/load1` to `load4`: Tuned Japanese drift coupe, 2.0 litre turbo inline four, open straight-pipe exhaust, raw raspy harsh bark, buzzing metallic edge. Stationary engine already running, held at constant 4500 rpm under steady heavy load for the whole recording, fixed pitch throughout, no gear change. Authentic close exhaust microphone recording, dry isolated car only, no wind, no traffic.

Cost: 112 credits, 15 per take of the first request and 13 of the second, as charged in each answer. The estimate was 374. The account counter rose more, because other cars were generated at the same time.

## Editing

`python output/kouki-engine/build.py` from the project root makes every file again. Loops close with a constant power crossfade of 180 ms, 120 ms in Shift, placed where the pulses on both sides match best. Bass is periodic and needs none.

- **Torque, Exhaust:** load 4, same place and speed. Its engine cycle is 51 Hz with firing at 203 Hz, the pattern of a four cylinder near 6100 rpm. Soft clipping and a lift from 600 to 3200 Hz add rasp to Torque. Exhaust has a 490 Hz low-pass. The last two seconds of the take change character, so 1.5 s of the steady part comes twice.
- **Bass:** average of the cycles of load 4, eight of them, firing at 113 Hz. At full revs it meets Torque at about 226 Hz.
- **Intake:** load 2 after its burst, 430 to 4900 Hz.
- **Shift:** load 4, 45 to 130 Hz. The seven cars share one Shift, this one is its own.
- **Idle:** start 4, with more sound above 140 Hz.
- **KeyStart:** start 4. Only the starter is longer, with copies of itself. The starter is 9 dB up and the settling engine 7 dB up. In the other start takes the engine is already running, or the catch is a loud bang.

## Measures

WAV PCM 16 bit mono at 48 kHz. Peak and RMS in dB, centre in Hz.

| Layer | Seconds | Peak | RMS | Lambo RMS | Centre |
| --- | ---: | ---: | ---: | ---: | ---: |
| Idle | 3.250 | -11.7 | -22.3 | -22.4 | 154 |
| KeyStart | 3.510 | -6.9 | -20.9 | -21.2 | 324 |
| Torque | 6.320 | -9.6 | -16.6 | -16.6 | 567 |
| Bass | 0.283 | -8.1 | -13.7 | -13.7 | 111 |
| Exhaust | 6.320 | -8.0 | -15.4 | -15.4 | 188 |
| Intake | 4.000 | -5.1 | -15.9 | -15.9 | 1090 |
| Shift | 1.000 | -5.2 | -9.1 | -9.0 | 95 |

- Joints: above 3 kHz, each one stays 3 to 20 dB below the loudest moments of its own loop, so no click was found. Idle lasts 3.25 s because start 4 has no longer steady stretch, the same as the Regent.
- Against the Golf: 25 % of the energy of Torque is above 800 Hz, against 5 % in `output/tartan-engine/tartan_Torque.wav`.

## Integration

The layers need import as `Kouki_41_<Layer>` in `/Game/Shadyport/Audio/Engines`, all looping except KeyStart, and the car's own ID in `EngineVoice`. Not done here.
