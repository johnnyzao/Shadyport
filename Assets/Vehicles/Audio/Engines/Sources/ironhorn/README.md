> Final name: **Ironhorn Goliath**. Layers imported as `Ironhorn_Goliath_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# Pickup engine (slug `ironhorn`) · 22 December 2026

Seven layers for car 18, a heavy pickup with a 6.7 litre inline six turbo diesel. Approved by the player from the demo on 22 December 2026. Not imported in the game yet. `ironhorn_demo.wav` is for listening only.

## Requests

ElevenLabs Sound Effects v3 (`eleven_text_to_sound_v3`), influence 0.4, loop off, four takes each. Two requests, the third allowed one was not used. All eight takes are in `Originals`.

- `start1` to `start4`, 9 s: Heavy-duty pickup truck, 6.7 litre inline six turbo diesel, deep slow heavy clatter, low rumbling exhaust. Short electric starter crank, engine catches, then idles slowly and steadily for six seconds. Close exhaust microphone recording, dry isolated engine only.
- `load1` to `load4`, 8 s: Heavy-duty pickup truck, 6.7 litre inline six turbo diesel, stationary engine already running, held at constant 1800 rpm under heavy steady load for eight seconds, fixed pitch throughout, deep low growling exhaust, strong torque, soft turbo whistle. Close exhaust microphone recording, dry isolated engine only.

**Cost: 112 credits as reported by the two generations** (4 x 15 and 4 x 13). The estimate asked before the first request said 198 for that request alone, so the real charge could be up to about 374. The account balance cannot settle it, because other sessions were generating at the same time.

## Editing

`python output/ironhorn-engine/build.py` makes everything again from `Originals`, and `check.py` measures it beside the Lambo.

- **KeyStart**, start 4: one starter stroke (0.155 s) repeated and 45 ms of silence before, so the engine catches at 1.5 s. It settles 7 dB towards the idle at the end.
- **Idle**, start 4 from 4.2 to 8.85 s.
- **Torque**, load 2, played 1.5 times faster. The firing pulse is 92 Hz, about 104 Hz at full revs in the game.
- **Exhaust**, the same samples as Torque below 330 Hz, so both stay in phase.
- **Intake**, load 4 between 430 and 4900 Hz.
- **Bass** and **Shift** are synthesised sines, not recordings. That is what the existing car files contain. Bass has 52, 104 and 156 Hz. Shift is 62 Hz, against 83 Hz in the Lambo, Thunder and Wharf.
- Idle, KeyStart and Torque have 8 to 9 dB less above 2 kHz, where the takes had more hiss than the other cars.
- Generated loops close with a 180 ms crossfade at the best matching offset. Bass and Shift hold whole cycles.

## Measures

WAV PCM 16 bit mono at 48 kHz. No clipping.

| Layer | Seconds | Peak dB | RMS dB | Lambo s | Lambo RMS dB |
| --- | --- | --- | --- | --- | --- |
| Idle | 4.362 | -11.0 | -22.3 | 6.000 | -22.4 |
| KeyStart | 3.100 | -6.6 | -21.0 | 3.422 | -21.2 |
| Torque | 4.773 | -3.6 | -16.6 | 6.320 | -16.6 |
| Bass | 0.576 | -8.3 | -13.7 | 0.287 | -13.7 |
| Exhaust | 4.773 | -5.5 | -15.4 | 6.320 | -15.4 |
| Intake | 4.012 | -3.3 | -15.9 | 4.000 | -15.9 |
| Shift | 1.000 | -6.0 | -9.0 | 1.000 | -9.0 |

- Idle, Torque and Exhaust are shorter than the Lambo because one take has no more steady material. Filling the time would only repeat it. The motorcycle Torque layers are 1.9 to 2.7 s.
- Joins: the high frequency peak at each join is 0.53 to 0.92 of the 99th percentile inside the loop, so no click stands out.
- KeyStart: the low engine band rises from -38 to -29 dB between 1.50 and 1.55 s.

## Demo

10.4 s: starter, idle, acceleration, one gear change, second pull and lift. It uses the layer gains and pitches of `ShadyportCar.cpp` with an invented rev curve. It has no road, echo, distance or master compressor, so the game will not sound identical.

## Still to hear in the game

- Whether it sounds like a heavy six cylinder diesel and different from the van.
- Whether the starter stroke repeats naturally and the catch feels right.
- Whether the clatter or remaining hiss tires at idle.
- Whether the turbo is heard enough.
- Whether the loop repetition is noticed when driving for long.
