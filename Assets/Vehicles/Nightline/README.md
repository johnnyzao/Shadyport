# Nightline Kaiju · R34, car 13

White two-door coupe with a boot wing, standard version, without logos. Two doors and two seats: the back bench is only for looking at, because a tall haircut goes through the roof there.

`Original.glb` was generated in Tripo from the approved picture (task 9513a72f-c534-4958-87bf-11f67921ee0d) and exported on 21 December 2026. SHA-256 52D427EA191E62C5741488A1C994A03159EEA2FD9858546153A10BA713A40108. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Nightline.blend` and `Nightline.glb` are for looking at. The game reads the FVC files.

## Rebuilding

The lines are in `Tools/Atelier/CarBody/cars/nightline/`. Build, check and install, then refresh the editable copy:

~~~powershell
python -B Tools/Atelier/CarBody/build.py nightline --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- nightline output/nightline-body/carfleet Assets/Vehicles/Nightline
~~~

## Body

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 54 572 | 36 356 | 24 424 |

The door gap was closed on 22 December 2026 (`FOLD_BACK`) and is not installed yet: the game still has 53 748, 35 540 and 23 668. Install with the first command above, then run the second.

4.61 m long, 1.91 m wide with mirrors, 1.36 m high, 2.665 m between axles. Nine moving parts: body, four wheels, bonnet, two doors and boot. Five more in the engine bay.

## Validation, 22 December 2026

- `python -B Tests/nightline_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py nightline --fleet output/nightline-body/carfleet`: nothing beyond the accepted places in `known.txt`.
- Seen in Blender from every side, from below, with everything open and in the three levels.
- In Unreal Development, `Tests/Nightline.ps1` passed in every mode, including two players and a passenger in and out on both sides. Results in `output/skyline-r34/Notes.md`.
