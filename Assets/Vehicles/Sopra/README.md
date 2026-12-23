# Sopra Kaido · Supra

White two-door liftback with a hoop wing, front lip and visible intercooler, without logos. Car 15 of the game, two seats. The integration and its tests are in `output/supra-mk4/Notes.md`.

`Original.glb` was generated in Tripo from the approved pictures (task 5efc4e15-4391-4274-8418-002fffa2f0e5) and exported on 21 December 2026. SHA-256 30E7E0FC911ACC43CBBB8BD6923AADC26A34FDEB8D2B94623258CE7AF3604E5A. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Sopra.blend` and `Sopra.glb` are for looking at. The game reads the FVC files in `Content/Shadyport/Fleet`, made from the undressed files in `Plain/` as the next section tells.

## Light car, 23 December 2026

The approved shape, with fewer triangles, its own drawn texture, clear coat, new lamps that switch on, wheels drawn again and three far levels. The method and the lessons are in [the light car](../../../.agents/skills/shadyport-vehicles/references/light.md).

| Level | Before | Now |
| --- | ---: | ---: |
| LOD0 | 57 384 | 41 701 |
| LOD1 | 38 070 | 27 334 |
| LOD2 | 25 944 | 12 742 |
| LOD3 | 12 034 | 8 550 |

One command makes and installs the files, the second brings the textures into Unreal:

~~~powershell
python -B Tools/Atelier/CarBody/game_car.py sopra --install
powershell -File Tools/Atelier/CarBody/import_atlas.ps1 sopra
~~~

- The headlamp keeps its outline and its three round units, now with depth behind the glass. The white half of the lamp over the duct is the running light. The tail keeps its four round lenses: the ring of the two red ones is the tail light and their middle the brake light, the white one is the reversing lamp.
- **The amber lenses and the side markers do not light**: the game has no indicators.
- **The third brake light on the tailgate does not light either.** The game drives the lamps of the body only, and a lamp on a moving part would need C++. It stays a red lens.
- The game tells the glass beside the back seat from the rear window by where it lies. `Tests/sopra_uv.py` checks that in every level, on the undressed and the installed files.

Checked without the game: `Tests/sopra_uv.py`, which also runs `Tests/car_light.py sopra` (parts, hinges, shape against the full car, lamps on both sides, tyres and budgets in every level), `see_through.py`, `look_for_holes.py` with the accepted places in `cars/sopra/known_light.txt`, `IMPORT PASS sopra`, and pictures in Blender of the four levels, lamps on, white and red. **Not seen in the game**: the lacquer and the lamps, the change of levels, black, grey and midnight blue, open doors and bays, bullet dents and frame time.

## Rebuilding the undressed body

The lines are in `Tools/Atelier/CarBody/cars/sopra/`. The first command builds and checks the undressed files, the second refreshes the editable copy:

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

## Surfaces, 22 December 2026, replaced by the light car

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
