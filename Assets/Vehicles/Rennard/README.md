# Rennard Blitz · 911

White two-door coupe with the engine behind, luggage in the nose, black roof and a wing on the engine cover, without logos. Car 16 of the game, two seats. The integration and its tests are in `output/porsche-911/Notes.md`.

`Original.glb` was generated in Tripo from the approved pictures (task 881a0c9f-1783-4237-8e7a-96b23a83b61a). SHA-256 0179F69E42B46DC9167191004936830DC3964F86172AE8AB13C6D6293D0C0AFD. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Rennard.blend` and `Rennard.glb` are for looking at. The game reads the FVC files in `Content/Shadyport/Fleet`.

## Rebuilding

The lines are in `Tools/Atelier/CarBody/cars/rennard/`. The first command builds, checks and installs the game files, the second refreshes the editable copy:

~~~powershell
python -B Tools/Atelier/CarBody/build.py rennard --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- rennard output/rennard-body/carfleet Assets/Vehicles/Rennard
~~~

## Body

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 57 324 | 38 558 | 25 654 |

4.54 m long, 2.02 m wide with mirrors, 1.30 m high, 2.45 m between axles. Nine moving parts: body, four wheels of two sizes, front lid, two doors and an engine cover that carries the wing. Five more in the engine bay.

## Validation, 22 December 2026

- `python -B Tests/rennard_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py rennard --fleet output/rennard-body/carfleet --known Tools/Atelier/CarBody/cars/rennard/known.txt`: nothing beyond the accepted places.
- Seen in Blender from every side, from below, with everything open and in the three levels.
- `Tests/Rennard.ps1` in Unreal Development: see the results in `output/porsche-911/Notes.md`.
