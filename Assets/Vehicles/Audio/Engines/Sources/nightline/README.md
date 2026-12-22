> Final name: **Nightline Kaiju**. Layers imported as `Nightline_Kaiju_<Layer>` on 22 December 2026. Text below was written before the import, so its paths and earlier name are historical.

# R34 engine · 22 December 2026

Seven engine layers for car 13. **Sound approved by the player on 22 December 2026**, with the final car name **Nightline Kaiju**. Nothing here is imported in the game yet.

Listen first to `nightline_demo.wav` (10.4 s): start, idle, acceleration, one gear change at about 6.6 s.

## Requests

ElevenLabs Sound Effects v3 (`eleven_text_to_sound_v3`), two requests of the three allowed. Four takes each, 8 s, influence 35%, loop off.

1. Start: "1990s Japanese 2.6 litre twin-turbo inline six sports coupe. Short electric starter whirr, engine catches with a crisp metallic bark, then idles steadily and evenly for five seconds. Close exhaust microphone recording, dry isolated engine only."
2. Load: "1990s Japanese 2.6 litre twin-turbo inline six race-tuned coupe, engine already running, held at constant 7000 rpm under full load, fixed pitch throughout, tight smooth metallic scream, bright raspy high harmonics. Close exhaust microphone recording, dry isolated engine only."

**Cost:** 13.33 credits per take, about 107 in total. The estimate, checked before, was 176 per request. The account balance moved more than this because other sessions were generating at the same time.

All eight takes are in `originals/`. Used: `start_2`, `load_4` and `load_2`. `load_1` is almost a single 604 Hz note and would sound like a whistle. `load_3`, `start_1` and `start_3` are weak or have no clear start. `start_4` catches three times.

## Editing

`python output/nightline-engine/build.py` rebuilds everything from the project root (numpy, scipy, av).

| Layer | Source | Treatment |
|---|---|---|
| Torque | load_4 | Speed x1.352, so the 266 Hz pulse becomes 360 Hz. Extra level above 1300 Hz for the metallic edge |
| Exhaust | load_4 | Same position and speed as Torque, 490 Hz low-pass |
| Bass | load_4 | Rebuilt from the measured strength of the pulse at 101.7 Hz and its first harmonics. A cut of the take wobbled by 6 dB in this short loop |
| Intake | load_2 | Fixed notes flattened, 850 to 4900 Hz. The game never changes the pitch of this layer |
| Idle | start_2 | Steady part, hiss reduced above 420 Hz |
| Shift | load_4 | Low push around 88 Hz. The game opens it only during the change. The older cars all share one identical Shift file, this one is new |
| KeyStart | start_2, load_4 | Starter extended to 1.5 s at its own pitch, the catch, a small flare from Exhaust, then idle |

Loops close with a constant power crossfade of 180 ms, 120 ms on Shift. Bass closes on whole cycles and needs none. Takes shorter than the loop were extended by joining them to themselves where they match best.

At full revs the game plays Torque at 1.13x, a pulse of 407 Hz, which is about 8100 rpm on a six.

## Measures

WAV PCM 16 bit mono 48 kHz, no clipping. `python output/nightline-engine/measure.py` prints both cars.

| Layer | Seconds, R34 / Lambo | RMS dB, both | Peak dB, R34 / Lambo |
|---|---|---|---|
| Idle | 6.000 / 6.000 | -22.4 | -11.3 / -10.1 |
| KeyStart | 3.422 / 3.422 | -21.2 | -5.7 / -6.4 |
| Torque | 6.320 / 6.320 | -16.6 | -4.5 / -7.3 |
| Bass | 0.285 / 0.287 | -13.7 | -7.1 / -8.9 |
| Exhaust | 6.320 / 6.320 | -15.4 | -5.6 / -4.5 |
| Intake | 4.000 / 4.000 | -15.9 | -4.2 / -3.2 |
| Shift | 1.000 / 1.000 | -9.0 | -6.3 / -6.0 |

- **Loops:** the step at every seam is smaller than steps already found inside the same sound, and the level at the seam stays within its normal range.
- **KeyStart:** the level rises from starter to engine between 1.50 and 1.55 s, as on the Lambo.
- **Brightness of Torque (spectral centre):** R34 1017 Hz, Lambo 907, Tidal GT 720. The raw Supra load takes sit between about 130 and 200 Hz, the raw R34 take at 585. The finished Supra layers did not exist yet, so compare again when they do.

## Not checked

- The player approved the sound outside the game. It has not been heard in Unreal.
- The demo repeats the mix formulas and the four-gear box of the game at the car. It has no road, wind, echo or master compressor, and it was not recorded in Unreal.

## Integration

`EngineVoice` currently sends the R34 to the Tidal GT bank (6). The game builds the asset name from the car's label, so with the final name the seven files are imported as `Nightline_Kaiju_<Layer>`, and the label changes from Horizon GT to Nightline Kaiju.
