> Final name: **Stern Kanzler**. Layers imported as `Stern_Kanzler_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# S-Class engine · 22 December 2026

Seven engine layers for the saloon `stern`. On 22 December 2026 the player approved the sound and chose the name **Stern 58**, which replaces the provisional Monarch. Neither is in the game yet.

## Engine

4.0 litre twin-turbo V8, smooth and muffled. The model has no badge that states a version. The body is the 2026 S-Class facelift with the short wheelbase, and the engine bay was drawn with two cylinder banks, which rules out the straight six. The S 580 4MATIC of that facelift has a new 4.0 V8 twin-turbo ([Motor1](https://www.motor1.com/news/784181/2027-mercedes-s-class-details/), [Paul Tan](https://paultan.org/2026/01/30/2026-mercedes-benz-s-class-facelift-w223-gains-mbux-superscreen-flat-plane-v8-trick-suspension/)). Whether it is sold with the short wheelbase was not confirmed. The sound is an interpretation, not a recording of that engine.

## Requests and cost

ElevenLabs Sound Effects v3 (`eleven_text_to_sound_v3`), 8 s, loop off, four takes each, no repeated requests. The estimate before generating was 176 credits per request. Each request was then charged at 13 credits per take, 52 in total. **Three requests: 156 credits**, as given in the replies. The account counter rose by 1118 in the meantime, but other sessions were generating on the same account, so it neither confirms nor contradicts this figure.

1. `start1` to `start4`, influence 0.4: Luxury limousine, 4.0 litre twin-turbo V8 petrol engine, refined and well silenced, deep smooth muffled low rumble. Short electric starter whirr, engine catches cleanly then idles steadily and quietly for five seconds. Authentic close exhaust microphone recording, dry isolated car only.
2. `load1` to `load4`, influence 0.4: Luxury limousine, 4.0 litre twin-turbo V8 petrol engine, refined and well silenced, deep smooth muffled exhaust with strong bass. Stationary engine already running, held at constant 3500 rpm under steady load, fixed pitch throughout. Authentic close exhaust microphone recording, dry isolated car only.
3. `load5` to `load8`, influence 0.3: 4.0 litre twin-turbo V8 saloon car, smooth tightly spaced exhaust pulses, clear deep harmonic tone, rounded and refined. Stationary engine already running held at constant 4500 rpm under steady load, fixed pitch throughout. Authentic close exhaust microphone recording, dry isolated car only.

Request 2 came out as low rumble with almost no engine note, so request 3 asked for a clear tone. All twelve takes are in `originals/`.

## Editing

`python -B output/stern-engine/tools/build.py` from the project root rebuilds everything, `tools/check.py` checks it.

| Layer | Source | Edit |
| --- | --- | --- |
| Torque | load7 | Pitch drift removed, 2.4 times faster, main note at 119 Hz |
| Exhaust | load7 | Same places as Torque, so both stay in phase, 330 Hz low-pass |
| Bass | load7 | Average pulse, first two harmonics, 39 whole cycles |
| Intake | load6 | 2.4 times faster, 760 to 2300 Hz |
| Idle | load7 | 0.92 of the original speed, main notes at 46 and 91 Hz, softened above 260 Hz |
| KeyStart | start2, load7 | The starter of start2 made longer by repeating its own cadence at the original pitch. At 1.5 s the engine catches, rises and settles on the Idle |
| Shift | none | Exact copy of `Lambo_Shift.wav`. The bank has the same file for all seven cars |

The idle of the start takes was mostly hiss and sub-bass, so Idle and the engine part of KeyStart come from load7.

The takes are shorter than the loops, so the loops join several pieces of the take in phase with 180 ms crossfades. The end joins the start in the same way.

## Measurements

WAV PCM 16 bit, mono, 48 kHz.

| Layer | Seconds, Lambo | RMS dBFS, Lambo | Peak dBFS |
| --- | ---: | ---: | ---: |
| Idle | 6.0000, 6.0000 | -22.3, -22.4 | -13.0 |
| KeyStart | 3.0500, 3.4225 | -20.8, -21.2 | -7.2 |
| Torque | 6.3200, 6.3200 | -16.6, -16.6 | -7.9 |
| Bass | 0.3275, 0.2874 | -13.7, -13.7 | -9.3 |
| Exhaust | 6.3200, 6.3200 | -15.4, -15.4 | -8.3 |
| Intake | 4.0000, 4.0000 | -15.9, -15.9 | -3.4 |
| Shift | 1.0000, 1.0000 | -9.0, -9.0 | -6.0 |

- Loops: at the seam, the change in the spectrum and the step between samples stay within what already happens inside each loop. PASS in the six.
- KeyStart: the low band goes from -57 to -24 dB at 1.5 s.
- Length of Bass and KeyStart differs in every car of the bank. The game reads the length of KeyStart from the file.

## Demo

`stern_demo.wav`, 10.4 s: start, idle from 3 s, throttle from 4.4 s, one gear change just before 7 s, throttle off at 8.6 s. It mixes the layers with the volumes and speeds of `ShadyportCar.cpp` and the gearbox of the Regent, which this car uses today. The speed curve is invented. There is no distance, echo, road, tyres or master compressor, and the final gain was raised to a -3 dBFS peak.

## Points that were left to the ear, before the player approved the sound

- Whether it sounds like a luxury V8 and not too dull. The main notes of the idle, 46 and 91 Hz, almost vanish on small speakers.
- Whether the starter sounds natural where its cadence repeats.
- Whether the joins of Torque are heard as a slight wobble in a long steady drive.
