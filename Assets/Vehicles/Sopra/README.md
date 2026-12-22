# Sopra Kaido · Supra

White two-door liftback with a hoop wing, front lip and visible intercooler, without logos. Car 15 of the game, two seats. The integration and its tests are in `output/supra-mk4/Notes.md`.

`Original.glb` was generated in Tripo from the approved pictures (task 5efc4e15-4391-4274-8418-002fffa2f0e5) and exported on 21 December 2026. SHA-256 30E7E0FC911ACC43CBBB8BD6923AADC26A34FDEB8D2B94623258CE7AF3604E5A. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Sopra.blend` and `Sopra.glb` are for looking at. The game reads the FVC files in `Content/Shadyport/Fleet`.

## Rebuilding

The lines are in `Tools/Atelier/CarBody/cars/sopra/`. The first command builds, checks and installs the game files, the second refreshes the editable copy:

~~~powershell
python -B Tools/Atelier/CarBody/build.py sopra --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- sopra output/sopra-body/carfleet Assets/Vehicles/Sopra
~~~

## Body

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 57 384 | 38 070 | 25 944 |

4.55 m long, 1.96 m wide with mirrors, 1.275 m high, 2.55 m between axles. Nine moving parts: body, four wheels, bonnet, two doors and a tailgate that carries the rear window and the wing. Five more in the engine bay.

## Validation, 22 December 2026

- `python -B Tests/sopra_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py sopra`: nothing beyond the accepted places in `known.txt`.
- Seen in Blender from every side, from below, with everything open and in the three levels.
- `Tests/Sopra.ps1`: all fourteen modes pass on the final files: Compare, Details, Panels, Tyres, Drive, Steer, Far, Hatch, Colours, Admin, Bay, Marina, Network, Sides.
- Not tested: packaged build, network delay, the feel of driving.
