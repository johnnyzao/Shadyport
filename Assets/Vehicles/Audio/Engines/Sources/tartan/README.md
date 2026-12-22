> Final name: **Tartan Mulligan**. Layers imported as `Tartan_Mulligan_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# Engine of the hot hatch (slug `tartan`)

Seven layers for a 2.0 turbo inline four, ready for `/Game/Shadyport/Audio/Engines/<Model>_<Cue>`. Not imported into the game.
`tartan_demo.wav` (10.5 s) plays them with the mix formulas of `ShadyportCar.cpp`: key at 0, engine catches at 1.5 s, idle, first gear, change at 6.6 s, second gear, lift off. It is raised 11.4 dB for listening, without the 3D distance or the game's own mix buses.

## Requests

ElevenLabs `eleven_text_to_sound_v3`, 2026-12-22. Two requests, four takes each, 8 s, prompt influence 30%, loop off.

1. Start: "Compact sports hatchback, 2.0 litre turbocharged inline four, deep dry exhaust note with even firing pulses. Short electric starter whirr, engine catches with one brief bark, then idles steadily for six seconds. Authentic close exhaust microphone recording, dry isolated car engine only."
2. Load: "Compact sports hatchback, 2.0 litre turbocharged inline four, deep dry raspy exhaust. Stationary engine already running, held at constant 4500 rpm under steady heavy load for the whole recording, fixed pitch throughout. Authentic close exhaust microphone recording, dry isolated car engine only."

Cost: the estimate was 176 credits per request. The service then reported 13.332 credits per take, so about 107 for the eight. The account balance cannot confirm it, because it kept changing after these requests had finished.

All eight takes are in `originals/`, with their generation ids. Used: `start4` (Idle, KeyStart), `load2` (Torque, Exhaust, and the reference for Bass), `load1` (Intake).

## Editing

`python output/tartan-engine/work/build.py` from the project root rebuilds everything; `work/check.py` measures it.

- Torque and Exhaust: pulse held at a constant pitch, a lone 633 Hz whistle lowered by about 13 dB, the even firing reinforced, then played 1.75 times faster. The firing order lands on 180 Hz, about 5400 rpm. Same length and phase in both; Exhaust has a gentle 490 Hz low-pass.
- Idle: slowed to 0.78, treble lifted. KeyStart: same take, starter at its own speed and raised 12 dB, catch lowered 5 dB.
- Intake: 520 to 4900 Hz band.
- Bass and Shift are synthesised, not cut from a take. Bass has sines at 52, 104 and 156 Hz; the take's own balance leaned on the third and had little weight. Shift is an 83 Hz sine, matching the file the Lambo and the Bica share.
- Continuous loops close with a 180 ms crossfade that keeps the power.

## Measurements

All WAV, PCM 16-bit, mono, 48 kHz.

| Layer | Length | Peak dB | RMS dB | Lambo length / peak / RMS |
|---|---|---|---|---|
| Idle | 4.907 s | -11.8 | -22.4 | 6.000 / -10.1 / -22.4 |
| KeyStart | 3.400 s | -5.2 | -20.5 | 3.422 / -6.4 / -21.2 |
| Torque | 4.348 s | -6.8 | -16.6 | 6.320 / -7.3 / -16.6 |
| Exhaust | 4.348 s | -6.3 | -15.4 | 6.320 / -4.5 / -15.4 |
| Bass | 0.288 s | -7.6 | -13.7 | 0.287 / -8.9 / -13.7 |
| Intake | 4.015 s | -3.6 | -15.9 | 4.000 / -3.2 / -15.9 |
| Shift | 1.000 s | -6.0 | -9.0 | 1.000 / -6.0 / -9.0 |

Idle, Torque and Exhaust are shorter than the Lambo's: the takes last 8 s and part of that is lost to speed and to the crossfade. Making them longer would only repeat the same sound.

At every join the step is no bigger than the usual step inside the file, and the treble there is at most 0.5 dB above the loudest moment elsewhere (Intake).

The user approved the sound on 2026-12-22, together with the in-game name **Tartan R7** (it replaces the provisional Faro GT). Not tested: the files have not run in Unreal.
