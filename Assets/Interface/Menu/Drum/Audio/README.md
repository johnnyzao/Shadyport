# Sounds of the Drum intro

Mix of 16 December 2026, **approved by the player**. There are 17 stereo WAVs, 16-bit PCM at 48 kHz, assembled by Claude from recordings already kept in the project and from synthesised low end and resonances. There are no ElevenLabs takes.

| File | Moment |
| --- | --- |
| `Drum_Open` | The drum reaches the screen. |
| `Drum_Bullet1` to `4` | Each bullet touches the chamber. The game raises the pitch from bullet to bullet. |
| `Drum_Spin` | The drum recoils and speeds up. |
| `Drum_Shot1` to `8` | Each shot and, 0.13 s later, the letter it drives in, on the side where it appears. |
| `Drum_Notes` | The notes come out from the first letter onwards. |
| `Drum_Coin` | The coin comes out of the drum and spins. |
| `Drum_Finish` | The coin becomes the «O» and the name closes. It also plays when the intro is skipped. |

## Menu, Settings and map

15 more WAVs from the same workshop, **awaiting approval**.

| File | Moment |
| --- | --- |
| `Drum_Turn1` to `4` | Changing row: the drum advances one chamber. |
| `Drum_Tab1` and `2` | Changing section in Settings. |
| `Drum_Value1` to `3` | Dragging a bar or zooming the map. |
| `Drum_Start1` and `2` | Changing an option. |
| `Drum_Lap` | Going back. |
| `Drum_Target` | Choosing a destination on the map. |
| `Drum_Fire1` and `2` | Confirming in the menu and entering a destination. |

## Origin

All the source recordings are CC0 1.0: [The Free Firearm Sound Library](../../../../Weapons/Shipyard/Audio/StudiesFPS/README.md), [Samples](../../../../Weapons/Shipyard/Audio/Lambda/Samples/README.md), [Impacts](../../../../Weapons/Shipyard/Audio/Lambda/Impacts/README.md) and [Foley](../../../../Weapons/Shipyard/Audio/Lambda/Foley/README.md).

To assemble again, run `python -B Tools/build_drum_audio.py` (NumPy and SciPy). The argument `--previa <ficheiro.wav>` joins everything at the pace of the animation. To import, run `Tools/Audio/import_drum.py` with the Unreal Python commandlet. The timings have to match those in `Source/Shadyport/UI/FugaIntro.cpp`.
