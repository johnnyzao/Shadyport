# Sopra Kaido · Supra

White two-door liftback with a hoop wing, front lip and visible intercooler, without logos. Car 15 of the game, two seats. The integration and its tests are in `output/supra-mk4/Notes.md`.

`Original.glb` was generated in Tripo from the approved pictures (task 5efc4e15-4391-4274-8418-002fffa2f0e5) and exported on 21 December 2026. SHA-256 30E7E0FC911ACC43CBBB8BD6923AADC26A34FDEB8D2B94623258CE7AF3604E5A. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Sopra.blend` and `Sopra.glb` are for looking at. The game reads the FVC files in `Content/Shadyport/Fleet`, which [the shared surfaces](../Surface/README.md) make from the undressed files in `Plain/`.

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

## Validation of the body, before the surfaces, 22 December 2026

- `python -B Tests/sopra_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py sopra`: nothing beyond the accepted places in `known.txt`.
- Seen in Blender from every side, from below, with everything open and in the three levels.
- `Tests/Sopra.ps1`: all fourteen modes pass on the final files: Compare, Details, Panels, Tyres, Drive, Steer, Far, Hatch, Colours, Admin, Bay, Marina, Network, Sides.
- Not tested: packaged build, network delay, the feel of driving.

## Surfaces, 22 December 2026

The eight files of the car (four levels, main and bay) use the shared surfaces and take the five colours. `Plain/` is identical to the accepted car in the repository. The finish of each slot is in `Assets/Vehicles/Surface/cars/sopra.json`. `fit.py` reads no game file, so it did not change.

| Finish | Where |
| --- | --- |
| paint | body, doors, bonnet, tailgate, wing, mirrors, handles |
| gloss | glass surround, headlamps, tail lamps, indicators, number plate, instruments, wheels |
| metal | exhaust, brake discs, intercooler, mirror glass, engine covers, fine body joints |
| plastic | front lip, underbody, linings, grilles |
| leather, suede | dashboard, doors, bolsters and steering wheel in leather, seat centres in suede |
| rubber, tread | tyres, seals, wipers, mats |
| carpet | wheel arches, door openings, floors of the boot and the engine bay |

Some slots hold two things and share one finish: the back of the front radiator and the glass surround (gloss), the floors of the boot and the engine bay (carpet), the mirror glass and the engine covers (metal). The `places` block of the same finish file gives the engine and the wheels their own finish for a shared colour, without touching the geometry: the engine block and struts are metal, the cam covers plastic and the dark ring inside the wheels rubber. Seen in Blender only, not yet in the game.

Passed without the game: `Tests/sopra_uv.py` with `dress.py sopra --check` (129 257 dressed triangles, same solid), and `look_for_holes.py sopra` on the undressed and the installed files, 0 holes and 0 specks in both.

Seen in the game: white, red with every window and the tyres of one side broken, and the ten close views of `Tests/Sopra.ps1 -Mode Details` in white. Paint covered the body and nothing else. **After those pictures the glass surround and the wheels changed from plastic and metal to gloss, and that change has not been seen in the game.**

Not done, the player asked not to open the game: black, grey and midnight blue, the final finishes in any colour, the cabin and the bays open, the far view, the doors, and the measurement before and after. Sections per file fall from 83 to 18 in the body and from 15 to 5 in the bay, but no draw call or GPU time was measured. To finish:

~~~powershell
0..4 | ForEach-Object { python Tools/RunTest.py -n 1 -- Tests/CarSurface.ps1 -Car sopra -Coat $_ }
python Tools/RunTest.py -n 1 -- Tests/CarSurface.ps1 -Car sopra -Coat 4 -Worn
python Tools/RunTest.py -n 2 -- Tests/Sopra.ps1
python Tools/RunTest.py -n 4 -- Tests/CarSurface.ps1 -Car sopra -Compare
~~~
