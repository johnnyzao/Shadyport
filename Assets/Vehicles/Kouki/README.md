# Kouki Touge · S14

White two-door coupe with a boot wing, facelift version, without logos. Car 14 of the game, two seats. The integration and its tests are in `output/silvia-s14/Notes.md`.

`Original.glb` was generated in Tripo from the approved picture (task 229b97b6-0f83-4b25-870c-99b38651d733) and exported on 21 December 2026. SHA-256 BF2B7C5E7E78E66FFFB1AFD704927F5CDE950295BC2C4A4AAD998632A411AE17. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Kouki.blend` and `Kouki.glb` are for looking at. The game reads the FVC files in `Content/Shadyport/Fleet`.

## Rebuilding

The lines are in `Tools/Atelier/CarBody/cars/kouki/`. The first command builds, checks and installs the game files, the second refreshes the editable copy:

~~~powershell
python -B Tools/Atelier/CarBody/build.py kouki --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- kouki output/kouki-body/carfleet Assets/Vehicles/Kouki
~~~

## Body

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 53 482 | 35 382 | 24 350 |

4.53 m long, 1.93 m wide with mirrors, 1.295 m high, 2.525 m between axles. Nine moving parts: body, four wheels, bonnet, two doors and boot. Five more in the engine bay.

## Validation, 22 December 2026

- `python -B Tests/kouki_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py kouki`: nothing beyond the accepted places in `known.txt`.
- `Tests/Kouki.ps1`: all thirteen modes pass in Unreal Development, with both cities and two players.
- Not tested: packaged build, network delay, the feel of driving.
