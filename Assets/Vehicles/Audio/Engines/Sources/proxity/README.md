> Final name: **Proxity Hauler**. Layers imported as `Proxity_Hauler_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# Van engine (slug proace) · 22 December 2026

Seven layers for the 1.5 diesel four-cylinder work van, not imported into the game. **The user approved the sound on 22 December 2026** and chose the name **Proxity** for the van. The balance inside the game is still to be heard.

Listen first: `proxity_demo.wav` (10.2 s: starter, engine catches at 1.5 s, idle, throttle from 4.0 s, gear change at 6.6 s, lift at 8.3 s). It uses the gains, pitches and gearbox times of the game (voice of the Wharf), without the compressor, distance or ambience.

## Requests

ElevenLabs `eleven_text_to_sound_v3`, loop off, four takes each. Three requests, 172 credits as listed by the service (68 + 52 + 52). The estimate for the first one was 220 credits, and the account counter went from 1037 to 2155 while other sessions may also have been generating, so the real charge may be higher than the listed one.

1. `start1-4`, 10 s, influence 0.3: Small 1.5 litre four-cylinder diesel delivery van, electric starter whirr for one second, engine catches, then settles into a steady even idle with soft muted diesel clatter for seven seconds, close exhaust microphone, dry isolated engine only.
2. `load1-4`, 8 s, influence 0.3: Small 1.5 litre four-cylinder turbo diesel van engine already running, held at constant 3000 rpm under steady load, fixed pitch throughout, firm even diesel pulse with muted clatter, close exhaust microphone, dry isolated engine only.
3. `hard1-4`, 8 s, influence 0.5: Loud four-cylinder diesel engine revved and held at constant high rpm, strong even combustion pulses, crisp diesel knock and rattle, full throaty mid-range tone, close-mic at the engine, dry

Request 2 came out quiet and dull, so request 3 replaced it for the load. The model revs the engine instead of holding it, so the pitch is straightened in the edit.

## Editing

`python output/proxity-engine/build.py` from the project root rebuilds everything from `originals/`. WAV PCM 16 bit mono, 48 kHz.

- **Torque**: the two revs of `hard1`, which reach about 4080 rpm. Each is resampled along its own firing frequency to a fixed 120.25 Hz, close to the Wharf (121.4 Hz). The loop is then rebuilt from aligned pieces of engine cycles, three at a time, which keeps the engine and lowers the hiss. It is written in a circle, so there is no seam.
- **Exhaust**: the same loop, same position, low-passed from 420 Hz.
- **Bass**: the first four crank orders with the phases of the load, on a 34 Hz base like the Wharf. Synthesised.
- **Intake**: air of `load2`, engine tones flattened, 480 to 4900 Hz, crossfade of 180 ms.
- **Idle**: settled part of `start1` (3.9 to 9.9 s), slowed by 2.3 %. About 880 rpm. Crossfade of 180 ms.
- **KeyStart**: `start4`. The starter strokes are repeated so the engine catches at 1.5 s. The end crossfades into the same idle.
- **Shift**: synthetic 83 Hz tone. The cars already in the game all share one such file. Using that one instead is also fine.

## Measures

| Layer | Seconds | RMS dB | Peak | Seam |
|---|---:|---:|---:|---:|
| Idle | 5.963s | -22.3 | 0.35 | 0.30 |
| KeyStart | 3.200s | -22.0 | 0.47 | 0.00 |
| Torque | 6.320s | -16.6 | 0.57 | 0.37 |
| Bass | 0.588s | -14.0 | 0.33 | 0.67 |
| Exhaust | 6.320s | -15.4 | 0.53 | 0.45 |
| Intake | 4.000s | -15.9 | 0.67 | 0.05 |
| Shift | 1.000s | -9.1 | 0.52 | 0.23 |

Seam is the jump at the loop point against the strongest normal movement inside the loop. Below 1 there is no click. KeyStart plays once and ends in silence. RMS follows the Lambo and Wharf files. The comparison is in `measures.txt` (`check.py`).

## For the import

`EngineVoice` gives the van the Wharf voice (2), which also selects the gearbox. To play these files, the van needs its own voice name while keeping gearbox 2. All layers loop except KeyStart.

## Still to be heard in the game

The balance against the other cars, weapons and city.
